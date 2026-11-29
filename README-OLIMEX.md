# FRANK OS pentru Olimex RP2350PC (Rev.A1) / FRANK OS for Olimex RP2350PC (Rev.A1)

Port al **FRANK OS v1.04** (sistem de operare cu desktop pentru RP2350, bazat pe
FreeRTOS + DispHSTX) pe placa **Olimex RP2350PC** — rețetă HW-validată
(`-DBOARD_OLIMEX=1`): HDMI funcțional pe HSTX (pinout re-derivat + swap R/G),
PSRAM 8 MB pe QMI CS1 = GPIO8, card SD pe spi1, consolă serială de debug pe
**UART0 GP0/1** (adaptor USB), **WiFi ESP12 mutat fizic pe GP38/39** (netcard
pe PIO UART), audio **ES8311 init pe I2C**, input **USB HID**.
Starea actuală: **desktop funcțional + Minesweeper funcțional**.

A port of **FRANK OS v1.04** (desktop operating system for the RP2350, built on
FreeRTOS + DispHSTX) to the **Olimex RP2350PC** board — HW-validated recipe
(`-DBOARD_OLIMEX=1`): working HDMI over HSTX (re-derived pinout + R/G swap),
8 MB PSRAM on QMI CS1 = GPIO8, SD card on spi1, debug serial console on
**UART0 GP0/1** (USB adapter), **ESP12 WiFi physically moved to GP38/39**
(netcard on PIO UART), **ES8311 audio init over I2C**, **USB HID** input.
Current status: **working desktop + working Minesweeper**.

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
| Audio | **I2S PIO1**: DATA=31, BCK=30, **LRCK=29 (sub BCK)** → variantă PIO `audio_i2s_lrck_low` (side-set swapat, timing identic; provenit din frank-snes-olimex), 44100 Hz; codec **ES8311 inițializat pe I2C** (vezi rândul „Audio codec”) |
| Audio codec | **ES8311** — LDO codec pe **GP22 ON** (ponește codec-ul), I2C **SDA=GP32 / SCL=GP33 @ 400 kHz** (RP2350B: perechea 32/33 e I2C0), adresă **0x18**, ceasuri din BCLK (REG02=0x18, BCLK=32×fs), I2S Philips 16-bit slave, DAC demutat, volum HP inițial **−32 dB** (`drivers/audio/es8311_init.c`) |
| Input | **USB HID** — TinyUSB host pe USB-ul nativ al plăcii; PS/2 off; NES pad off (GPIO9 = CS-ul SD) |
| Consolă | **UART0 GP0/1 @ 115200** — consolă serială de debug/utilizator (adaptor USB, pinii nativi UART0 ai RP2350) |
| WiFi | **ESP-01/ESP12 netcard pe PIO UART GP38/GP39** @ 115200 (**utilizatorul mută fizic ESP12 pe 38/39!**; TX placă = GP38 → RX ESP12, RX placă = GP39 ← TX ESP12) |
| RTC | **DS3231 funcțional** (user-wired): I2C bit-bang **SCL=GP37 / SDA=GP36**, adresă **0x68**, task 1 Hz → ceasul din taskbar arată ora reală; settings.dat vechi cu pini 28/29 este override-uit (GP29–31 = header I2S audio) — **confirmat pe hardware** |

## FIX-URILE portării / Port fixes

