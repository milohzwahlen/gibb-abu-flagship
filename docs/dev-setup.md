# Development environment setup (Linux)

Goal: build the firmware in CLion, upload it to the Nano ESP32 via USB, see its output,
and let Claude Code work in the repository. Miloh's machine runs **Linux**; commands are
for Debian/Ubuntu-based distributions (Arch/Fedora equivalents noted where they differ).
Follow the steps in order. Total time: about 30–60 minutes.

## 1. Git and GitHub

1. Install Git: `sudo apt install git` (Fedora: `sudo dnf install git`,
   Arch: `sudo pacman -S git`).
2. On GitHub, create a **private** repository named **`gibb-abu-flagship`** (no README,
   no .gitignore – they exist already).
3. In the repository settings → *Collaborators*, invite Ben.
4. Push this folder (run inside the repository folder):
   ```bash
   git init
   git add .
   git commit -m "chore: initial project scaffold"
   git branch -M main
   git remote add origin https://github.com/<your-user>/gibb-abu-flagship.git
   git push -u origin main
   ```
5. On GitHub, open the *Actions* tab: the CI run must turn green. This proves that the
   tests pass and both firmwares compile with PlatformIO.

## 2. PlatformIO Core

PlatformIO is the build system (compiler, libraries, upload tool). It needs Python 3.

Most current distributions do not allow `pip install` into the system Python
("externally-managed-environment"). Use **pipx**:

```bash
sudo apt install pipx python3-venv
pipx ensurepath          # then open a new terminal
pipx install platformio
pio --version            # must print a version
```

The unit tests on the PC need a C++ compiler: `sudo apt install build-essential`
(usually already installed).

## 3. USB permissions (udev rules) – required on Linux

By default, normal users may not access USB devices like the Nano. Without the following
steps, uploads fail with "permission denied" or "No DFU capable USB device available".

```bash
# 1. PlatformIO's udev rules (covers most boards and serial adapters)
curl -fsSL https://raw.githubusercontent.com/platformio/platformio-core/develop/platformio/assets/system/99-platformio-udev.rules \
  | sudo tee /etc/udev/rules.d/99-platformio-udev.rules

# 2. Extra rule for Arduino (VID 2341, incl. Nano ESP32 DFU mode) and Espressif (VID 303a)
printf 'SUBSYSTEMS=="usb", ATTRS{idVendor}=="2341", MODE="0666", TAG+="uaccess"\nSUBSYSTEMS=="usb", ATTRS{idVendor}=="303a", MODE="0666", TAG+="uaccess"\n' \
  | sudo tee /etc/udev/rules.d/60-arduino-esp32.rules

# 3. Reload the rules
sudo udevadm control --reload-rules
sudo udevadm trigger

# 4. Serial port access (Arch: group "uucp" instead of "dialout")
sudo usermod -a -G dialout,plugdev $USER
```

**Log out and log in again** (or reboot) so the new group membership takes effect.
Then unplug and replug the Nano.

Check: plug in the Nano and run `pio device list` – it should show a port like
`/dev/ttyACM0`.

## 4. CLion

1. CLion → *Settings → Plugins → Marketplace* → install **PlatformIO for CLion** →
   restart CLion.
2. *File → Open* → select the **`firmware`** folder (the one containing
   `platformio.ini`), not the repository root.
3. The first time, PlatformIO downloads the ESP32 toolchain and Arduino core
   (several hundred MB, a few minutes).
4. Use the PlatformIO tool window (or the run configurations the plugin creates) to
   *Build*, *Upload* and open the *Monitor*. The equivalent terminal commands:
   ```bash
   cd firmware
   pio run -e flight                 # build only
   pio run -e flight -t upload       # build + upload
   pio device monitor                # serial output (115200 baud), quit with Ctrl+C
   pio test -e native                # unit tests on the PC
   ```
   If CLion does not find `pio`, start CLion from a terminal after `pipx ensurepath`,
   or set the path to `~/.local/bin/pio` in the plugin settings.

## 5. Uploading to the Nano ESP32

- Connect the Nano with a **USB-C data cable** (some cables only charge – if nothing
  happens, try another cable).
- PlatformIO uploads via **DFU** (USB bootloader).
- **If the upload fails** ("No DFU capable USB device"): press the **reset button on the
  Nano twice quickly**. The RGB LED starts pulsing green = bootloader mode. Upload again.
  After uploading, press reset once to start the new program.
- Still failing: check §3 (udev rules, logged out and in again?) and try another cable
  or USB port (directly on the computer, not through a hub).
- Two boards connected at once: choose the port explicitly,
  `pio device monitor -p /dev/ttyACM1` (list ports with `pio device list`).

## 6. Claude Code

1. Install Claude Code following the official instructions
   (https://docs.claude.com/en/docs/claude-code).
2. Open a terminal **in the repository root** (`gibb-abu-flagship/`) and run `claude`.
3. Claude Code reads `CLAUDE.md` automatically. Good first message:
   > Read CLAUDE.md and docs/progress.md, then tell me the next step.
4. Rules for working with Claude Code are in `CLAUDE.md` §6. In short: small steps,
   tests, docs updated in the same commit, `docs/progress.md` updated at the end of
   every session.

## 7. Checklist

- [ ] GitHub repo `gibb-abu-flagship` created, Ben invited, first push done
- [ ] CI on GitHub is green
- [ ] `pio --version` works
- [ ] udev rules installed, logged out and in again, `pio device list` shows the Nano
- [ ] `pio test -e native` passes locally
- [ ] CLion opens `firmware/` and builds `flight` and `ground`
- [ ] A Nano receives an upload and prints its banner in the serial monitor
- [ ] `claude` starts in the repo root

## Other operating systems (e.g. for Ben)

- **Windows:** install Python from python.org, then `python -m pip install platformio`.
  The DFU upload needs a driver: install the Arduino IDE 2 once and, in its Boards
  Manager, *"Arduino ESP32 Boards"*. Local unit tests need MinGW/MSYS2 – optional,
  GitHub Actions runs them anyway.
- **macOS:** `brew install pipx && pipx install platformio`. No driver needed.
