// license:LGPL-2.1+
// copyright-holders:Angelo Salese
/***************************************************************************

    Seibu CRTC device

***************************************************************************/

#ifndef MAME_SEIBU_SEIBU_CRTC_H
#define MAME_SEIBU_SEIBU_CRTC_H

#pragma once


//**************************************************************************
//  TYPE DEFINITIONS
//**************************************************************************

// ======================> seibu_crtc_device

class seibu_crtc_device : public device_t,
							public device_video_interface
{
public:
	// construction/destruction
	seibu_crtc_device(const machine_config &mconfig, const char *tag, device_t *owner, uint32_t clock);

	auto decrypt_key_callback() { return m_decrypt_key_cb.bind(); }
	auto layer_en_callback() { return m_layer_en_cb.bind(); }
	auto layer_scroll_callback() { return m_layer_scroll_cb.bind(); }
	auto reg_1a_callback() { return m_reg_1a_cb.bind(); }
	auto layer_scroll_base_callback() { return m_layer_scroll_base_cb.bind(); }

	// I/O operations
	void write(offs_t offset, uint16_t data);
	void write_alt(offs_t offset, uint16_t data);
	uint16_t read(offs_t offset);
	uint16_t read_alt(offs_t offset);
	void decrypt_key_w(offs_t offset, uint16_t data, uint16_t mem_mask = ~0);
	void layer_en_w(offs_t offset, uint16_t data, uint16_t mem_mask = ~0);
	uint16_t reg_1a_r();
	void reg_1a_w(offs_t offset, uint16_t data, uint16_t mem_mask = ~0);
	void layer_scroll_w(offs_t offset, uint16_t data, uint16_t mem_mask = ~0);
	void layer_scroll_base_w(offs_t offset, uint16_t data, uint16_t mem_mask = ~0);

	void seibu_crtc_vregs(address_map &map);
	uint16_t m_regs[0x28] = {}; uint16_t read_word(offs_t a) { return a == 0x0d ? reg_1a_r() : a < 0x28 ? m_regs[a] : 0; } void write_word(offs_t a, uint16_t d);
protected:
	// device-level overrides
	virtual void device_start() override;
	virtual void device_reset() override;

private:
	devcb_write16       m_decrypt_key_cb;
	devcb_write16       m_layer_en_cb;
	devcb_write16       m_layer_scroll_cb;
	devcb_write16       m_reg_1a_cb;
	devcb_write16       m_layer_scroll_base_cb;

	uint16_t m_reg_1a;
};


// device type definition
DECLARE_DEVICE_TYPE(SEIBU_CRTC, seibu_crtc_device)

#endif // MAME_SEIBU_SEIBU_CRTC_H
