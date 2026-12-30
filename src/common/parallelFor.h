#ifndef KYTY_COMMON_PARALLELFOR_H_
#define KYTY_COMMON_PARALLELFOR_H_

#include "common/envNumber.h"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <thread>
#include <vector>

namespace Common {

// More threads than this only add contention to a compile pool, and a typo must not spawn
// thousands of them.
inline constexpr uint64_t MaxWorkerThreads = 64;

// Hardware threads minus one (minimum 1), with optional KYTY_SHADER_THREADS override.
inline size_t ParallelThreads() {
	const size_t hw = std::thread::hardware_concurrency();
	const size_t default_threads = hw > 1 ? hw - 1 : 1;
	if (const auto parsed = EnvWhole("KYTY_SHADER_THREADS"); parsed && *parsed > 0) {
		return static_cast<size_t>(std::min(*parsed, MaxWorkerThreads));
	}
	return default_threads;
}

// Threads that build pipelines while the game runs. The GPU thread and the recording thread go on
// meanwhile, and the driver takes much memory for a large pipeline.
inline size_t PipelineBuildThreads() {
	return std::clamp<size_t>(ParallelThreads(), 3, 10) - 2;
}

// Threads that fill the shader cache before the game starts. Nothing of the game runs then, so all
// of the processor works, and KYTY_SHADER_THREADS - which is there to leave cores to the game - does
// not hold them back. A 4 GB card with a modest CPU caches a new area in minutes that way rather than
// in the tens of minutes that its live compile limit allows. KYTY_WARMUP_THREADS overrides it.
inline size_t WarmUpThreads() {
	if (const auto parsed = EnvWhole("KYTY_WARMUP_THREADS"); parsed && *parsed > 0) {
		return static_cast<size_t>(std::min(*parsed, MaxWorkerThreads));
	}
	const size_t hw = std::thread::hardware_concurrency();
	return hw > 1 ? hw : 1;
}

// Calls job(i) for every i below count on up to ParallelThreads() threads, the caller included.
template <typename Job>
void ParallelFor(size_t count, const Job& job, size_t threads = ParallelThreads()) {
	std::atomic_size_t next = 0;
	const auto         work = [&] {
		for (auto i = next++; i < count; i = next++) {
			job(i);
		}
	};
	std::vector<std::jthread> helpers;
	for (auto i = std::min(count, threads); i > 1; i--) {
		helpers.emplace_back(work);
	}
	work();
}

// The same for the work that fills the shader cache before the game runs, which takes the whole
// processor. The log and the overlay show the same number, because both call WarmUpThreads().
template <typename Job>
void WarmUpFor(size_t count, const Job& job) {
	ParallelFor(count, job, WarmUpThreads());
}

} // namespace Common

#endif // KYTY_COMMON_PARALLELFOR_H_
