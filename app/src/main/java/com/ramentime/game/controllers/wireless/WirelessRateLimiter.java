package com.ramentime.game.controllers.wireless;

/** Token-bucket rate limiter. Android-free; the clock is injectable so
 * tests drive time deterministically. One instance per limited scope
 * (per-connection input, global connections, failed auth). Thread-safe:
 * all state changes hold the instance monitor. */
public final class WirelessRateLimiter {
 /** Clock in milliseconds. Production uses System.currentTimeMillis. */
 public interface Clock {
  long nowMs();
 }

 private final double maxTokens;
 private final double refillPerMs;
 private final Clock clock;
 private double tokens;
 private long lastRefillMs;

 /** @param maxTokens bucket capacity (burst size)
  * @param refillPerSecond sustained rate */
 public WirelessRateLimiter(double maxTokens, double refillPerSecond, Clock clock) {
  if (maxTokens <= 0 || refillPerSecond <= 0 || clock == null) {
   throw new IllegalArgumentException("rate limiter needs positive capacity/rate and a clock");
  }
  this.maxTokens = maxTokens;
  this.refillPerMs = refillPerSecond / 1000.0;
  this.clock = clock;
  this.tokens = maxTokens;
  this.lastRefillMs = clock.nowMs();
 }

 /** Try to consume one token. Returns true when allowed. */
 public synchronized boolean tryAcquire() {
  long now = clock.nowMs();
  if (now > lastRefillMs) {
   tokens = Math.min(maxTokens, tokens + (now - lastRefillMs) * refillPerMs);
   lastRefillMs = now;
  }
  if (tokens >= 1.0) {
   tokens -= 1.0;
   return true;
  }
  return false;
 }

 /** Current token count (for diagnostics; refills first). */
 public synchronized double available() {
  long now = clock.nowMs();
  if (now > lastRefillMs) {
   tokens = Math.min(maxTokens, tokens + (now - lastRefillMs) * refillPerMs);
   lastRefillMs = now;
  }
  return tokens;
 }
}
