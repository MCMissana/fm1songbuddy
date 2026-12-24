# fm1songbuddy

**Save your songs, switch firmware, and pick up where you left off. No computer needed.**

<img src="docs/box-with-fm1.jpg" width="800" alt="The fm1songbuddy box in a red 3D-printed case, plugged into an M-VAVE FM-1, with its home screen on" />

The M-VAVE FM-1 is small enough to take anywhere, and there are lots of interesting firmwares for it. But there was no easy way to save your songs on the go, so trying another firmware could mean leaving a song behind until you were back at a computer.

fm1songbuddy is a small touchscreen box that fixes that. Plug in your FM-1, give what's on it a name, and save it. Load it later and everything comes back: the song, its sounds and settings, and the firmware you made it on. You never have to remember which song goes with which firmware.

It's a fork of [fm1buddy](https://github.com/konsumer/fm1buddy), which already installs firmware, makes backups and rescues an FM-1 that won't start. This version adds named songs, with simpler screens built around them.

## What it looks like

1. **Home** shows your last song, with saving and firmware one tap away.
2. **Songs** lists everything you've saved.
3. **Load** tells you what will be replaced before anything changes.
4. **More** has backups, recovery, audio recording and settings.

<img src="docs/screens/song-screens.png" width="652" alt="Four screens: Home, Songs, Load and More" />

## Before you load a song

- **Loading replaces everything on the FM-1**, including its firmware and any other songs.
- **What was on it is backed up first**, to the box's SD card.
- **Save on the FM-1 before you save to the box.** Unsaved work isn't included.
- **The FM-1's boot area is never written**, so an interrupted load can be tried again.

## What you'll need

| Part                                | Notes                                                 |
| ----------------------------------- | ----------------------------------------------------- |
| Freenove ESP32-S3 2.8" touch board  | Model FNK0104B. The FNK0104A has no touch.            |
| microSD card, 32 GB                 | Formatted as FAT32. Songs and firmware are kept here. |
| USB-C splitter (USB-C and USB-A)    | It must pass data and power at the same time.         |
| Charger or power bank               | The board can't power its own USB port.               |
| USB-A to USB-C data cable           | For the FM-1.                                         |
| Four M3 x 10 mm screws              | For the case. Pan or button head, not countersunk.    |

There's no soldering. The 3D-printed case is on [MakerWorld](https://makerworld.com/en/models/3907091-fm-1-song-saver-case), with photos and print settings. The files are here too: [both parts together](case/songbuddy-case.3mf), or the [base](case/songbuddy-case-base.stl) and [lid](case/songbuddy-case-lid.stl) on their own.

## Set it up

1. Install [PlatformIO](https://platformio.org).
2. Connect the board straight to your computer with a USB data cable, without the splitter.
3. From the project folder, run:

   ```sh
   pio run -e cyd-s3 -t upload
   ```

4. Put the microSD card in the board.
5. Plug the splitter into the board. Connect the charger to its USB-C socket and your FM-1 to its USB-A socket.

Home should say **FM-1 connected**. To copy files to or from the card later, plug the board straight into your computer and use **More > USB disk**.

## Try it without the box

The simulator runs on Windows with a pretend FM-1. You need Python. From the project folder, run:

```sh
pip install platformio ziglang
pio run -e sim-win
.pio/build/sim-win/program.exe --fm1
```

Then tap **Save song** to save your first one.

For other systems, tests and how the code is laid out, see the [development notes](docs/development.md).

## How it differs from fm1buddy

This version keeps to songs, firmware, backups and audio recording, so the box stays simple. If you want more, such as MIDI routing or sample loading, use [fm1buddy](https://github.com/konsumer/fm1buddy#readme).

**Don't use fm1buddy's installer with this version.** It installs the original fm1buddy.

## Credits and license

Most of the code here is the work of [fm1buddy](https://github.com/konsumer/fm1buddy)'s authors, and this project wouldn't exist without it. The case takes some of its measurements from theirs. Like fm1buddy, it's licensed under GPL-3.0-only. See [LICENSE](LICENSE), and [LICENSING.md](LICENSING.md) for the other projects it builds on.
