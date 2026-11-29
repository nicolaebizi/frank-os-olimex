/*
 * FRANK OS
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * https://rh1.tech
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef DISPHSTX_CONFIG_H
#define DISPHSTX_CONFIG_H

// DispHSTX configuration for FRANK OS

#define DISPHSTX_PICOSDK    1       // Use PicoSDK (not PicoLibSDK)
#define USE_DISPHSTX        1       // Enable HSTX display driver

#define USE_DRAWCAN         0       // We use our own drawing code
#define USE_DRAWCAN0        0
#define USE_DRAWCAN1        0
#define USE_DRAWCAN2        0
#define USE_DRAWCAN3        0
#define USE_DRAWCAN4        0
#define USE_DRAWCAN6        0
#define USE_DRAWCAN8        0
#define USE_DRAWCAN12       0
#define USE_DRAWCAN16       0
#define USE_RAND            0
#define USE_TEXT            0

// Display output: DVI or VGA (enable exactly one)
// Override via cmake: -DFRANK_DISPLAY=VGA
#ifdef FRANK_DISPLAY_VGA
#define DISPHSTX_USE_DVI    0
#define DISPHSTX_USE_VGA    1
#else
#define DISPHSTX_USE_DVI    1
#define DISPHSTX_USE_VGA    0
#endif

// VGA pinout unused on this build (DISPHSTX_USE_VGA 0)
#define DISPHSTX_VGA_PINOUT 0       // VGA

// Olimex RP2350PC (Rev.A1) DVI pinout — proven recipe from pico-nes-olimex /
// snes-olimex / c64-olimex, RE-DERIVED for the DispHSTX structure:
//
// The upstream M2 build used DISPHSTX_DVI_PINOUT 2 ("order CLK-..D2+",
// D2+=19, D1+=17, D0+=15, CLK+=13), which on the Olimex HDMI connector
// routes the TMDS RED lane data to GPIOs 18/19 — the physical D1/GREEN
// pair — and GREEN lane data to GPIOs 16/17 (physical D2/RED pair):
// R/G comes out inverted on this board (proven on pico-nes and
// snes-olimex; c64 was 1:1, the rh1tech-modern packing inverts R/G).
//
// The Olimex fix (SWAP R/G upfront, no hardware iteration needed) maps to
// the default breakout pinout on this driver, which routes each TMDS lane
// through hstx_ctrl_hw->bit[] exactly as the proven serializer window:
//   bit0/1 of the proven PIO window (pins 12/13) = D0 pair  = lane 0 BLUE
//   bit2/3 (pins 14/15) = CK pair, embedded (HSTX generated clock) = middle
//   bit4/5 (pins 16/17) = D2 pair  = lane 2 RED    <- swapped vs upstream
//   bit6/7 (pins 18/19) = D1 pair  = lane 1 GREEN  <- swapped vs upstream
// (disphstx_dvi.c: word bits 0..9 = lane0, 10..19 = lane1, 20..29 = lane2;
//  red is packed at <<20 in DispHstxRgbToTmds* / EXPAND_TMDS lane 2.)
//
// invert_diffpairs = 0: the "-" outputs carry the INV-complement of the
// "+" output (HSTX_BIT|B16) — that is the differential signalling itself,
// not a libdvi-style diffpair inversion; no pair-level invert is applied.
#define DISPHSTX_DVI_PINOUT 0       // D0=12/13, CK=14/15, D2=16/17, D1=18/19

// Disable unused formats to save RAM
#define DISPHSTX_USE_FORMAT_1           0
#define DISPHSTX_USE_FORMAT_2           0
#define DISPHSTX_USE_FORMAT_3           0
#define DISPHSTX_USE_FORMAT_4           0
#define DISPHSTX_USE_FORMAT_6           0
#define DISPHSTX_USE_FORMAT_8           0
#define DISPHSTX_USE_FORMAT_12          0
#define DISPHSTX_USE_FORMAT_15          0
#define DISPHSTX_USE_FORMAT_16          0
#define DISPHSTX_USE_FORMAT_1_PAL       0
#define DISPHSTX_USE_FORMAT_2_PAL       0
#define DISPHSTX_USE_FORMAT_3_PAL       0
#define DISPHSTX_USE_FORMAT_4_PAL       1   // 4-bit paletted: 640x480x16 desktop mode
#define DISPHSTX_USE_FORMAT_6_PAL       0
#define DISPHSTX_USE_FORMAT_8_PAL       1   // 8-bit paletted: 320x240x256 fullscreen mode
#define DISPHSTX_USE_FORMAT_COL         0
#define DISPHSTX_USE_FORMAT_MTEXT       0
#define DISPHSTX_USE_FORMAT_ATEXT       0
#define DISPHSTX_USE_FORMAT_TILE4_8     0
#define DISPHSTX_USE_FORMAT_TILE8_8     0
#define DISPHSTX_USE_FORMAT_TILE16_8    0
#define DISPHSTX_USE_FORMAT_TILE32_8    0
#define DISPHSTX_USE_FORMAT_TILE4_8_PAL 0
#define DISPHSTX_USE_FORMAT_TILE8_8_PAL 0
#define DISPHSTX_USE_FORMAT_TILE16_8_PAL 0
#define DISPHSTX_USE_FORMAT_TILE32_8_PAL 0
#define DISPHSTX_USE_FORMAT_HSTX_15    0
#define DISPHSTX_USE_FORMAT_HSTX_16    0
#define DISPHSTX_USE_FORMAT_PAT_8      0
#define DISPHSTX_USE_FORMAT_PAT_8_PAL  0
#define DISPHSTX_USE_FORMAT_RLE8       0
#define DISPHSTX_USE_FORMAT_RLE8_PAL   0
#define DISPHSTX_USE_FORMAT_ATTR1_PAL  0
#define DISPHSTX_USE_FORMAT_ATTR2_PAL  0
#define DISPHSTX_USE_FORMAT_ATTR3_PAL  0
#define DISPHSTX_USE_FORMAT_ATTR4_PAL  0
#define DISPHSTX_USE_FORMAT_ATTR5_PAL  0
#define DISPHSTX_USE_FORMAT_ATTR6_PAL  0
#define DISPHSTX_USE_FORMAT_ATTR7_PAL  0
#define DISPHSTX_USE_FORMAT_ATTR8_PAL  0

// Limit max width to save RAM on render line buffers
#define DISPHSTX_WIDTHMAX   640

// Use only 1 strip and 1 slot
#define DISPHSTX_STRIP_MAX  1
#define DISPHSTX_SLOT_MAX   1

#endif // DISPHSTX_CONFIG_H
