
<h1 align="center">
  <span style="color:#E63946">IKAROS</span><span style="color:#1D3557">-POCKET</span>
</h1>

<p align="center">
  <em>A pocket-sized cyberdeck for Wi-Fi auditing and penetration testing.</em>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Platform-Raspberry%20Pi%20Zero%202W-A2024C" alt="Platform">
  <img src="https://img.shields.io/badge/Display-128x128%20ST7735-1D3557" alt="Display">
  <img src="https://img.shields.io/badge/Language-C%2B%2B17-00599C" alt="Language">
  <img src="https://img.shields.io/badge/Status-Active-success" alt="Status">
</p>

---

## Overview

**Ikaros-Pocket** is a custom-built portable cyberdeck running native C++ firmware on a Raspberry Pi Zero 2W. It is designed for practical, field-ready Wi-Fi security auditing and network analysis.

The device operates completely headless (no desktop environment), communicating directly with the SPI display and GPIO buttons through a custom state-machine-driven interface. Every pixel is drawn by hand — no Qt, no X11, no heavy frameworks.

---

## Features

### Current
- **Wi-Fi Handshake Capture:** Intercepts WPA/WPA2 handshakes with automatic channel hopping via `airodump-ng`.
- **Wi-Fi Decrypt:** Offline dictionary attacks on captured handshakes using `aircrack-ng`.
- **Network Scanner:** Port scanning and device discovery via `nmap`.
- **File Manager:** Browse, navigate, and view files stored on the device.
- **Wi-Fi Connection:** Scan available networks and connect (Work in Progress).
- **Custom Techwear UI:** A lightweight 128x128 interface rendered directly over SPI.

### Planned
- Stable Wi-Fi connection with on-screen password keyboard.
- Built-in text file editor.
- Cyrillic font rendering support.
- Retro games and emulators (CHIP-8, Snake, Tetris).
- Bluetooth device scanner.
- USB gadget / HID emulation mode.
- Additional security utilities added as needed in the field.

---

## Hardware

| Component | Specification |
|---|---|
| **SBC** | Raspberry Pi Zero 2W |
| **Display** | Waveshare 1.44" LCD HAT (ST7735, 128x128, SPI) |
| **Input** | 5-way joystick + 3 action buttons (GPIO) |
| **Power** | 18650 cell + boost converter |
| **OS** | Raspberry Pi OS Lite 64-bit (Bookworm) |

---

## Installation & Setup

### 1. Install Dependencies
Update your system and install the required tools:
```bash
sudo apt update && sudo apt full-upgrade -y
sudo apt install build-essential network-manager aircrack-ng nmap
```

### 2. Configure Boot Settings (MANDATORY)
To prevent phantom button presses and ensure the display works correctly, you must enable SPI and configure GPIO pull-ups.

Open the configuration file:
```bash
sudo nano /boot/firmware/config.txt
```
*(Note: On older OS versions, this path may be `/boot/config.txt`)*

Add the following lines to the very bottom of the file:
```text
# Enable SPI for the display
dtparam=spi=on

# Hardware pull-up for buttons and joystick to 3.3V (Input + Pull-Up)
# Pins: 5, 6, 13, 16, 19, 20, 21, 26
gpio=5,6,13,16,19,20,21,26=ip,pu

# Configure display pins as outputs with default high state (Output + Drive High)
# Pins: 24 (Backlight), 25 (DC), 27 (Reset)
gpio=24,25,27=op,dh
```
Save the file (`Ctrl+O`, `Enter`) and exit (`Ctrl+X`). Then, reboot the device:
```bash
sudo reboot
```

### 3. Build the Project
```bash
git clone https://github.com/<your-username>/ikaros-pocket.git
cd ikaros-pocket
make
```

### 4. Run
To run manually:
```bash
sudo ./ikaros-pocket
```

To enable autostart on boot, install the systemd service:
```bash
sudo cp ikaros-pocket.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable --now ikaros-pocket
```

---

## Controls

| Input | Action |
|---|---|
| **Joystick Up / Down** | Navigate lists and menus |
| **Joystick Left / Right** | Go back / Enter directory or file |
| **KEY1 / Joystick Press** | Select / Confirm action |
| **KEY2** | Back / Cancel / Delete character |
| **KEY3** | Emergency return to main menu |

---

## Roadmap

- [x] Core state machine and UI framework
- [x] Wi-Fi handshake capture and decrypt
- [x] Network scanning (nmap)
- [x] File manager and text viewer
- [ ] Stable Wi-Fi connection with WPA password input
- [ ] Text editor
- [ ] Cyrillic font rendering
- [ ] Games / Emulators
- [ ] Bluetooth scanner
- [ ] USB gadget mode

---

## Credits

**Developer & Firmware**  
[arlekin] — Hardware assembly, C++ firmware, and UI design.  
Donate: ([https://github.com/your-nickname](https://dalink.to/arlekin_7))

**Logo & Visual Identity**  
[Martisha] — Logo design and visual concept.  
Telegram: [@Marrttisha]([https://t.me/channel-name](https://t.me/Marrttisha))

---

## Disclaimer

This project is released strictly for educational purposes and authorized security testing of networks you own or have explicit permission to test. Using this software for unauthorized access to computer systems or networks is illegal. Use responsibly and in strict accordance with the laws of your jurisdiction.

---

<p align="center">
  <em>Built with bare hands and bare metal.</em>
</p>
```
