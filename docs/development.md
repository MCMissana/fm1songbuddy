# Development

With [PlatformIO](https://platformio.org), the board on the computer (it's a USB serial port there; on a hub, the USB
host):

```sh
pio run -e cyd-s3 -t upload     # the 2.8" (ILI9341)
pio run -e cyd-s3-35 -t upload  # the 3.5" (ST77922 on QSPI, and its own pins)
pio run -e cyd-s3-4 -t upload   # the 4" (ST7796)
```

The app also runs on the desktop (SDL2: `brew install sdl2`), with pretend Wi-Fi, an FM-1 and a keyboard. It runs
headless from a script too, for screenshots:

```sh
pio run -e sim && .pio/build/sim/program --fm1 --keys
pio run -e sim-4 && .pio/build/sim-4/program --fm1 --keys  # at the 4"'s (and the 3.5"'s) screen size
.pio/build/sim/program --headless --script "tap 280 25; wait 300; shot more.bmp; quit"
```

On Windows it needs no SDL2, only Python: its own stand-ins (`src/sim/win`), compiled by zig, which pip installs:

```sh
pip install platformio ziglang
pio run -e sim-win
.pio/build/sim-win/program.exe --fm1
```

`tools/unit-test.sh` runs the tests of the MIDI mapping's rules and SLOOP's, SHRUB's and InfeKt's formats (`test/`: a sample slot made from
.wav files must be the bytes SLOOP's own `tools/sampleio.py` makes). `--sloop` makes the simulator's FM-1 one running
SLOOP 2.8, `--felucca` one running Felucca 1.6.1 (its 3 sample slots), `--shrub` one running SHRUB (presets, banks, sounds), `--infekt` one running InfeKt (banks, backups, patches; with `--smk` the SMK-37 Elite's port), `--smk` an SMK-37 Elite on its stock firmware, `--bigscreen` one whose firmware sends its screen (the Big Screen page, not in the menus here). `--theme NAME` shows it in one of the themes (WHITE, NEON, ...), to check a page in all of them. `--clock` gives the simulator's keyboard
MIDI clock to follow; `press X Y`, `release`, `finger2 X Y` and `lift2` in a script hold fingers down, for the touch
controller.

`tools/install-test.sh` installs a package on the pretend FM-1, cleanly and with faults (lost and repeated requests,
garbled answers, unplugged while writing), and checks it ends up exactly as the package. Each runs again with
`--lowmem`, as on a board with no PSRAM (cardbuddy's Cardputer): the package is read from the SD card as it goes.
`tools/recover-test.sh` backs up and recovers the pretend FM-1 (from a package, an FM-1's backup and an SMK-37's), with
and without `--lowmem` (the flash kept on the SD card: `FlashBuf`), and checks both leave the same flash and backup.
`tools/songs-test.sh` saves and loads songs on the pretend FM-1: between two firmwares, with its chip restarting by
itself, power lost while it's written, a damaged song and another FM-1's (`SIM=.pio/build/sim-win/program.exe` before it
on Windows, in Git Bash).

Each install on the board writes what went between it and the FM-1 to `fm1buddy/installs/N.txt` on the SD card (the
last 10 are kept): send one along with a report of an install gone wrong.

`tools/s3.py` (with `~/.platformio/penv/bin/python`) does the same on the board: `shot FILE`, `tap X Y`, `drag X1 Y1 X2 Y2`, `log` (what it
logged on the hub, also in `fm1buddy/log.txt` on its SD card), `host` (the USB host for 40 s, running an optional script of `tap X Y` and `wait MS` steps), and `usbmidi` / `serial`
(it restarts as a USB MIDI device for the computer, and back: `serial` sends it a SysEx of its own,
`F0 7D 66 6D 31 62 01 F7`, and needs `pip install python-rtmidi`), to test USB MIDI from a script. `disk` restarts it as a USB disk and prints
where its SD card is mounted; `eject` ejects it, and it comes back as the serial port by itself, so a script can copy
packages to it.

```
lib/fm1core/  the core, with no screen: the Hub's list, MIDI between devices, the FM-1's update protocol, sounds
              (SysEx), setups and fomajam's kits and MIDI files (sounds, kits, songmidi), backups (uboot); hal.h is
              what it needs from the board. A PlatformIO library, so other boards' apps (cardbuddy) can use it
src/app/   the app (LVGL 9): its pages
lib/fm1s3/    the ESP32-S3 side of hal.h: USB host (TinyUSB), the recovery key, Bluetooth MIDI (NimBLE), Wi-Fi, the
              log; port.h is what it needs from the board. Shared with cardbuddy, like fm1core
src/s3/    the CYD-S3 boards: screen, touch, and port.h (SD card, light, battery, LED)
src/sim/   the simulator
site/      the installer page (GitHub Pages, with the latest release)
case/      the 3D-printed case (songbuddy-case), and fm1buddy's own (OpenSCAD; tools/cases.sh makes its STLs)
loader/    the flash loader that runs in the FM-1's RAM for backups and recovery, and draws on its screen
           (m-bootloader's, MIT): loader/build.sh builds it into lib/fm1core/src/mflr_loader.h, loader/test.sh tests it
```
