// license:BSD-3-Clause
// copyright-holders:S. Smith,David Haywood,Fabio Priuli


#ifndef MAME_BUS_NEOGEO_PROT_KOF2K2_H
#define MAME_BUS_NEOGEO_PROT_KOF2K2_H

#include <stdint.h>

#pragma once

//DECLARE_DEVICE_TYPE(NG_KOF2002_PROT, kof2002_prot_device)

#define MCFG_KOF2002_PROT_ADD(_tag) \
	MCFG_DEVICE_ADD(_tag, NG_KOF2002_PROT, 0)


class kof2002_prot_device /*: public device_t*/
{
public:
	// construction/destruction
	//kof2002_prot_device(const machine_config &mconfig, const char *tag, device_t *owner, uint32_t clock);

	static uint32_t kof2002_decrypt_68k(uint8_t* cpurom, uint32_t cpurom_size);
	static uint32_t matrim_decrypt_68k(uint8_t* cpurom, uint32_t cpurom_size);
	static uint32_t samsho5_decrypt_68k(uint8_t* cpurom, uint32_t cpurom_size);
	static uint32_t samsh5sp_decrypt_68k(uint8_t* cpurom, uint32_t cpurom_size);

	static uint32_t kof2002_encrypt_68k(uint8_t* cpurom, uint32_t cpurom_size);
	static uint32_t matrim_encrypt_68k(uint8_t* cpurom, uint32_t cpurom_size);
	static uint32_t samsho5_encrypt_68k(uint8_t* cpurom, uint32_t cpurom_size);
	static uint32_t samsh5sp_encrypt_68k(uint8_t* cpurom, uint32_t cpurom_size);

protected:
	//virtual void device_start() override;
	//virtual void device_reset() override;
};

#endif // MAME_BUS_NEOGEO_PROT_KOF2K2_H
