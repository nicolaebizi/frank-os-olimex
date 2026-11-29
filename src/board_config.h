/*
 * FRANK OS
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * https://rh1.tech
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#include "hardware/vreg.h"

/*
 * Board Configuration for FRANK OS
 *
 * M2 build (upstream) or Olimex RP2350PC port (-DBOARD_OLIMEX=1).
 *
 * M2 GPIO Layout:
 *   PS/2 Mouse:  CLK=0, DATA=1
 *   PS/2 Kbd:    CLK=2, DATA=3
 *   SD Card:     MISO=4, CSn=5, SCK=6, MOSI=7
 *   PSRAM:       CS=8
 *   I2S Audio:   DATA=9, BCLK=10, LRCLK=11
 *   HDMI (HSTX): CLK-=12, CLK+=13, D0-=14, D0+=15, D1-=16, D1+=17, D2-=18, D2+=19
 *
 * Olimex RP2350PC (Rev.A1) layout — proven recipe (pico-nes-olimex,
 * snes-olimex, c64-olimex):
 *   HDMI (HSTX): D0=12/13, CK=14/15 (middle), D2=16/17, D1=18/19
 *                (R/G swap applied upfront in src/config.h, pinout 0)
 *   PSRAM:       QMI CS1 = GPIO8  (NOT GPIO47 despite RP2350B silicon)
 *   SD Card:     SPI1 — CS=9, SCK=10, CMD=11, DAT0=24
 *   I2S Audio:   DATA=31, BCK=30, LRCK=29 (LRCK below BCK -> PIO variant)
 *   Codec:       ES8311 — LDO enable=GP22, I2C SDA=GP32/SCL=GP33 (addr 0x18)
 *   Netcard:     ESP12 WiFi on GPIO38/39 (user moves it there physically):
 *                GP38 = our TX -> ESP12 RX, GP39 = our RX <- ESP12 TX
 *                (PIO UART on PIO2, GPIO base=16)
 *   Console:     UART0 GP0/GP1 @ 115200 (RP2350B: GP0=UART0_TX,
 *                GP1=UART0_RX) — debug/user serial adapter
 *   Input:       USB HID only; NES pad off (GPIO9 = SD CS conflict);
 *                PS/2 off (input = USB HID only)
 */

//=============================================================================
// CPU Speed Defaults (both boards; 504/166 validated on Olimex RP2350PC)
//=============================================================================
#ifndef CPU_CLOCK_MHZ
#define CPU_CLOCK_MHZ 504
#endif

#ifndef CPU_VOLTAGE
#define CPU_VOLTAGE VREG_VOLTAGE_1_65
#endif

#ifdef BOARD_OLIMEX

//=============================================================================
// Olimex RP2350PC Layout
//=============================================================================
// PS/2 pins defined for reference only — PS/2 is NOT initialized on
// Olimex (GPIO0/1 are the ESP12 netcard UART). main.c skips ps2_init()
// and the ps2 driver is safe when uninitialized.
#define PS2_PIN_CLK  2
#define PS2_PIN_DATA 3

#define PS2_MOUSE_CLK  0
#define PS2_MOUSE_DATA 1

//=============================================================================
// SD Card (SPI1 — CS=9, SCK=10, CMD=11, DAT0=24)
// GPIO22 = codec LDO enable on this board — never used for SD.
//=============================================================================
#define SDCARD_SPI_BUS  spi1

#define SDCARD_PIN_CLK  10  /* SPI1 SCK */
#define SDCARD_PIN_CMD  11  /* SPI1 TX / MOSI */
#define SDCARD_PIN_D0   24  /* SPI1 RX / MISO */
#define SDCARD_PIN_D3   9   /* SPI1 CSn (also plain GPIO CS) */

//=============================================================================
// PSRAM — QMI CS1 = GPIO8, FIXED (proven on 5 Olimex ports). The silicon is
// RP2350B (QFN-80), but the PSRAM is NOT on GP47; the package auto-detect
// below would pick the wrong pin on this board.
//=============================================================================
#define PSRAM_PIN_RP2350A 8
#define PSRAM_PIN_RP2350B 47
#define PSRAM_PIN_FIX     8

#if PICO_RP2350
#include "hardware/structs/sysinfo.h"
static inline uint get_psram_pin(void) {
    return PSRAM_PIN_FIX;
}
#endif

