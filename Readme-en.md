# Conference Captive Portal & Linktree (Banana Pi BPI-Leaf-S3)

![Banana Pi BPI-Leaf-S3](bpi_leaf_s3_banner.jpg)

An all-in-one, standalone **Captive Portal** and **Linktree Hub** for conferences, workshops, and events, built for the **Banana Pi BPI-Leaf-S3 (ESP32-S3)**.

> **What is the Banana Pi BPI-Leaf-S3?**  
> It is a compact, low-power microcontroller development board powered by the **ESP32-S3** (Dual-Core 240 MHz), featuring built-in **Wi-Fi / Bluetooth LE**, **USB-C**, **8 MB Flash**, **2 MB PSRAM**, and an onboard **RGB NeoPixel LED**. Because it can be powered by any standard USB port or power bank, it works great as a portable, standalone Wi-Fi onboarding hub at event venues.  
> Official documentation: [Banana Pi Wiki](https://docs.banana-pi.org/en/BPI-Leaf-S3/BananaPi_BPI-Leaf-S3) • [BPI-Steam Leaf-S3 Docs](https://bpi-steam.com/Leaf_S3_doc/en/)

It runs with **zero external libraries** (using only the official ESP32 Arduino Core) and requires no internet connection to serve the welcome page, 1-tap Wi-Fi password copy, Linktree buttons, live announcement banner, and admin analytics dashboard.

---

## Table of Contents
1. [Overview & Architecture](#overview--architecture)
2. [Installation, Build & Upload Guide (Linux)](#installation-build--upload-guide-linux)
3. [User & Organizer Manual](#user--organizer-manual)
4. [Code Configuration](#code-configuration)

---

## Overview & Architecture

When a conference venue has a long or complex Wi-Fi password, attendees struggle to type it in. The **BPI-Leaf-S3** solves this by acting as a dedicated **Onboarding Hub**:

1. Broadcasts an open (or optionally WPA2-protected) Wi-Fi network (`Conference-Welcome`).
2. As soon as an attendee connects on their phone, the **Captive Portal** automatically pops up.
3. Displays (with a one-tap **`🇬🇧 English` / `🇬🇷 Ελληνικά`** language toggle button at the top):
   - **Live Announcement Banner** (with color-coded severity).
   - **Main Conference Wi-Fi Card** with a **1-Tap Copy** button for the password.
   - **Up to 6 Linktree Buttons** (Schedule, Speakers, Venue Map, Feedback Form, etc.).
   - **Offline Info Box** (e.g., registration desk location, first aid room).
4. Includes a password-protected hidden admin panel (`/pinakas`, also bilingual EL/EN) where the organizer can edit both Greek and English text, links, Wi-Fi credentials, and the live banner in real time, monitor **analytics**, and **export CSV / JSON** reports.

### Screenshots

| Attendee View (Captive Portal) | Admin Dashboard (`/pinakas`) |
| :---: | :---: |
| ![Captive Portal](captive-portal.png) | ![Admin Panel](captive-portal-admin.png) |

### Technical Specifications
- **Board:** Banana Pi BPI-Leaf-S3 (ESP32-S3, Dual-Core 240 MHz, 8 MB Flash, 2 MB PSRAM)
- **Libraries:** `WiFi.h`, `WebServer.h`, `DNSServer.h`, `Preferences.h` (all built into `esp32:esp32`)
- **Captive Portal Detection:** Handles OS probes for Android (`/generate_204`, `/gen_204`), iOS/macOS (`/hotspot-detect.html`, `/library/test/success.html`), and Windows (`/connecttest.txt`, `/ncsi.txt`, `/redirect`).
- **Persistent Storage:** All configuration and analytics counters are stored in Flash via `Preferences` (NVS namespace `confportal`), surviving reboots and power loss.
- **Status LED (NeoPixel `GPIO48`):**
  - 🟠 **Orange:** Booting / initializing
  - 🟢 **Green:** Ready
  - 🔵 **Brief Blue Flash:** Page view, Wi-Fi copy, or link click

---

## Installation, Build & Upload Guide (Linux)

Tested on **Fedora Linux 45** using `arduino-cli`.

### Step 1: Verify Board Connection
Connect the **BPI-Leaf-S3** via USB-C and verify it appears on USB:
```bash
lsusb
```
Expected output:
```text
Bus 001 Device 010: ID 303a:80e0 Banana Pi BPI-Leaf-S3 Device
```

### Step 2: Install `arduino-cli`
```bash
mkdir -p ~/.local/bin
curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | BINDIR=~/.local/bin sh
```

### Step 3: Configure & Install ESP32 Board Core
```bash
~/.local/bin/arduino-cli config init --overwrite
~/.local/bin/arduino-cli config add board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
~/.local/bin/arduino-cli core update-index
~/.local/bin/arduino-cli core install esp32:esp32
```

Verify the BPI-Leaf-S3 board definition is available:
```bash
~/.local/bin/arduino-cli board listall | grep -i leaf
```
Output:
```text
BPI-Leaf-S3                                 esp32:esp32:bpi_leaf_s3
```

### Step 4: Enable Serial Port (`/dev/ttyACM0`) on Linux
If `/dev/ttyACM0` does not appear or returns `Permission denied`:

1. Load the `cdc_acm` kernel module:
   ```bash
   sudo modprobe cdc_acm
   ```
2. Verify the port exists:
   ```bash
   ls -la /dev/ttyACM*
   ```
3. Grant read/write permissions:
   - **Immediate (temporary):**
     ```bash
     sudo chmod a+rw /dev/ttyACM0
     ```
   - **Permanent (takes effect on next login):**
     ```bash
     sudo usermod -aG dialout $USER
     ```

### Step 5: Compile the Sketch
```bash
~/.local/bin/arduino-cli compile --fqbn esp32:esp32:bpi_leaf_s3 code/ConferencePortal
```

### Step 6: Upload Firmware (and Bootloader Mode)
```bash
~/.local/bin/arduino-cli upload -p /dev/ttyACM0 --fqbn esp32:esp32:bpi_leaf_s3 code/ConferencePortal
```

#### Troubleshooting: `Failed to connect to ESP32-S3: No serial data received`
If the board is running previous firmware that prevents auto-reset, enter **Bootloader Mode** manually:
1. Hold down the **BOOT** (`IO0`) button.
2. While holding **BOOT**, press and release the **RST** button.
3. Release the **BOOT** button.
4. Re-apply permissions if the device re-enumerated: `sudo chmod a+rw /dev/ttyACM0`.
5. Run the `upload` command again.

When complete, `esptool` resets the board and the NeoPixel LED turns **green**.

---

## User & Organizer Manual

### 1. Attendee Experience
1. **Connect to Wi-Fi:** Join **`Conference-Welcome`** (or scan a printed Wi-Fi QR code).
2. **Automatic Captive Portal:** Android, iOS, and Windows automatically open `http://192.168.4.1/`.
3. **1-Tap Wi-Fi Copy:** Tap **Copy** next to the main conference Wi-Fi password, then switch to the venue's high-speed Wi-Fi and paste it.
4. **Linktree & Offline Info:** Tap any of the conference links (Schedule, Speakers, Map, Feedback) or read the offline info box.

> **Why this scales:** Because the ESP32-S3 SoftAP comfortably handles ~4–8 simultaneous clients, having attendees connect, copy the password, and immediately switch to the main venue Wi-Fi lets hundreds of attendees use the onboarding portal sequentially without congestion.

### 2. Organizer Admin Panel (`/pinakas`)
1. Connect to **`Conference-Welcome`**.
2. Navigate to:
   ```text
   http://192.168.4.1/pinakas
   ```
3. Sign in with HTTP Basic Auth (default: `admin` / `conf2026!`).

#### What you can manage live from `/pinakas`:
- **Analytics Dashboard:**
  - Total Portal Views, Wi-Fi Password Copies, Currently Connected Clients, and per-link click counts with progress bars.
  - **Export CSV** (`/pinakas/export.csv`), **Export JSON** (`/pinakas/export.json`), and **Reset Stats**.
- **Live Announcement Banner:**
  - Toggle visibility on/off, pick color (`info`, `success`, `warn`, `alert`), and update the banner message in real time.
- **Main Conference Wi-Fi:**
  - Edit the venue SSID and password (leave SSID empty to hide the Wi-Fi card).
- **Portal Text & Linktree Buttons (EL / EN):**
  - Edit Conference Title, Subtitle, Offline Info text, Live Banner, and up to 6 Linktree buttons in both Greek (`EL`) and English (`EN`). Leaving an English field blank automatically falls back to the Greek text, and leaving a button's label or URL blank hides it.

### 3. Printed QR Code Tip
Print a Wi-Fi QR code on registration desks or badges so attendees can join with a single scan:
```text
WIFI:T:nopass;S:Conference-Welcome;;
```

---

## Code Configuration

Before uploading, you can customize the hardcoded defaults at the top of `code/ConferencePortal/ConferencePortal.ino`:

| Constant | Default | Purpose |
|---|---|---|
| `PORTAL_AP_SSID` | `"Conference-Welcome"` | Wi-Fi SSID broadcast by the BPI-Leaf-S3 |
| `PORTAL_AP_PASS` | `""` | Leave empty `""` for open Wi-Fi, or >= 8 chars for WPA2 |
| `ADMIN_PATH` | `"/pinakas"` | Hidden URL path for the admin dashboard |
| `ADMIN_USER` | `"admin"` | Admin HTTP Basic Auth username |
| `ADMIN_PASS` | `"conf2026!"` | Admin HTTP Basic Auth password (change before production!) |

---

## License

This project is licensed under the **GNU Affero General Public License v3.0 (AGPL-3.0)** — see the [LICENSE](LICENSE) file for details.
