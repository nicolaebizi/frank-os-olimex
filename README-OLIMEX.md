# FRANK OS pentru Olimex RP2350PC (Rev.A1) / FRANK OS for Olimex RP2350PC (Rev.A1)

Port al **FRANK OS v1.04** (sistem de operare cu desktop pentru RP2350, bazat pe
FreeRTOS + DispHSTX) pe placa **Olimex RP2350PC** — rețetă HW-validată
(`-DBOARD_OLIMEX=1`): HDMI funcțional pe HSTX (pinout re-derivat + swap R/G),
PSRAM 8 MB pe QMI CS1 = GPIO8, card SD pe spi1, **WiFi ESP12 legat fizic pe
UART0 GP0/1**, consolă serială utilizator pe **PIO UART GP38/39** (adaptor
USB), input **USB HID**. Starea actuală: **desktop funcțional + Minesweeper
funcțional**.

A port of **FRANK OS v1.04** (desktop operating system for the RP2350, built on
FreeRTOS + DispHSTX) to the **Olimex RP2350PC** board — HW-validated recipe
(`-DBOARD_OLIMEX=1`): working HDMI over HSTX (re-derived pinout + R/G swap),
8 MB PSRAM on QMI CS1 = GPIO8, SD card on spi1, **ESP12 WiFi physically wired
on UART0 GP0/1**, user serial console on **PIO UART GP38/39** (USB adapter),
**USB HID** input. Current status: **working desktop + working Minesweeper**.

