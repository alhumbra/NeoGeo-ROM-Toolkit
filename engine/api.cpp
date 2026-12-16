// NRT 0.7.2 Alpha, 2026-12-16. Added or adapted for the Qt GUI. See NOTICE.txt.
// Adapted from scrap_a Neo-CMC v3.3 testmain.cpp
#include <QByteArray>
#include <stdexcept>
#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "prot_cmc.h"
#include "prot_kof2k2.h"
#include "prot_kof98.h"
#include "prot_pcm2.h"
#include "prot_pvc.h"
#include "prot_sma.h"

enum CFLAG { cmc42, cmc50, cnull };

enum VFLAG { pcmSwap, enc, vnull };

QByteArray cryptRom(QByteArray data, int titleID, char functionflag,
                    bool encflag, const char *sub) {
  cmc_prot_device obj_m_cmc_prot;
  auto m_cmc_prot = &obj_m_cmc_prot;
  pcm2_prot_device obj_m_pcm2_prot;
  auto m_pcm2_prot = &obj_m_pcm2_prot;
  pvc_prot_device obj_m_pvc_prot;
  auto m_pvc_prot = &obj_m_pvc_prot;
  sma_prot_device obj_m_sma_prot;
  auto m_sma_prot = &obj_m_sma_prot;
  kof2002_prot_device obj_m_kof2002_prot;
  auto m_kof2002_prot = &obj_m_kof2002_prot;
  kof98_prot_device obj_m_kof98_prot;
  auto m_kof98_prot = &obj_m_kof98_prot;

  uint32_t rom_size = data.size(), fixed_size = rom_size;
  int extra_xor = 0, value = -1;
  enum CFLAG cflag = cnull;
  enum VFLAG vflag = vnull;
  uint32_t (*p_dec)(uint8_t *, uint32_t) = 0;
  uint32_t (*p_enc)(uint8_t *, uint32_t) = 0;

  constexpr int MB = 1048576;
  int n = rom_size;
  if (functionflag == 'P') {
    int want = titleID == 242                     ? (encflag ? 5 : 6)
               : titleID == 265 || titleID == 266 ? 5
               : titleID == 271                   ? (encflag ? 8 : 9)
               : titleID <= 257                   ? 9
                                                  : 8;
    if (n != want * MB)
      throw 1;
    if (titleID == 242 || titleID == 271)
      data.append(QByteArray((titleID == 242 ? 6 : 9) * MB - n, 0));
  } else if (functionflag == 'C') {
    if (n != 8 * MB && n != 16 * MB && n != 32 * MB && n != 48 * MB &&
        n != 64 * MB)
      throw 1;
  } else if (functionflag == 'M') {
    if (n != 131072 && n != 262144 && n != 524288)
      throw 1;
  } else if (functionflag == 'V') {
    if (n != 16 * MB && !(titleID == 267 && n == 4 * MB))
      throw 1;
  } else if (functionflag != 'S' || n == 0 || n % 32)
    throw 1;
  QByteArray tmp((functionflag == 'M' || functionflag == 'S') ? n : 0, 0);
  auto rom = (uint8_t *)data.data();
  auto rom_fixed = (uint8_t *)tmp.data();
  switch (titleID) {

  case 70: // zupapa
    cflag = cmc42;
    vflag = vnull;
    extra_xor = ZUPAPA_GFX_KEY;
    break;

  case 242: // kof98
    p_dec = m_kof98_prot->decrypt_68k;
    p_enc = m_kof98_prot->encrypt_68k;
    cflag = cnull;
    vflag = vnull;
    extra_xor = 0;
    break;

  case 251: // kof99
    p_dec = m_sma_prot->kof99_decrypt_68k;
    p_enc = m_sma_prot->kof99_encrypt_68k;
    cflag = cmc42;
    vflag = vnull;
    extra_xor = KOF99_GFX_KEY;
    break;

  case 252: // ganryu
    cflag = cmc42;
    vflag = vnull;
    extra_xor = GANRYU_GFX_KEY;
    break;

  case 253: // garou
    if (!strcmp(sub, "h")) {
      p_dec = m_sma_prot->garouh_decrypt_68k;
      p_enc = m_sma_prot->garouh_encrypt_68k;
    } else {
      p_dec = m_sma_prot->garou_decrypt_68k;
      p_enc = m_sma_prot->garou_encrypt_68k;
    }
    cflag = cmc42;
    vflag = vnull;
    extra_xor = GAROU_GFX_KEY;
    break;

  case 254: // s1945p
    cflag = cmc42;
    vflag = vnull;
    extra_xor = S1945P_GFX_KEY;
    break;

  case 255: // preisle2
    cflag = cmc42;
    vflag = vnull;
    extra_xor = PREISLE2_GFX_KEY;
    break;

  case 256: // mslug3
    if (!strcmp(sub, "a")) {
      p_dec = m_sma_prot->mslug3a_decrypt_68k;
      p_enc = m_sma_prot->mslug3a_encrypt_68k;
    } else {
      p_dec = m_sma_prot->mslug3_decrypt_68k;
      p_enc = m_sma_prot->mslug3_encrypt_68k;
    }
    cflag = cmc42;
    vflag = vnull;
    extra_xor = MSLUG3_GFX_KEY;
    break;

  case 257: // kof2000
    p_dec = m_sma_prot->kof2000_decrypt_68k;
    p_enc = m_sma_prot->kof2000_encrypt_68k;
    cflag = cmc50;
    vflag = vnull;
    extra_xor = KOF2000_GFX_KEY;
    break;

  case 259: // bangbead
    cflag = cmc42;
    vflag = vnull;
    extra_xor = BANGBEAD_GFX_KEY;
    break;

  case 260: // nitd
    cflag = cmc42;
    vflag = vnull;
    extra_xor = NITD_GFX_KEY;
    break;

  case 261: // sengoku3
    cflag = cmc42;
    vflag = vnull;
    extra_xor = SENGOKU3_GFX_KEY;
    break;

  case 262: // kof2001
    cflag = cmc50;
    vflag = vnull;
    extra_xor = KOF2001_GFX_KEY;
    break;

  case 263: // mslug4
    cflag = cmc50;
    vflag = enc;
    value = 8;
    extra_xor = MSLUG4_GFX_KEY;
    break;

  case 264: // rotd
    cflag = cmc50;
    vflag = enc;
    value = 16;
    extra_xor = ROTD_GFX_KEY;
    break;

  case 265: // kof2002
    p_dec = m_kof2002_prot->kof2002_decrypt_68k;
    p_enc = m_kof2002_prot->kof2002_encrypt_68k;
    cflag = cmc50;
    vflag = pcmSwap;
    value = 0;
    extra_xor = KOF2002_GFX_KEY;
    break;

  case 266: // matrim
    p_dec = m_kof2002_prot->matrim_decrypt_68k;
    p_enc = m_kof2002_prot->matrim_encrypt_68k;
    cflag = cmc50;
    vflag = pcmSwap;
    value = 1;
    extra_xor = MATRIM_GFX_KEY;
    break;

  case 267: // pnyaa
    cflag = cmc50;
    vflag = enc;
    value = 4;
    extra_xor = PNYAA_GFX_KEY;
    break;

  case 268: // mslug5
    p_dec = m_pvc_prot->mslug5_decrypt_68k;
    p_enc = m_pvc_prot->mslug5_encrypt_68k;
    cflag = cmc50;
    vflag = pcmSwap;
    value = 2;
    extra_xor = MSLUG5_GFX_KEY;
    break;

  case 269: // svc
    p_dec = m_pvc_prot->svc_px_decrypt;
    p_enc = m_pvc_prot->svc_px_encrypt;

    cflag = cmc50;
    vflag = pcmSwap;
    value = 3;
    extra_xor = SVC_GFX_KEY;
    break;

  case 270: // samsho5
    p_dec = m_kof2002_prot->samsho5_decrypt_68k;
    p_enc = m_kof2002_prot->samsho5_encrypt_68k;
    cflag = cmc50;
    vflag = pcmSwap;
    value = 4;
    extra_xor = SAMSHO5_GFX_KEY;
    break;

  case 271: // kof2003
    if (!strcmp(sub, "h")) {
      p_dec = m_pvc_prot->kof2003h_decrypt_68k;
      p_enc = m_pvc_prot->kof2003h_encrypt_68k;
    } else {
      p_dec = m_pvc_prot->kof2003_decrypt_68k;
      p_enc = m_pvc_prot->kof2003_encrypt_68k;
    }
    // m_pvc_prot->kof2003_decrypt_68k(cpuregion, cpuregion_size);
    cflag = cmc50;
    vflag = pcmSwap;
    value = 5;
    extra_xor = KOF2003_GFX_KEY;
    break;

  case 272: // samsh5sp
    p_dec = m_kof2002_prot->samsh5sp_decrypt_68k;
    p_enc = m_kof2002_prot->samsh5sp_encrypt_68k;
    cflag = cmc50;
    vflag = pcmSwap;
    value = 6;
    extra_xor = SAMSHO5SP_GFX_KEY;
    break;

  default:
    break;
  }

  if (functionflag == 'C' || functionflag == 'c') { // C-ROM
    if (cflag == cmc42) {
      if (encflag == 1) {
        m_cmc_prot->cmc42_gfx_encrypt(rom, rom_size, extra_xor);
      } else if (encflag == 0) {
        m_cmc_prot->cmc42_gfx_decrypt(rom, rom_size, extra_xor);
      }
    } else if (cflag == cmc50) {
      if (encflag == 1) {
        m_cmc_prot->cmc50_gfx_encrypt(rom, rom_size, extra_xor);
      } else if (encflag == 0) {
        m_cmc_prot->cmc50_gfx_decrypt(rom, rom_size, extra_xor);
      }
    } else {
      throw 1;
    }
  } else if (functionflag == 'S' || functionflag == 's') { // S-ROM
    if (encflag == 1) {
      memcpy(rom_fixed, rom + rom_size - fixed_size, fixed_size);
      m_cmc_prot->sfix_encrypt(rom, rom_size, rom_fixed, fixed_size);
    } else if (encflag == 0) {
      m_cmc_prot->sfix_decrypt(rom, rom_size, rom_fixed, fixed_size);
      memcpy(rom + rom_size - fixed_size, rom_fixed, fixed_size);
    }
  } else if (functionflag == 'M' || functionflag == 'm') { // M-ROM
    if (encflag == 1) {
      memcpy(rom_fixed, rom, rom_size);
      m_cmc_prot->cmc50_m1_encrypt(rom_fixed, rom_size, rom, rom_size);
    } else if (encflag == 0) {
      memcpy(rom_fixed, rom, rom_size);
      m_cmc_prot->cmc50_m1_decrypt(rom_fixed, rom_size, rom, rom_size);
    }

  } else if (functionflag == 'V' || functionflag == 'v') { // V-ROM
    if (value == -1) {
      throw 1;
    }
    if (vflag == pcmSwap) {
      if (encflag == 1) {
        m_pcm2_prot->unswap(rom, rom_size, value);
      } else if (encflag == 0) {
        m_pcm2_prot->swap(rom, rom_size, value);
      }
    } else if (vflag == enc) {
      if (encflag == 1) {
        m_pcm2_prot->encrypt(rom, rom_size, value);
      } else if (encflag == 0) {
        m_pcm2_prot->decrypt(rom, rom_size, value);
      }
    } else {
      throw 1;
    }
  } else if (functionflag == 'P' || functionflag == 'p') { // P-ROM
    if (p_enc == 0 || p_dec == 0) {
      throw 1;
    }
    if (encflag == 1) {
      rom_size = p_enc(rom, data.size());
    } else if (encflag == 0) {
      rom_size = p_dec(rom, data.size());
    }

  } else {
    throw 1;
  }

  if (titleID == 242 && functionflag == 'P')
    rom_size = (encflag ? 6 : 5) * MB;
  data.resize(rom_size);
  return data;
}
