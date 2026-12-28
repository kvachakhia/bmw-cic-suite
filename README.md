# CIC Suite for BMW CIC head units

**English** · [ქართული](README.ka.md)

One free USB flash drive that installs the [CIC Plugin Framework (CFW)](https://github.com/josemalm32/cic-plugin-framework) 0.12.0 together with modified builds of three apps by josemalm32:

- **Live Monitor**: live engine data with graphic layouts ([cic-live-monitor](https://github.com/josemalm32/cic-live-monitor))
- **Fault memory**: reads and clears the fault memory of all control units ([cic-bmw-diagnostics](https://github.com/josemalm32/cic-bmw-diagnostics))
- **xDrive**: xDrive diagnosis ([cic-xdrive](https://github.com/josemalm32/cic-xdrive))

The menus stay the same as in the original apps. The changes are the visuals, Russian language, new layouts, tyre pressures, turn signals and a 0-100 timer.

Everything here is **free and non-commercial**. Do not sell it. See [License](#license).

> **CarPlay is not included.** For wired CarPlay on the CIC, see [bmw-cic-carplay](https://github.com/dommett/bmw-cic-carplay). It is a separate install.
> This suite does not install, change or remove CarPlay. On the test car, CarPlay keeps working alongside CFW.

> **Tested car:** BMW F30 2012, N20 engine, CIC HIGH (1280x480). Most features should work on other CIC cars, but
> features marked *F30 N20* use values found on that car and may not work on others.

---

## Screenshots

| | |
|---|---|
| ![Live Monitor: Overview (boost, rpm, temperatures, tyres)](screenshots/live-monitor-overview.jpg) | ![Live Monitor: Gauges](screenshots/live-monitor-gauges.jpg) |
| Live Monitor: Overview (boost, rpm, temperatures, tyres) | Live Monitor: Gauges |
| ![Live Monitor: 0-100 timer](screenshots/live-monitor-0-100.jpg) | ![Live Monitor: Settings](screenshots/live-monitor-settings.jpg) |
| Live Monitor: 0-100 timer | Live Monitor: Settings |
| ![Fault memory: board with 6 groups](screenshots/fault-memory-board.jpg) | ![Fault memory: a group (Body)](screenshots/fault-memory-group.jpg) |
| Fault memory: board with 6 groups | Fault memory: a group (Body) |
| ![Fault memory: faults of one unit](screenshots/fault-memory-unit.jpg) | ![Fault memory: fault details](screenshots/fault-memory-detail.jpg) |
| Fault memory: faults of one unit | Fault memory: fault details |

*Photos from the test car (F30 N20), Fault memory in Russian.*

---

## Quick install (3 steps)

1. **Download** [CFW-0.12.0-CIC-Suite-usb.zip](https://github.com/kvachakhia/bmw-cic-suite/releases/latest/download/CFW-0.12.0-CIC-Suite-usb.zip) and **extract it** (right click → *Extract All*).
2. **Copy everything** from the extracted folder onto an **empty FAT32 USB flash drive**, straight onto the drive, not into a folder. The drive must show `CFW`, `plugins` and `NOTICES`.
3. Start the car, wait until the CIC has booted, and **plug in the flash drive**. The CIC installs everything and restarts by itself. Done: open **Vehicle Info**.

The details and troubleshooting are below.

---

## What works and what does not

**Status labels:**
- ✅ **Confirmed:** works in the test car.
- 🟡 **Built, not yet confirmed:** passes the tests on a computer, but has not been checked in a car yet.

### Installer

| Feature | Status |
|---|---|
| One USB flash drive installs CFW + all apps, then restarts the CIC | ✅ |
| Apps appear in **Vehicle Info** | ✅ |
| xDrive no longer blocks the diagnosis service (autostart turned off) | ✅ |

### Fault memory (BMW Diagnostics 0.5.4)

| Feature | Status |
|---|---|
| Reads all control units and their faults (18 units on the test car) | ✅ |
| Clears faults (one unit, or all) | 🟡 (original app feature, not tried in the test car) |
| Full-screen board with 6 groups: Drivetrain, Chassis, Safety, Body, Comfort, Infotainment. Each shows its fault count and how many faults are present now | ✅ |
| Read again / Clear all faults / Look for all units buttons | ✅ |
| Group → units → faults → fault details, all in the same full-screen look | 🟡 |
| The board opens again every time you enter the menu entry | 🟡 |
| Russian language (Settings row: Auto / English / Russian) and Russian fault texts for common units | 🟡 |
| BACK from the board goes to the original BMW list | ✅ |

### Live Monitor 0.9.14

| Feature | Status |
|---|---|
| Live values: rpm, boost, temperatures, air flow, lambda, ignition, etc. (whatever the engine profile supports) | ✅ |
| Factory-style colours and fonts | ✅ |
| Speed from the CIC's own vehicle speed (GPS only as fallback) | ✅ |
| Tyre pressures and temperatures in the Overview layout (*F30 N20*, RDC unit) | ✅ |
| **Overview** layout: rpm and boost bars, oil, coolant, intake and speed, plus the car seen from above with its tyres | ✅ |
| **M Performance** layout: ring gauges and M stripes | 🟡 |
| **Health** layout: boost, rail pressure or air flow, and lambda, with targets where the engine provides them, plus temperatures | 🟡 |
| **Temperatures** layout: coolant, oil, intake | 🟡 |
| **G-Force** layout: dot in a ring, with peaks. Calculated from GPS once a second, so it is approximate | 🟡 |
| **0-100** layout: 0-60, 0-100 and 100-200 km/h times, plus best 0-100 | 🟡 |
| Turn signals flashing on the car in the Overview layout (*F30 N20*, FEM unit) | 🟡 |
| Russian language (Settings → Language) | 🟡 |

All layouts are chosen in **Live Monitor → Settings → Layout**. There are no separate menu entries.

---

## Installation

You need a USB flash drive formatted as **FAT32**. 8 GB is plenty.

1. **Empty the flash drive completely.** Old files block the install. Watch out especially for `CFW\logs_only`, `CFW\uninstall` and `CFW\uninstall_apps`.
2. Download [`CFW-0.12.0-CIC-Suite-usb.zip`](https://github.com/kvachakhia/bmw-cic-suite/releases/latest/download/CFW-0.12.0-CIC-Suite-usb.zip) and **extract it to the root of the flash drive**. The root must contain `CFW\`, `plugins\` and `NOTICES\`, not a sub-folder.
3. Start the car (engine running is best) and wait until the CIC has fully booted.
4. Plug in the flash drive. The CIC installs everything and **restarts by itself**. This can take a few minutes.
5. After the restart, open **Vehicle Info** → **Fault memory**, **BMW CIC Live Monitor** or **xDrive**.
6. Remove the flash drive. The apps stay installed.

The flash drive writes a report to `CFWINSTALL.TXT` on the flash drive.

### If nothing happens

- **"ALREADY UP TO DATE"** means the same versions are already installed. Nothing is wrong.
- If you removed an app in Settings, the flash drive will **not** reinstall it. Reinstall it from
  **Settings → CFW → Install and manage apps**.
- If the flash drive still has old flag files in `CFW\`, delete them and try again.

### Updating from an older version of this suite

Extract the new ZIP over an emptied flash drive and plug it in, the same way as above.

If you installed an earlier test version, remove these entries once in **Settings → CFW → Install and manage apps**: **Health**, **Temperatures**, **G-Force** and **N20 Probe**. They are no longer needed, because their screens are now layouts inside Live Monitor.

### Uninstall

- **One app:** Settings → CFW → Install and manage apps.
- **All apps:** put an empty file named `uninstall_apps` into the `CFW\` folder of the flash drive and plug it in.
- **CFW itself:** put an empty file named `uninstall` into the `CFW\` folder of the flash drive and plug it in.

### Getting logs for a bug report

Put an empty file named `logs_only` into the `CFW\` folder of the flash drive and plug it in. Then open the apps once, so that they write their logs. The logs go to `CFWLOGS\` on the flash drive. Attach that folder to your issue.

---

## Using it

- **Fault memory:** turn the iDrive knob to move between the tiles, press to open. **Read faults** starts the diagnosis. It takes a while, and the board fills in as it reads. BACK goes one step back. From the tiles, BACK goes to the BMW list.
- **Live Monitor:** open the graphic view row for the full-screen layouts. Turn the knob to switch layouts, or pick one in **Settings → Layout**. BACK leaves the full screen.
- **0-100:** stop the car until the screen says *Ready*, then accelerate. The timer starts at 0.5 km/h. Lifting off (speed dropping 5 km/h) or 60 s ends the run. **Only use it on a closed, safe road.** Accuracy depends on how often the CIC sends the speed.

---

## Safety

- All apps only **read** the car. Fault memory can also **clear** faults when you ask it to.
- Do not watch the screen while driving.
- You use this at your own risk. If something goes wrong, uninstall as described above.

---

## Repository layout

| File | What is in it |
|---|---|
| [Releases](https://github.com/kvachakhia/bmw-cic-suite/releases) | The ready USB installer ZIP |
| `apps/live-monitor/` | Modified source of cic-live-monitor (0.9.1 → 0.9.14) |
| `apps/bmw-diagnostics/` | Modified source of cic-bmw-diagnostics (0.5.0 → 0.5.4) |
| `apps/xdrive/` | The changed `plugin.ini` of cic-xdrive (0.8.2 → 0.8.3) |
| `installer/` | `make_installer.py`, which builds the USB ZIP |
| `tools/russian/` | Phrase dictionaries and the script that made the Russian fault texts |
| `NOTICES/` | Licenses and notices of each original project |
| `LICENSE.md`, `NOTICE.md` | License and required notices |
| `CHANGES.txt` | What was changed in each app |

## Building

Each app builds with the free SH4 GCC (`gcc-sh4-linux-gnu`) and the CFW SDK (`CFW-sdk.zip` from the CFW v0.12.0 release):

```sh
export CFW_SDK=/path/to/sdk
cd apps/live-monitor && python3 tools/build.py               # app package (out/)
cd apps/live-monitor && python3 tools/build.py --host-test   # UI render tests on the computer
cd apps/bmw-diagnostics && python3 tools/build.py            # app package (out/)
cd apps/bmw-diagnostics && python3 tools/run_host_tests.py   # tests
python3 installer/make_installer.py CFW-0.12.0-usb.zip NOTICES out.zip app1.zip app2.zip ...
```

---

## Credits

- CFW, Live Monitor, BMW Diagnostics and xDrive: **josemalm32**, https://github.com/josemalm32
- LVGL: MIT license.
- Montserrat font: SIL Open Font License 1.1 (see `NOTICE.md`).
- The changes in this suite are listed in `CHANGES.txt`.

## License

The original software and these modified versions are distributed under the **PolyForm Noncommercial License 1.0.0**: https://polyformproject.org/licenses/noncommercial/1.0.0

Required Notice: Copyright (c) 2026 josemalm32 (https://github.com/josemalm32)

You may use, share and modify it for **non-commercial** purposes only. When you share it, include this notice and the license text, which are in `NOTICES/` in every release.

This project is not affiliated with or endorsed by BMW AG. BMW, CIC, iDrive and xDrive are trademarks of BMW AG.
