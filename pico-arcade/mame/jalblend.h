/* Jaleco's blending: the pens' colours only; sprites are drawn opaque */
#pragma once
#include "emu.h"
class jaleco_blend_device : public device_t
{
public:
	jaleco_blend_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
	static rgb_t func(rgb_t dest, rgb_t add, u8 alpha)
	{
		int r = dest.r(), g = dest.g(), b = dest.b(); const int ir = add.r(), ig = add.g(), ib = add.b();
		r = alpha & 4 ? r - ir : r + ir; g = alpha & 2 ? g - ig : g + ig; b = alpha & 1 ? b - ib : b + ib;
		return rgb_t(u8(std::max(0, std::min(255, r))), u8(std::max(0, std::min(255, g))), u8(std::max(0, std::min(255, b))));
	}
	void drawgfx(palette_device &, gfx_element *gfx, bitmap_ind16 &b, const rectangle &c, u32 code, u32 color, bool fx, bool fy, int x, int y, u8 t) { gfx->transpen(b, c, code, color, fx, fy, x, y, t); }
};
extern const device_creator<jaleco_blend_device> JALECO_BLEND;
