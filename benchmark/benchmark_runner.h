/*
Copyright 2026 The DagFrame Authors

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

    http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
*/

#pragma once

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <string>
#include <vector>

#include "frame/dag_frame.h"
#include "util/timer.h"

namespace dag_frame {
namespace benchmark {

// A precise waiter using spin-wait for lowest possible latency measurement.
class PreciseWaiter {
 public:
  PreciseWaiter() : done_(false) {}

  Callback NewJob() { return [this]() { Finish(); }; }

  void Wait() {
    while (!done_.load(std::memory_order_acquire)) {
      // spin
    }
  }

 private:
  void Finish() { done_.store(true, std::memory_order_release); }

  std::atomic<bool> done_;
};

struct BenchmarkStats {
  double avg_us = 0;
  double min_us = 0;
  double max_us = 0;
  double p50_us = 0;
  double p95_us = 0;
  double p99_us = 0;
  double throughput = 0;
  double total_us = 0;
  int rounds = 0;
};

inline BenchmarkStats ComputeStats(std::vector<double>& latencies) {
  BenchmarkStats stats;
  if (latencies.empty())
    return stats;

  stats.rounds = static_cast<int>(latencies.size());
  std::sort(latencies.begin(), latencies.end());

  double sum = 0;
  for (double v : latencies)
    sum += v;
  stats.avg_us = sum / latencies.size();
  stats.min_us = latencies.front();
  stats.max_us = latencies.back();
  stats.total_us = sum;

  auto percentile = [&](double p) -> double {
    double idx = p * (latencies.size() - 1);
    size_t lo = static_cast<size_t>(idx);
    size_t hi = lo + 1;
    if (hi >= latencies.size())
      return latencies.back();
    double frac = idx - lo;
    return latencies[lo] * (1.0 - frac) + latencies[hi] * frac;
  };

  stats.p50_us = percentile(0.50);
  stats.p95_us = percentile(0.95);
  stats.p99_us = percentile(0.99);

  if (stats.avg_us > 0) {
    stats.throughput = 1000000.0 / stats.avg_us;
  }
  return stats;
}

inline void PrintResults(const std::string& name, const BenchmarkStats& stats) {
  printf("\n=== %s Benchmark ===\n", name.c_str());
  printf("Rounds: %d\n\n", stats.rounds);
  printf("Performance Results:\n");
  printf("  Average Latency:  %.2f us\n", stats.avg_us);
  printf("  Min Latency:      %.2f us\n", stats.min_us);
  printf("  Max Latency:      %.2f us\n", stats.max_us);
  printf("  P50 Latency:      %.2f us\n", stats.p50_us);
  printf("  P95 Latency:      %.2f us\n", stats.p95_us);
  printf("  P99 Latency:      %.2f us\n", stats.p99_us);
  printf("  Throughput:        ~%.0f ops/sec\n", stats.throughput);
  printf("  Total Time:        %.2f ms\n", stats.total_us / 1000.0);
  printf("\n%s cost time: %.5g microseconds\n", name.c_str(), stats.avg_us);
}

// Run benchmark: warmup + timed rounds.
// DagFrame::Execute(0, callback) passes Callback as graph context field 0.
inline BenchmarkStats RunBenchmark(dag_frame::DagFrame* frame, int warmup_rounds,
                                   int benchmark_rounds) {
  using Clock = std::chrono::high_resolution_clock;

  // Warmup
  for (int i = 0; i < warmup_rounds; ++i) {
    PreciseWaiter waiter;
    Callback done = waiter.NewJob();
    int32_t ret = frame->Execute(0, &done);
    if (ret != 0)
      done();
    waiter.Wait();
  }

  // Timed rounds
  std::vector<double> latencies;
  latencies.reserve(benchmark_rounds);

  for (int i = 0; i < benchmark_rounds; ++i) {
    PreciseWaiter waiter;
    Callback done = waiter.NewJob();

    auto t0 = Clock::now();
    int32_t ret = frame->Execute(0, &done);
    if (ret != 0)
      done();
    waiter.Wait();
    auto t1 = Clock::now();

    double us = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count() / 1000.0;
    latencies.push_back(us);
  }

  return ComputeStats(latencies);
}

}  // namespace benchmark
}  // namespace dag_frame
