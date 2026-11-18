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
#include <functional>
#include <mutex>
#include <thread>
#include <vector>
namespace ramen {
class JobPool {
 public:
  // workerCount: threads besides the caller (3 => 4 cores busy).
  explicit JobPool(int workerCount) {
   for(int i=0;i<std::max(0,workerCount);++i) threads.emplace_back([this]{ workerLoop(); });
  }
  JobPool(const JobPool&)=delete; JobPool& operator=(const JobPool&)=delete;
  ~JobPool() {
   { std::lock_guard<std::mutex> lock(mutex); stopping=true; }
   wake.notify_all();
   for(auto& t:threads) t.join();
  }
  int workers() const { return static_cast<int>(threads.size()); }
  // Runs fn(i) for i in [0,count). chunk: indices claimed per grab.
  void parallelFor(int count,const std::function<void(int)>& fn,int chunk=1) {
   if(count<=0) return;
   if(threads.empty() || count<=1) { for(int i=0;i<count;++i) fn(i); return; }
   std::unique_lock<std::mutex> callLock(callMutex); // one parallelFor at a time
   {
    std::lock_guard<std::mutex> lock(mutex);
    job=&fn; jobCount=count; jobChunk=std::max(1,chunk);
    next.store(0,std::memory_order_relaxed);
    busy=static_cast<int>(threads.size());
    ++generation;
   }
   wake.notify_all();
   runIndices(fn,count,jobChunk); // the caller works too
   std::unique_lock<std::mutex> lock(mutex);
   done.wait(lock,[this]{ return busy==0; });
   job=nullptr;
  }
 private:
  void runIndices(const std::function<void(int)>& fn,int count,int chunk) {
   for(;;) {
    const int begin=next.fetch_add(chunk,std::memory_order_relaxed);
    if(begin>=count) return;
    const int end=std::min(count,begin+chunk);
    for(int i=begin;i<end;++i) fn(i);
   }
  }
  void workerLoop() {
   unsigned long long seen=0;
   for(;;) {
    const std::function<void(int)>* fn; int count,chunk;
    {
     std::unique_lock<std::mutex> lock(mutex);
     wake.wait(lock,[&]{ return stopping || generation!=seen; });
     if(stopping) return;
     seen=generation; fn=job; count=jobCount; chunk=jobChunk;
    }
    runIndices(*fn,count,chunk);
    { std::lock_guard<std::mutex> lock(mutex); if(--busy==0) done.notify_one(); }
   }
  }
  std::vector<std::thread> threads;
  std::mutex callMutex,mutex;
  std::condition_variable wake,done;
  const std::function<void(int)>* job{};
  int jobCount{},jobChunk{1},busy{};
  unsigned long long generation{};
  bool stopping{};
  std::atomic<int> next{0};
};
}
