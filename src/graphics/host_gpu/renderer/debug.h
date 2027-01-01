#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_DEBUG_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_DEBUG_H_

#include "common/emulatorConfig.h"
#include "graphics/host_gpu/vulkanCommon.h"

#include <cstdint>
#include <cstdlib>

namespace Libs::Graphics {

class CommandBuffer;

namespace HW {
class UserConfig;
struct ScanModeControl;
struct ScreenViewport;
} // namespace HW

struct ScissorRect {
	int left   = 0;
	int top    = 0;
	int right  = 0;
	int bottom = 0;
};

inline bool graphics_debug_dump_enabled() {
	return Config::GraphicsDebugDumpEnabled() &&
	       Config::GetPrintfDirection() != Config::LogDirection::Silent;
}

// Whether to look over the graphics state of every draw and report what the emulator cannot do.
//
// KYTY_STATE_CHECKS=1 asks for the checks; a run that dumps pictures checks anyway, and so does a build
// made for validation. Nothing depends on the answer: what the checks find goes to the log, and the
// states they name are rare enough that a scene either has them or has not.
//
// They used to come with the statistics. Both is wrong: the checks cost the thread that records the
// frame on every draw of it - the viewport one alone reads a dozen register groups and works out how
// their scissor rectangles intersect - and the frame rate the statistics report is not the frame rate
// the checks would slow down. A card that is kept busy by the emulator's own work, as a 4 GB one is at
// a small render size, is the one that can least afford them.
inline bool state_checks_enabled() {
	// A number given is an answer taken, so that a build made for validation can be run without them.
	static const bool decided = [] {
		const char* const value = std::getenv("KYTY_STATE_CHECKS");
		if (value != nullptr && value[0] != '\0') {
			return value[0] == '1';
		}
#if defined(KYTY_DEBUG_VALID_BUILD)
		return true;
#else
		return false;
#endif
	}();
	return decided || graphics_debug_dump_enabled();
}

inline uint32_t render_target_mask_slot(uint32_t mask, uint32_t slot) {
	return (mask >> (slot * 4u)) & 0x0fu;
}

void        uc_print(const char* func, const HW::UserConfig& uc);
void        uc_check(const HW::UserConfig& uc);
void        hw_print(const CommandBuffer& buffer);
void        hw_check(const CommandBuffer& buffer);
ScissorRect calc_final_scissor(const HW::ScreenViewport& vp, const HW::ScanModeControl& smc,
                                 vk::Extent2D extent, uint32_t viewport_index);

} // namespace Libs::Graphics

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_DEBUG_H_