**Română:**
1. **UART no-op fix + mutare netcard** — `boards/frank_m2.h`: `PICO_DEFAULT_UART 0` + TX/RX GP0/GP1; fără acestea, `stdio_uart_init` se compila la no-op (upstream folosește USB CDC) și consola de debug nu apărea niciodată. Consola serială de debug/utilizator (adaptor USB) stă pe **GP0/1 = UART0** (pinii nativi UART0 ai RP2350), iar **ESP12 netcard-ul a fost mutat fizic de utilizator pe GP38/39** — netcard-ul (PIO UART) folosește TX=GP38 → RX ESP12, RX=GP39 ← TX ESP12. Vechiul aranjament (consolă pe 38/39, netcard pe 0/1) a fost inversat înapoi.
2. **ES8311 codec init** — `drivers/audio/es8311_init.c/.h` (portat din pico-speccy-olimex-rp2350pc, secvență din esp-bsp Apache-2.0): LDO codec **GP22 ON** → I2C **GP32/GP33 @ 400 kHz** → sondă (2×ACK, adresă 0x18) → soft reset, ceasuri din BCLK (REG02=0x18, BCLK=32×fs), I2S Philips 16-bit slave, DAC demutat, volum HP **−32 dB**, cu readback de verificare. Apelat din `i2s_init()` (`src/audio.c`) înainte de pornirea I2S.
3. **Flash XIP 63 MHz** — `SetFlashTimings()` în `lib/DispHSTX` (replică a `set_flash_timings()` din main.c): W25Q128JVSIQ în QUAD suportă max 80 MHz; divider-ul upstream dădea **84 MHz** (252/3 și 504/6) → corupție XIP → HardFault/lockup pe core0. Validat: **63 MHz** (252/4 și 504/8).
4. **vreg skip** — `VregSetVoltage(GetVoltageBySysClock(freq))` neutralizat la schimbările de ceas din `ClockPllSysFreqVolt()`: la 252 MHz ar fi coborât tensiunea la 1.20 V; se păstrează tensiunea de boot setată de main.c (1.65 V pentru 504 MHz).
5. **clk_peri = 48 MHz fix** — `clk_peri` re-configurat pe **PLL_USB @ 48 MHz** la fiecare rearanjare a `clk_sys` (branch-ul upstream de re-aliniere peri comentat — împărțea peri-ul greșit).
6. **CS_LOW SD** — CS LOW **înainte** de cele 80 de ceasuri de power-up (rețetă c64-olimex), în loc de CS HIGH + `FCLK_SLOW()` redundant; CMD0/CMD8 pornesc cu cardul selectat corect.
7. **sleep_ms eliminat** — `sleep_ms(10)` scos din `disk_initialize()` (hang suspectat; timer-ul nu e încă pornit în boot); instalarea SD merge fără delay.
8. Bonus: **POWMAN password fix** în `VregSetVoltage()` (scrierea fără parola `0x5AFE...` e ignorată silențios de RP2350), **handshake DVI cu timeout** + marker de progres core1 (`DispHstxDviProgress`) în loc de poll infinit, driver **PS/2 safe** când e neinițializat.

**English:**
1. **UART no-op fix + netcard move** — `boards/frank_m2.h`: `PICO_DEFAULT_UART 0` + TX/RX GP0/GP1; without these, `stdio_uart_init` compiled to a no-op (upstream uses USB CDC) and the debug console never appeared. The debug/user serial console (USB adapter) lives on **GP0/1 = UART0** (the RP2350's native UART0 pins), while the **ESP12 netcard was physically moved to GP38/39 by the user** — the netcard (PIO UART) uses TX=GP38 → ESP12 RX, RX=GP39 ← ESP12 TX. The previous arrangement (console on 38/39, netcard on 0/1) was swapped back.
2. **ES8311 codec init** — `drivers/audio/es8311_init.c/.h` (ported from pico-speccy-olimex-rp2350pc, sequence from esp-bsp Apache-2.0): codec LDO **GP22 ON** → I2C **GP32/GP33 @ 400 kHz** → probe (2×ACK, addr 0x18) → soft reset, clocks from BCLK (REG02=0x18, BCLK=32×fs), 16-bit I2S Philips slave, DAC un-muted, HP volume **−32 dB**, with verification readback. Called from `i2s_init()` (`src/audio.c`) before the I2S starts.
3. **Flash XIP 63 MHz** — `SetFlashTimings()` in `lib/DispHSTX` (replica of `set_flash_timings()` from main.c): W25Q128JVSIQ in QUAD mode is rated max 80 MHz; the upstream divider selected **84 MHz** (252/3 and 504/6) → XIP corruption → core0 HardFault/lockup. Validated: **63 MHz** (252/4 and 504/8).
4. **vreg skip** — `VregSetVoltage(GetVoltageBySysClock(freq))` neutralized on clock changes in `ClockPllSysFreqVolt()`: at 252 MHz it would drop the voltage to 1.20 V; the boot voltage set by main.c is kept (1.65 V for 504 MHz).
5. **clk_peri = 48 MHz fix** — `clk_peri` re-configured to **PLL_USB @ 48 MHz** on every `clk_sys` re-arrangement (the upstream peri re-alignment branch commented out — it divided peri incorrectly).
6. **CS_LOW SD** — CS LOW **before** the 80 power-up clocks (c64-olimex proven recipe) instead of CS HIGH + redundant `FCLK_SLOW()`; CMD0/CMD8 run with the card correctly selected.
7. **sleep_ms eliminated** — `sleep_ms(10)` removed from `disk_initialize()` (suspected hang; the timer is not yet running at boot); SD mount works without the delay.
8. Bonus: **POWMAN password fix** in `VregSetVoltage()` (a write without the `0x5AFE...` password is silently ignored by the RP2350), **DVI handshake with timeout** + core1 progress marker (`DispHstxDviProgress`) instead of an infinite poll, **PS/2 driver safe** when uninitialized.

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
`src/config.h`), PSRAM fix pe GPIO8, SD pe spi1, netcard-ul ESP12 pe PIO UART
GP38/GP39 (mutat fizic de utilizator), consola de debug pe UART0 GP0/1,
inițializarea
codec-ului ES8311 (LDO GP22 + I2C GP32/33), PS/2 și NES pad dezactivate, RTC
DS3231 pe GP36/37, varianta PIO `audio_i2s_lrck_low` pentru I2S. Fără flag (default)
se obține build-ul upstream pentru placa M2 (netcard pe 38/39, fără ES8311).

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

