#pragma once

#include "phoneme/base/Types.hpp"

// Canvas supersampling factor.  The MIDP canvas image is allocated at N times
// the logical LCDUI resolution and every primitive is rendered at that device
// resolution; the host presents the N-times frame scaled to the screen.  Text
// is therefore rasterized at N times the logical font size instead of being
// magnified after the fact (same idea as J2ME-Loader-HD's supersampled canvas).
#ifndef PHONEME_CANVAS_SCALE
#define PHONEME_CANVAS_SCALE 2
#endif

namespace phoneme {

#if defined(PHONEME_WEB)
inline constexpr i32 canvas_pixel_scale = 1;
#else
inline constexpr i32 canvas_pixel_scale = PHONEME_CANVAS_SCALE;
#endif
static_assert(canvas_pixel_scale >= 1, "canvas pixel scale must be >= 1");

} // namespace phoneme
