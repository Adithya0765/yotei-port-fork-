#ifndef KYTY_GRAPHICS_HOST_GPU_RENDERER_CACHE_GC_BUDGET_H_
#define KYTY_GRAPHICS_HOST_GPU_RENDERER_CACHE_GC_BUDGET_H_

#include <algorithm>
#include <cstdint>

namespace Libs::Graphics {

// Where the texture collector lets images go, for a card whose caches may fill `budget` bytes.
//
// On a card with 4 GiB or more, 40 % and 80 % of the budget are 1.6 GiB and 3.2 GiB at 4 GiB, and
// larger above it; the old fixed floors of 1.5 GiB and 3 GiB never raised them. On a 4 GB card the
// driver grants about 3.5 GiB, where those floors held the collector back until the driver took
// memory away. Using the same fractions everywhere lets the escalation start while there is still
// room, and leaves every budget of 4 GiB and more exactly as it was. Above 8 GiB the slope changes
// to leave a fixed 4.8 GiB and 1.6 GiB of headroom, as before.
struct GcThresholds {
	uint64_t pressure = 0; // From here idle images leave, and the collector looks at them every frame.
	uint64_t critical = 0; // From here they leave ever sooner and in greater numbers.
	uint64_t full     = 0; // Here what only the card holds leaves it too.
};

namespace Detail {
inline constexpr GcThresholds GcThresholdsForBudget(uint64_t budget) noexcept {
	constexpr uint64_t GiB  = 1024ull * 1024 * 1024;
	constexpr uint64_t EightGiB = 8 * GiB;
	const uint64_t     threshold = std::min(budget, EightGiB);
	// What stays free at each step, capped like the fixed rooms the old formulas subtracted.
	const uint64_t room_pressure = std::min(GiB, budget / 4);
	const uint64_t room_critical = std::min(GiB / 2, budget / 8);
	const uint64_t pressure =
	    std::min(budget - 6 * threshold / 10,
	             budget > room_pressure ? budget - room_pressure : uint64_t {0});
	const uint64_t critical =
	    std::max(pressure,
	             std::min(budget - 2 * threshold / 10,
	                      budget > room_critical ? budget - room_critical : uint64_t {0}));
	// The span from critical to full is where the number of images that leave grows, so it has to be a
	// part of the card that the collector can reach: GetTotalMemoryBudget() is already below what the
	// driver grants, and going past it is what the collector is there to prevent.
	const uint64_t full = std::max(budget, critical + room_critical);
	return {pressure, critical, full};
}
} // namespace Detail

inline constexpr GcThresholds TextureGcThresholds(uint64_t budget) noexcept {
	return Detail::GcThresholdsForBudget(budget);
}

// The buffer cache uses the same pressure and critical points with its own milder collection.
inline constexpr GcThresholds BufferGcThresholds(uint64_t budget) noexcept {
	return Detail::GcThresholdsForBudget(budget);
}

} // namespace Libs::Graphics

#endif // KYTY_GRAPHICS_HOST_GPU_RENDERER_CACHE_GC_BUDGET_H_