## WIFI / Netcard setup

**Română:**

Netcard-ul = **ESP8266** (testat: **LOLIN D1 mini**) pe **PIO UART GP38/39**:
**TX placă = GP39 → RX netcard, RX placă = GP38 ← TX netcard**, **GND comun**.

NECESITĂ firmware-ul custom **frank-netcard** pe modul:
<https://github.com/rh1tech/frank-netcard>

```bash
git clone https://github.com/rh1tech/frank-netcard
cd frank-netcard/esp01-firmware && pio run
python3 ~/.platformio/packages/tool-esptoolpy/esptool.py --port <PORT> --baud 115200 write_flash 0x0 esp01-firmware/.pio/build/esp01/firmware.bin
```

Pe modul gol: **GPIO0 = GND la alimentare** (intră în bootloader-ul de flash);
pe plăci cu USB (ex. LOLIN D1 mini): flash-ul pornește automat.

Flow confirmat: boot → mesajul **„[NC] Modem ready"** → **Settings → Network →
WI-FI → Scan/Join** → IP (confirmat real: rețeaua **DIGI-54fH**, IP
**192.168.100.31**, **HTTPS google.com în Manul!**).

Notă: firmware-ul AT generic (fără frank-netcard) dă un fals pozitiv
„Modem ready", dar scan/join **NU funcționează**.

**English:**

The netcard is an **ESP8266** (tested: **LOLIN D1 mini**) on the **PIO UART
GP38/39**: **board TX = GP39 → netcard RX, board RX = GP38 ← netcard TX**,
**common GND**.

It **REQUIRES** the custom **frank-netcard** firmware on the module:
<https://github.com/rh1tech/frank-netcard>

```bash
git clone https://github.com/rh1tech/frank-netcard
cd frank-netcard/esp01-firmware && pio run
python3 ~/.platformio/packages/tool-esptoolpy/esptool.py --port <PORT> --baud 115200 write_flash 0x0 esp01-firmware/.pio/build/esp01/firmware.bin
```

On a blank module: hold **GPIO0 = GND while powering up** (enters the flash
bootloader); on USB-equipped boards (e.g. LOLIN D1 mini) flashing starts
automatically.

Confirmed flow: boot → the **„[NC] Modem ready"** message → **Settings →
Network → WI-FI → Scan/Join** → IP (really confirmed: **DIGI-54fH** network,
IP **192.168.100.31**, **HTTPS google.com in Manul!**).

Note: generic AT firmware (without frank-netcard) gives a false-positive
„Modem ready", but scan/join does **NOT** work.

## Starea portării / Port status

- **Funcțional / Working:** desktop (window manager, taskbar, Start menu),
  **Minesweeper**, consolă UART de debug, mount SD, **RTC DS3231 (SCL=GP37 /
  SDA=GP36)** — ceas real pe taskbar, **confirmat pe hardware** (I2C 1 Hz pe
  osciloscop + ceas funcțional, 2026-11-29; release `v1.04-olimex-3`).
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
