# CIC Suite for BMW CIC head units

**English** · [ქართული](README.ka.md)

One free USB stick that installs the [CIC Plugin Framework (CFW)](https://github.com/josemalm32/cic-plugin-framework) 0.12.0 together with modified builds of three apps by josemalm32:

- **Live Monitor**: live engine data with graphic layouts ([cic-live-monitor](https://github.com/josemalm32/cic-live-monitor))
- **Fault memory**: reads and clears the fault memory of all control units ([cic-bmw-diagnostics](https://github.com/josemalm32/cic-bmw-diagnostics))
- **xDrive**: xDrive diagnosis ([cic-xdrive](https://github.com/josemalm32/cic-xdrive))

The menus stay the same as in the original apps. The changes are the visuals, Russian language, new layouts, tyre pressures, turn signals and a 0-100 timer.

Everything here is **free and non-commercial**. Do not sell it. See [License](#license).

> **CarPlay is not included.** This suite does not install, change or remove CarPlay. On the test car, an
> already installed CarPlay plugin keeps working alongside CFW.

> **Tested car:** BMW F30 2012, N20 engine, CIC HIGH (1280x480). Most features should work on other CIC cars, but
> features marked *F30 N20* use values found on that car and may not work on others.

---

## Quick install (3 steps)

1. **Download** [CFW-0.12.0-CIC-Suite-usb.zip](https://github.com/kvachakhia/bmw-cic-suite/releases/latest/download/CFW-0.12.0-CIC-Suite-usb.zip) and **extract it** (right click → *Extract All*).
2. **Copy everything** from the extracted folder onto an **empty FAT32 USB stick**, straight onto the stick, not into a folder. The stick must show `CFW`, `plugins` and `NOTICES`.
3. Start the car, wait until the CIC has booted, and **plug in the stick**. The CIC installs everything and restarts by itself. Done: open **Vehicle Info**.

The details and troubleshooting are below.

---

## What works and what does not

**Status labels:**
- ✅ **Confirmed:** works in the test car.
- 🟡 **Built, not yet confirmed:** passes the tests on a computer, but has not been checked in a car yet.
- ❌ **Not possible:** cannot be done with CFW.

### Installer

| Feature | Status |
|---|---|
| One USB stick installs CFW + all apps, then restarts the CIC | ✅ |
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

### Known limits

| Item | Status |
|---|---|
| Showing data in the instrument cluster (KOMBI) | ❌ CFW apps can only read the car and draw on the CIC screen. There is no way to write to the cluster. |
| CarPlay navigation arrows in the cluster | ❌ Same reason. The arrows also go to the CarPlay plugin, not to these apps. |
| Reading values from the cluster (KOMBI) | ❌ On the test car it does not answer through CFW. |
| N20: rail pressure and boost target in Health | ❌ The N20 engine profile does not read them. Not shown. |
| Gearbox temperature | ❌ Not available. |
| Oil pressure | ❌ Not available. |

---

## Installation

You need a USB stick formatted as **FAT32**. 8 GB is plenty.

1. **Empty the stick completely.** Old files block the install. Watch out especially for `CFW\logs_only`, `CFW\uninstall` and `CFW\uninstall_apps`.
2. Download [`CFW-0.12.0-CIC-Suite-usb.zip`](https://github.com/kvachakhia/bmw-cic-suite/releases/latest/download/CFW-0.12.0-CIC-Suite-usb.zip) and **extract it to the root of the stick**. The root must contain `CFW\`, `plugins\` and `NOTICES\`, not a sub-folder.
3. Start the car (engine running is best) and wait until the CIC has fully booted.
4. Plug in the stick. The CIC installs everything and **restarts by itself**. This can take a few minutes.
5. After the restart, open **Vehicle Info** → **Fault memory**, **BMW CIC Live Monitor** or **xDrive**.
6. Remove the stick. The apps stay installed.

The stick writes a report to `CFWINSTALL.TXT` on the stick.

### If nothing happens

- **"ALREADY UP TO DATE"** means the same versions are already installed. Nothing is wrong.
- If you removed an app in Settings, the stick will **not** reinstall it. Reinstall it from
  **Settings → CFW → Install and manage apps**.
- If the stick still has old flag files in `CFW\`, delete them and try again.

### Updating from an older version of this suite

Extract the new ZIP over an emptied stick and plug it in, the same way as above.

If you installed an earlier test version, remove these entries once in **Settings → CFW → Install and manage apps**: **Health**, **Temperatures**, **G-Force** and **N20 Probe**. They are no longer needed, because their screens are now layouts inside Live Monitor.

### Uninstall

- **One app:** Settings → CFW → Install and manage apps.
- **All apps:** put an empty file named `uninstall_apps` into the `CFW\` folder of the stick and plug it in.
- **CFW itself:** put an empty file named `uninstall` into the `CFW\` folder of the stick and plug it in.

### Getting logs for a bug report

Put an empty file named `logs_only` into the `CFW\` folder of the stick and plug it in. Then open the apps once, so that they write their logs. The logs go to `CFWLOGS\` on the stick. Attach that folder to your issue.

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
| `CIC-Suite-source.zip` | Modified source: Live Monitor (0.9.1 → 0.9.14), BMW Diagnostics (0.5.0 → 0.5.4), the changed `plugin.ini` of xDrive (0.8.2 → 0.8.3), `make_installer.py` and the tools that made the Russian fault texts |
| `LICENSE.md`, `NOTICE.md` | License and required notices |
| `CHANGES.txt` | What was changed in each app |

## Building

Unpack `CIC-Suite-source.zip`. Each app (`apps/...`) builds with the free SH4 GCC (`gcc-sh4-linux-gnu`) and the CFW SDK (`CFW-sdk.zip` from the CFW v0.12.0 release):

```sh
export CFW_SDK=/path/to/sdk
python3 tools/build.py              # app package
python3 tools/build.py --host-test  # UI render tests on the computer (Live Monitor)
python3 tools/run_host_tests.py     # tests (Diagnostics)
```

The installer is put together with `make_installer.py CFW-0.12.0-usb.zip notices out.zip app1.zip app2.zip ...`.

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