Upstream: [github.com/rh1tech/frank-os](https://github.com/rh1tech/frank-os) ·
Official: **[frank.rh1.tech](https://frank.rh1.tech/)**

---

## Configurare hardware / Hardware configuration

| Subsistem | Detalii |
|---|---|
| MCU | **RP2350B (QFN-80)**, flash 16 MB, **CPU 504 MHz / PSRAM 166 MHz** (validate pe placă) |
| HDMI | HSTX DispHSTX: **D0=12/13, CK=14/15 (embedded), D2=16/17, D1=18/19** (`DISPHSTX_DVI_PINOUT 0` + **swap R/G upfront** în `src/config.h`; upstream M2 folosea pinout 2, care inversează R/G pe acest board), `invert_diffpairs=0` |
| PSRAM | 8 MB **APS6404L pe QMI CS1 = GPIO8** — fix pe placă; NOTĂ: siliciul e RP2350B, dar PSRAM-ul NU e pe GP47 (auto-detect package greșit aici, fix înainte de detectare) |
| SD | **spi1**: CS=9, SCK=10, CMD=11 (MOSI), DAT0=24 (MISO) — netlist Rev.A1; **GPIO22 = LDO codec, nu se atinge niciodată** |
| Audio | **I2S PIO1**: DATA=31, BCK=30, **LRCK=29 (sub BCK)** → variantă PIO `audio_i2s_lrck_low` (side-set swapat, timing identic; provenit din frank-snes-olimex), 44100 Hz |
| Input | **USB HID** — TinyUSB host pe USB-ul nativ al plăcii; PS/2 off (GPIO0/1 = ESP12 WiFi); NES pad off (GPIO9 = CS-ul SD) |
| Consolă | **PIO UART GP38/39 @ 115200** — consolă serială utilizator (adaptor USB); UART0 pe GP0/1 = debugging temporar când ESP12 nu e conectat |
| WiFi | **ESP-01/ESP12 netcard legat fizic pe UART0 GP0/GP1** @ 115200 (UEXT1); consola pe 0/1 e disponibilă doar când ESP12 e deconectat |
| RTC | **DS3231 dezactivat** pe Olimex (fără DS3231; GP28/29 = header audio — ceasul cade pe timpul intern) |

## FIX-URILE portării / Port fixes

**Română:**
1. **UART no-op fix** — `boards/frank_m2.h`: `PICO_DEFAULT_UART 0` + TX/RX GP0/GP1; fără acestea, `stdio_uart_init` se compila la no-op (upstream folosește USB CDC) și consola de debug nu apărea niciodată. Pe acest board GPIO0/1 are legat fizic ESP12, deci UART0 pe 0/1 e **debugging temporar** — folosit doar când ESP12 nu e conectat; consola de zi cu zi e PIO UART GP38/39.
2. **Flash XIP 63 MHz** — `SetFlashTimings()` în `lib/DispHSTX` (replică a `set_flash_timings()` din main.c): W25Q128JVSIQ în QUAD suportă max 80 MHz; divider-ul upstream dădea **84 MHz** (252/3 și 504/6) → corupție XIP → HardFault/lockup pe core0. Validat: **63 MHz** (252/4 și 504/8).
3. **vreg skip** — `VregSetVoltage(GetVoltageBySysClock(freq))` neutralizat la schimbările de ceas din `ClockPllSysFreqVolt()`: la 252 MHz ar fi coborât tensiunea la 1.20 V; se păstrează tensiunea de boot setată de main.c (1.65 V pentru 504 MHz).
4. **clk_peri = 48 MHz fix** — `clk_peri` re-configurat pe **PLL_USB @ 48 MHz** la fiecare rearanjare a `clk_sys` (branch-ul upstream de re-aliniere peri comentat — împărțea peri-ul greșit).
5. **CS_LOW SD** — CS LOW **înainte** de cele 80 de ceasuri de power-up (rețetă c64-olimex), în loc de CS HIGH + `FCLK_SLOW()` redundant; CMD0/CMD8 pornesc cu cardul selectat corect.
6. **sleep_ms eliminat** — `sleep_ms(10)` scos din `disk_initialize()` (hang suspectat; timer-ul nu e încă pornit în boot); instalarea SD merge fără delay.
7. Bonus: **POWMAN password fix** în `VregSetVoltage()` (scrierea fără parola `0x5AFE...` e ignorată silențios de RP2350), **handshake DVI cu timeout** + marker de progres core1 (`DispHstxDviProgress`) în loc de poll infinit, driver **PS/2 safe** când e neinițializat.

**English:**
1. **UART no-op fix** — `boards/frank_m2.h`: `PICO_DEFAULT_UART 0` + TX/RX GP0/GP1; without these, `stdio_uart_init` compiled to a no-op (upstream uses USB CDC) and the debug console never appeared. On this board GPIO0/1 is physically wired to the ESP12, so UART0 on 0/1 is **temporary debugging** — used only when the ESP12 is not connected; the day-to-day console is PIO UART GP38/39.
2. **Flash XIP 63 MHz** — `SetFlashTimings()` in `lib/DispHSTX` (replica of `set_flash_timings()` from main.c): W25Q128JVSIQ in QUAD mode is rated max 80 MHz; the upstream divider selected **84 MHz** (252/3 and 504/6) → XIP corruption → core0 HardFault/lockup. Validated: **63 MHz** (252/4 and 504/8).
3. **vreg skip** — `VregSetVoltage(GetVoltageBySysClock(freq))` neutralized on clock changes in `ClockPllSysFreqVolt()`: at 252 MHz it would drop the voltage to 1.20 V; the boot voltage set by main.c is kept (1.65 V for 504 MHz).
4. **clk_peri = 48 MHz fix** — `clk_peri` re-configured to **PLL_USB @ 48 MHz** on every `clk_sys` re-arrangement (the upstream peri re-alignment branch commented out — it divided peri incorrectly).
5. **CS_LOW SD** — CS LOW **before** the 80 power-up clocks (c64-olimex proven recipe) instead of CS HIGH + redundant `FCLK_SLOW()`; CMD0/CMD8 run with the card correctly selected.
6. **sleep_ms eliminated** — `sleep_ms(10)` removed from `disk_initialize()` (suspected hang; the timer is not yet running at boot); SD mount works without the delay.
7. Bonus: **POWMAN password fix** in `VregSetVoltage()` (a write without the `0x5AFE...` password is silently ignored by the RP2350), **DVI handshake with timeout** + core1 progress marker (`DispHstxDviProgress`) instead of an infinite poll, **PS/2 driver safe** when uninitialized.

## Build

```bash
cmake -DPICO_SDK_PATH=/path/to/pico-sdk \
      -DBOARD_OLIMEX=1 \
      -DCPU_SPEED=504 \
      -DPSRAM_SPEED=166 \
      -DFLASH_SPEED=66 \
      -DFRANK_DISPLAY=DVI \
      -DCMAKE_BUILD_TYPE=Release \
      -G Ninja -B build-os-4 -S .
cmake --build build-os-4 --parallel
```

Rezultat / Result: `build-os-4/frankos.uf2`.

`BOARD_OLIMEX=1` selectează automat: pinout-ul HDMI Olimex + swap R/G (în
`src/config.h`), PSRAM fix pe GPIO8, SD pe spi1, ESP12 pe UART0 GP0/GP1
(debugging temporar când ESP12 nu e conectat), consola utilizator pe PIO UART
GP38/39, PS/2 și NES pad dezactivate, RTC dezactivat, varianta PIO
`audio_i2s_lrck_low` pentru I2S. Fără flag (default) se obține build-ul
upstream pentru placa M2.

Notă / Note: portarea patch-uiește și submodule-ul `lib/DispHSTX`
(POWMAN password, flash timings 63 MHz, clk_peri 48 MHz, handshake timeout —
vezi FIX-URILE 2–4); submodule-ul `lib/FreeRTOS-Kernel` e neatinș.

## Instalare / Install (BOOTSEL + UF2)

1. Ține apăsat **BOOT1** + apasă **RESET** → apare unitatea **RPI-RP2**.
2. Copiază `frankos.uf2` (din `build-os-4/`, sau din Release).
3. Placa repornește: HDMI → desktop-ul FRANK OS.

## Card SD / SD card

- FAT32; aplicațiile desktop se pun în **`/fos/`** (incluse în repo:
  `sdcard/fos/` — Minesweeper, BASIC, Calculator, Digger, FrankAmp, Manul,
  Notepad, Paintbrush, PShell, Solitaire, Nettools, Kickstart etc.).
- Utilitare shell în **`/mos2/`** (incluse în repo: `sdcard/mos2/`).
- **ROM-urile pentru emulatori (Dendy/NES, ZX Spectrum) NU sunt incluse și NU
  se publică** — drepturile aparțin deținătorilor; descarcă legal imaginile
  tale / **ROM images for the emulators (Dendy/NES, ZX Spectrum) are NOT
  included and NOT published** — download legally usable images yourself.

## Starea portării / Port status

- **Funcțional / Working:** desktop (window manager, taskbar, Start menu),
  **Minesweeper**, consolă UART de debug, mount SD.
- Restul aplicațiilor builtin / din `/fos/` nu au fost re-testate pe acest
  build / The remaining built-in and `/fos/` apps have not been re-tested on
  this build yet.

## Credits

- **FRANK OS** — Mikhail Matveev (rh1tech); driver video DispHSTX —
  Panda381 (rh1tech/frank-os, lib/DispHSTX)
- Suport **Olimex RP2350PC**: re-derivarea pinout-ului HSTX + swap R/G, PSRAM
  GPIO8, SD spi1, fix-uri flash/vreg/clk_peri/SD — portarea noastră,
  HW-validată — **N. Muntean, 2026**

## License

GNU General Public License v3 or later. Vezi / See [LICENSE](LICENSE).