//=============================================================================
// Audio — I2S via PIO1 on the Olimex audio header (proven snes-olimex):
// DATA=31, LRCK=29, BCK=30. LRCK sits BELOW BCK, so the PIO sideset pair
// is swapped via the audio_i2s_lrck_low program variant (I2S_LRCK_BELOW_BCK).
//=============================================================================
#define I2S_DATA_PIN       31   /* I2S serial data */
#define I2S_CLOCK_PIN_BASE 29   /* sideset base: bit0->GP29 (LRCK), bit1->GP30 (BCK) */
#define I2S_LRCK_BELOW_BCK 1

//=============================================================================
// ES8311 audio codec — control side (the I2S side is the block above).
//   GP22 = codec LDO enable (high = powered); never used by the SD driver.
//   GP32/GP33 = I2C for the codec (RP2350B: these pins are I2C0-capable).
//=============================================================================
#define ES8311_LDO_PIN       22
#define ES8311_I2C_SDA_PIN   32
#define ES8311_I2C_SCL_PIN   33

#else /* BOARD_OLIMEX */

#define BOARD_M2

//=============================================================================
// M2 Layout Configuration
//=============================================================================
#define PS2_PIN_CLK  2
#define PS2_PIN_DATA 3

#define PS2_MOUSE_CLK  0
#define PS2_MOUSE_DATA 1

//=============================================================================
// SD Card (SPI0, GPIO 4-7)
//=============================================================================
#define SDCARD_PIN_CLK  6   /* SPI0 SCK */
#define SDCARD_PIN_CMD  7   /* SPI0 TX / MOSI */
#define SDCARD_PIN_D0   4   /* SPI0 RX / MISO */
#define SDCARD_PIN_D3   5   /* SPI0 CSn */

//=============================================================================
// PSRAM (QSPI CS1 — pin depends on RP2350 package variant)
//   RP2350A (QFN-60, 30 GPIO): GPIO 8  (M2 board layout)
//   RP2350B (QFN-80, 48 GPIO): GPIO 47
//=============================================================================
#define PSRAM_PIN_RP2350A 8
#define PSRAM_PIN_RP2350B 47

#if PICO_RP2350
#include "hardware/structs/sysinfo.h"
static inline uint get_psram_pin(void) {
    uint32_t package_sel = *((io_ro_32 *)(SYSINFO_BASE + SYSINFO_PACKAGE_SEL_OFFSET));
    if (package_sel & 1) {
        return PSRAM_PIN_RP2350A;
    } else {
        return PSRAM_PIN_RP2350B;
    }
}
#endif

//=============================================================================
// Audio — I2S via PIO1 (GPIO 9/10/11, matching M2 board layout)
//=============================================================================
#define I2S_DATA_PIN       9    /* I2S serial data */
#define I2S_CLOCK_PIN_BASE 10   /* BCLK=10, LRCLK=11 */

#endif /* BOARD_OLIMEX */

#ifdef BOARD_OLIMEX
//=============================================================================
// ESP-12 Netcard — PIO UART on GPIO 38/39 (user moved ESP12 there physically).
//   Board wiring (ESP12 logic): our TX -> ESP12 RX, our RX <- ESP12 TX
//     GP38 = our TX, drives the ESP12's RX input
//     GP39 = our RX, samples the ESP12's TX output
//=============================================================================
#define NETCARD_PIN_TX  38
#define NETCARD_PIN_RX  39
#else /* BOARD_OLIMEX */
//=============================================================================
// ESP-01 Netcard — PIO UART on GPIO 38/39 (M2 board wiring)
//   Board wiring: GP38 → ESP's RX pin (we transmit here)
//                 GP39 ← ESP's TX pin (we receive here)
//=============================================================================
#define NETCARD_PIN_TX  38
#define NETCARD_PIN_RX  39
#endif /* BOARD_OLIMEX */
#define NETCARD_BAUD    115200

//=============================================================================
// DS3231MZ Real-Time Clock — bit-banged I2C
//   M2 wiring:   SCL=GP29, SDA=GP28
//   Olimex:      SCL=GP37, SDA=GP36 (user-wired DS3231; GP36/37 are the
//                I2C0-capable pair on RP2350B and are unused by HDMI/SD/
//                audio/netcard). Driver is bit-banged GPIO, so no hardware
//                I2C block is claimed. Still user-configurable via settings
//                and the Clock app.
//=============================================================================
#ifdef BOARD_OLIMEX
#define RTC_PIN_SCL     37
#define RTC_PIN_SDA     36
#else
#define RTC_PIN_SCL     29
#define RTC_PIN_SDA     28
#endif
#define RTC_I2C_ADDR    0x68   /* DS3231 7-bit address */

#endif // BOARD_CONFIG_H
