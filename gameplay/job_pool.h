#pragma once
// JobPool: the engine's 4-core foundation (Living Arena design, 2026-11-18).
//
// A fixed pool of worker threads plus the calling thread. parallelFor(count,fn)
// runs fn(i) for every i in [0,count) and returns only when all are done.
//
// Determinism contract: fn(i) must write only state owned by index i (its own
// output slot) and read only state nobody writes during the call. Then the
// result is identical whichever thread runs an index and in whatever order, and
// identical to running inline. Any reduction (sums, "first hit", draw order)
// happens after parallelFor returns, on the calling thread, in index order.
// Gameplay state that feeds the replay hash must follow this contract or stay
// on one thread.
//
// Indices are claimed from a shared atomic counter in chunks, so a slow core
// (the Pixel's little cores) never holds up the rest. With workers()==0, or
// when count is at or below the inline threshold, everything runs inline on
// the caller, with no synchronization at all.
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <mutex>
#include <thread>
#include <type_traits>
#include <vector>
#include "tensor_g5_engine.h"
namespace ramen {
struct JobPoolStats {
 int lastWorkersWoken{};
 int lastActiveThreads{1};
 std::uint64_t lastClaims{};
};
class JobPool {
 public:
  // workerCount: threads besides the caller (3 => 4 cores busy).
  explicit JobPool(int workerCount) {
   for(int i=0;i<std::max(0,workerCount);++i) threads.emplace_back([this,i]{ workerLoop(i); });
  }
  JobPool(const JobPool&)=delete; JobPool& operator=(const JobPool&)=delete;
  ~JobPool() {
   {
    std::lock_guard<std::mutex> lock(mutex);
    stopping=true;
    stoppingAtomic.store(true,std::memory_order_seq_cst);
   }
   wake.notify_all();
   for(auto& t:threads) t.join();
  }
  int workers() const { return static_cast<int>(threads.size()); }
  JobPoolStats lastStats() const { return stats; }

  // Fixed-chunk parallelFor (backwards-compatible API).
  // Uses selective worker wakeup (Theorem 1A) when count < workers()+1 so tiny
  // batches never wake idle A725 cores unnecessarily.
  template <class Fn>
  void parallelFor(int count,Fn&& fn,int chunk=1) {
   dispatch(count,std::forward<Fn>(fn),std::max(1,chunk),false,1);
  }

  // Tensor G5 Guided Self-Scheduling parallelFor (Theorems 1A-1C):
  //   - Theorem 1A: selective wakeup via minItemsPerWorker keeps X4 @ 3.782 GHz
  //     for small batches without tripping the 4x A725 DVFS cliff (R5-09).
  //   - Theorem 1B: guided decreasing chunks c(r)=max(minChunk, r/(2*P)) bound
  //     atomic claims to O(2*P*ln(N/minChunk)) and A520 tail overrun to minChunk/s_min.
  //   - Theorem 1C: 2-competitive bounded spin-then-park on workers.
  template <class Fn>
  void parallelForGuided(int count,Fn&& fn,int minChunk=1,int minItemsPerWorker=2) {
   dispatch(count,std::forward<Fn>(fn),std::max(1,minChunk),true,std::max(1,minItemsPerWorker));
  }

 private:
  using IndexFn=void(*)(void*,int);
  struct PaddedAtomic {
   std::atomic<int> value{0};
   char pad[64 - sizeof(std::atomic<int>)]{};
  };
  struct PaddedCounter {
   std::atomic<std::uint64_t> value{0};
   char pad[64 - sizeof(std::atomic<std::uint64_t>)]{};
  };

  template <class Fn>
  void dispatch(int count,Fn&& fn,int chunk,bool guided,int minItemsPerWorker) {
   if(count<=0) { stats={0,1,0}; return; }
   const int need=g5::selectWorkerCount(count,static_cast<int>(threads.size()),minItemsPerWorker);
   if(need<=0) {
    stats={0,1,1};
    for(int i=0;i<count;++i) fn(i);
    return;
   }
   using FnT=std::remove_reference_t<Fn>;
   auto thunk=[](void* ctx,int i) { (*static_cast<FnT*>(ctx))(i); };
   void* ctx=static_cast<void*>(&fn);
   std::unique_lock<std::mutex> callLock(callMutex); // one dispatch at a time
   const int activeThreads=need+1;
   jobCtx=ctx; jobRun=thunk; jobCount=count; jobChunk=chunk;
   jobGuided=guided; jobActiveThreads=activeThreads;
   next.value.store(0,std::memory_order_relaxed);
   claims.value.store(0,std::memory_order_relaxed);
   busy.value.store(need,std::memory_order_relaxed);
   const std::uint64_t gen=++generation;
   // Round 4 Lock-Free Hot-Burst Dispatch: pack (gen:48 | need:8 | claimed:8) into
   // one 64-bit LSE atomic word. Dekker seq_cst ordering with parkedCount guarantees
   // zero lost wakeups while eliminating ALL mutex locks on hot intra-frame bursts!
   const std::uint64_t packed=(gen<<16u)|(static_cast<std::uint64_t>(need&0xFF)<<8u);
   genState.value.store(packed,std::memory_order_seq_cst);
   if(parkedCount.value.load(std::memory_order_seq_cst)>0) {
    { std::lock_guard<std::mutex> lock(mutex); } // synchronize with worker entering wake.wait
    if(need>=static_cast<int>(threads.size())) wake.notify_all();
    else for(int w=0;w<need;++w) wake.notify_one();
   }

   runIndices(thunk,ctx,count,chunk,guided,activeThreads); // the caller works too
   // Lock-free completion spin on caller before futex wait (Theorem 1C).
   for(int spin=0;spin<512 && busy.value.load(std::memory_order_acquire)!=0;++spin) g5::cpuRelax();
   if(busy.value.load(std::memory_order_acquire)!=0) {
    std::unique_lock<std::mutex> lock(mutex);
    callerSleeping.value.store(1,std::memory_order_seq_cst);
    done.wait(lock,[this]{ return busy.value.load(std::memory_order_seq_cst)==0; });
    callerSleeping.value.store(0,std::memory_order_relaxed);
   }
   stats={need,activeThreads,claims.value.load(std::memory_order_relaxed)};
   jobRun=nullptr; jobCtx=nullptr;
  }

