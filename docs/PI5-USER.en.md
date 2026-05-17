# Raspberry Pi 5 — User Guide (Community Hardware Test)

**Audience:** You have a **physical Raspberry Pi 5**. No build machine required if you use the release tarball.

| Item | Detail |
|------|--------|
| Status | **Experimental preview** — maintainer has **no Pi 5**; real boot is **not verified** by the project yet |
| Goal | Boot the T-Kernel 2.0 AArch64 port (M5b) and share serial logs |
| Time | ~10–15 min SD setup + ~5 min capture logs |

This is **not** an official TRON Forum BSP.

---

## 1. What you need

| Required | Notes |
|----------|--------|
| **Raspberry Pi 5** | Model B (BCM2712) assumed |
| **microSD** | Any card with a readable **FAT32 boot** partition (e.g. Raspberry Pi OS) |
| **Power** | Official Pi 5 USB-C supply recommended |
| **USB–serial adapter** | **3.3 V** TTL only (5 V-only adapters can damage GPIO) |
| **Release asset** | `tk2-rpi5-handoff-YYYYMMDD.tar.gz` from GitHub Releases |

---

## 2. Package contents

After extracting the `.tar.gz`:

| File | Purpose |
|------|---------|
| `kernel8.img` | Kernel image → copy to SD **boot** root |
| `config-rpi5-append.txt` | Lines to **append** to `config.txt` |
| `README-Pi5.ja.md` or `README-Pi5.en.md` | This guide |
| `SHA256SUMS` | Optional integrity check |

```bash
sha256sum -c SHA256SUMS
```

---

## 3. SD card setup

1. Power off the Pi, insert the SD card into your PC.  
2. Open the **small FAT32 volume** (contains `config.txt`) — not the ext4 rootfs.  
3. **Back up** `config.txt` and any existing `kernel8.img`.  
4. Copy the release **`kernel8.img`** to the boot partition root (overwrite if present).  
5. Open `config.txt` and **append** everything from `config-rpi5-append.txt`:

```ini
arm_64bit=1
enable_uart=1
enable_rp1_uart=1
uart_2ndstage=1
kernel=kernel8.img
```

**`enable_rp1_uart=1` is required** for the 40-pin header UART on Pi 5.

6. Eject safely, reinsert into the Pi.

---

## 4. Serial wiring and terminal

| Pi 5 | USB adapter |
|------|-------------|
| GND | GND |
| TX (GPIO14, pin 8) | RX |
| RX (GPIO15, pin 10) | TX |

**115200 8N1**, no flow control. Open the terminal **before** applying power.

---

## 5. Success markers

```
tk2-aarch64 (Raspberry Pi 5 / BCM2712)
[board_init] UART OK (RP1 PL011)
...
ABABABABAB
[M5b] kernel idle (no runnable tasks)
```

---

## 6. Troubleshooting

| Symptom | Check |
|---------|--------|
| No output | `enable_rp1_uart=1`, wiring, 115200, correct COM port |
| Only `EEEE...` | Old image — use the latest release `kernel8.img` |
| `KERNEL PANIC` | Copy full **EC, ESR, ELR, FAR** — still very useful |
| HDMI blank | Often expected; use serial |

Restore your backed-up `kernel8.img` / `config.txt` to return to Raspberry Pi OS.

---

## 7. Report results

Open an issue at: https://github.com/HIDEYUKI-KISHIDA/tkernel2-aarch64/issues  

Include board model, tarball name, full serial log from power-on, and whether you saw `ABABABABAB` or `KERNEL PANIC`.

---

## 8. Build from source (optional)

```bash
git clone https://github.com/HIDEYUKI-KISHIDA/tkernel2-aarch64.git
cd tkernel2-aarch64
git clone https://github.com/tron-forum/tkernel_2.git ../tkernel_2
export TKERNEL2_ROOT=../tkernel_2
make M5B=1 BOARD=rpi5 handoff-rpi5
```

See [BUILD.ja.md](BUILD.ja.md), [PI5.ja.md](PI5.ja.md), [STATUS.ja.md](STATUS.ja.md).
