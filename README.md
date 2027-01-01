<p align="center">
  <img src="docs/assets/lumen/lumen-banner.png" alt="Lumen OS" width="640">
</p>

# Lumen OS

Lumen OS is a fork of [EdgeTX](https://github.com/EdgeTX/edgetx) for RC radios. It keeps the full EdgeTX feature set and adds a new look: dark charcoal panels, lime accents, and a clean home screen. It is built for the **HelloRadio V12 Max** (320×240 color LCD, keys and roller).

## What is in this branch

- **Lumen theme** — new default colors: charcoal background, dark panels, lime accent, light text. The built-in theme is named "Lumen Default" by "Lumen OS".
- **Lumen home screen** — a new dashboard shown as view 0:
  - top bar: model name, TX battery voltage, clock with lime accent
  - flight timer card: Timer 1 with its start limit and progress bar, plus Timer 2
  - four telemetry cards: Link quality, RSSI, Battery, Used (found by sensor label; each card shows `--` when it has no data)
  - footer: flight mode chip and the Lumen OS logo
- **Lumen OS logo** — shown on the boot splash, main menu button, quick menu and home screen. Source files are in `docs/assets/lumen/`.
- **Stock widget screens** — still available as views 1..n (use PGUP/PGDN or swipe)
- **Stock menus** — model and radio settings work as in EdgeTX.

## Branch

`main` is the only branch. It holds the Lumen theme and the Lumen home screen. The older `lumen` and `lumen-os` branches were merged into it and removed.

## Build

Build with the standard EdgeTX toolchain (ARM GCC 14.2.1, CMake and Ninja). For the HelloRadio V12 Max:

```sh
cmake -DCMAKE_BUILD_TYPE=Release -DPCB=V12 ..
cmake --build . --target arm-none-eabi-configure
cd arm-none-eabi && cmake . && cmake --build . --target firmware-size
```

The firmware file is `firmware.uf2`.

## Status

- The V12 firmware builds with these changes.
- The home screen has not been tested on a real radio yet. Check the layout and behavior on your radio before you rely on it. Back up your models and SD card first.

## License and credits

Lumen OS is based on EdgeTX and OpenTX. It uses the same license: GNU General Public License v2. See `LICENSE`. All credit for the core firmware goes to the EdgeTX and OpenTX teams. Upstream: [edgetx.org](https://edgetx.org).