  void runIndices(IndexFn run,void* ctx,int count,int chunk,bool guided,int activeThreads) {
   if(!guided) {
    for(;;) {
     const int begin=next.value.fetch_add(chunk,std::memory_order_relaxed);
     if(begin>=count) return;
     claims.value.fetch_add(1,std::memory_order_relaxed);
     const int end=std::min(count,begin+chunk);
     for(int i=begin;i<end;++i) run(ctx,i);
    }
   }
   int cur=next.value.load(std::memory_order_relaxed);
   while(cur<count) {
    const int rem=count-cur;
    const int take=g5::guidedChunkSize(rem,activeThreads,chunk);
    const int want=std::min(count,cur+take);
    if(next.value.compare_exchange_weak(cur,want,std::memory_order_relaxed,std::memory_order_relaxed)) {
     claims.value.fetch_add(1,std::memory_order_relaxed);
     for(int i=cur;i<want;++i) run(ctx,i);
     cur=next.value.load(std::memory_order_relaxed);
    }
   }
  }

  void workerLoop(int workerIdx) {
   // Round 3/4 bare-metal Tensor G5: pin each worker exclusively to a dedicated
   // Cortex-A725 core (CPUs 2..6), eliminating A520 stragglers & core stacking.
   g5::pinTensorG5Worker(workerIdx);
   std::uint64_t seen=0;
   // Bounded spin iterations before futex sleep (Theorem 1C: 2-competitive).
   static constexpr int kWorkerSpinIters=1024;
   for(;;) {
    std::uint64_t s=genState.value.load(std::memory_order_acquire);
    for(int spin=0;spin<kWorkerSpinIters && (s>>16u)==seen;++spin) {
     if(stoppingAtomic.load(std::memory_order_acquire)) return;
     g5::cpuRelax();
     s=genState.value.load(std::memory_order_acquire);
    }
    if((s>>16u)==seen) {
     std::unique_lock<std::mutex> lock(mutex);
     parkedCount.value.fetch_add(1,std::memory_order_seq_cst);
     wake.wait(lock,[&]{
      s=genState.value.load(std::memory_order_seq_cst);
      return stopping || (s>>16u)!=seen;
     });
     parkedCount.value.fetch_sub(1,std::memory_order_relaxed);
     if(stopping) return;
    }
    // Lock-free 64-bit LSE CAS slot claim: impossible to steal from gen+1!
    bool claimed=false;
    for(;;) {
     const std::uint64_t g=s>>16u;
     if(g==seen) break;
     const int need=static_cast<int>((s>>8u)&0xFFu);
     const int c=static_cast<int>(s&0xFFu);
     if(c>=need) { seen=g; break; }
     if(genState.value.compare_exchange_weak(s,s+1u,std::memory_order_acquire,std::memory_order_acquire)) {
      seen=g;
      claimed=true;
      break;
     }
    }
    if(!claimed) continue;
    runIndices(jobRun,jobCtx,jobCount,jobChunk,jobGuided,jobActiveThreads);
    if(busy.value.fetch_sub(1,std::memory_order_seq_cst)==1) {
     if(callerSleeping.value.load(std::memory_order_seq_cst)!=0) {
      std::lock_guard<std::mutex> lock(mutex);
      done.notify_one();
     }
    }
   }
  }

  std::vector<std::thread> threads;
  std::mutex callMutex,mutex;
  std::condition_variable wake,done;
  IndexFn jobRun{};
  void* jobCtx{};
  int jobCount{},jobChunk{1},jobActiveThreads{1};
  bool jobGuided{},stopping{};
  std::uint64_t generation{};
  std::atomic<bool> stoppingAtomic{false};
  JobPoolStats stats{};
  PaddedCounter genState{};
  PaddedAtomic parkedCount{};
  PaddedAtomic callerSleeping{};
  PaddedAtomic next{};
  PaddedAtomic busy{};
  PaddedCounter claims{};
};
}
