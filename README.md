# tk2-aarch64

Community port of **T-Kernel 2.0** to **AArch64** (ARMv8-A).

| Item | Detail |
|------|--------|
| **Target (today)** | QEMU `virt` machine, GICv2, PL011 UART |
| **Kernel link mode** | **M5b** — official [`tkernel_2`](https://github.com/tron-forum/tkernel_2) sources + this port’s `sysdepend` |
| **Verified test** | Dual-task mutex alternation (`ABABABABAB`), `tk_ext_tsk`, init task return |
| **Planned** | **M6** Raspberry Pi 4, **M7** Pi 5 (GICv3) |

This is **not** an official [TRON Forum](https://www.tron.org/) board support package (BSP).

**Author:** Hideyuki Kishida  
**Contact:** [kishida19002709@gmail.com](mailto:kishida19002709@gmail.com)  
**GitHub:** [@HIDEYUKI-KISHIDA](https://github.com/HIDEYUKI-KISHIDA)  

Licenses: [LICENSE](LICENSE) (MIT for port code) and [NOTICE](NOTICE) (T-Kernel 2.0 / T-License 2.2).

---

## Quick start (M5b, recommended)

**Host:** Linux or WSL2 with `gcc-aarch64-linux-gnu` and `qemu-system-aarch64`.

### 1. Clone this repository

```bash
# GitHub リポジトリ名の例: tkernel2-aarch64（スペース不可。表示名は GitHub で「T-Kernel 2.0 - AArch64」にできる）
git clone https://github.com/HIDEYUKI-KISHIDA/tkernel2-aarch64.git
cd tkernel2-aarch64
```

### 2. Clone official T-Kernel 2.0 sources (required for M5b)

```bash
# Example: sibling directory
git clone https://github.com/tron-forum/tkernel_2.git ../tkernel_2
```

### 3. Build and run

```bash
sudo apt install -y gcc-aarch64-linux-gnu binutils-aarch64-linux-gnu qemu-system-arm
make clean
make M5B=1 TKERNEL2_ROOT=../tkernel_2
make M5B=1 run
```

Exit QEMU: `Ctrl+A`, then `X`.

**Success markers:** `ABABABABAB`, `[M5] COMPLETE`, `[M5b] kernel idle (no runnable tasks)`.

Full log reference: [tk2-aarch64-port-spec.md](tk2-aarch64-port-spec.md) §13.6.

---

## Build modes

| Mode | Command | Description |
|------|---------|-------------|
| **M5b** (recommended) | `make M5B=1` | Links upstream `tkernel_2` + port layer |
| M5a (legacy) | `make` | Cooperative `tk_sched` shim only (no official kernel) |

```bash
make M5B=1 TKERNEL2_ROOT=/path/to/tkernel_2   # if not ../tkernel_2
make M5B=1 debug                             # QEMU waits for GDB
```

---

## Milestones

| ID | Status | Notes |
|----|--------|-------|
| M0–M4 | Done | QEMU bring-up, MMU, context switch |
| **M5b** | **Done** | Official `tkernel_2`, `tk_cre_tsk` / mutex / `tk_ext_tsk` |
| M6 | Planned | Raspberry Pi 4 + DTB |
| M7 | Planned | Pi 5, GICv3 |

---

## What this repository contains

| Path | Role |
|------|------|
| `kernel/sysdepend/cpu/aarch64/` | CPU port (dispatch, MMU, exceptions) |
| `kernel/sysdepend/device/virt_a64/` | QEMU `virt` devices (UART, GICv2, timer) |
| `kernel/tk/port/` | M5b glue (`tk_port_*`, `config.h`, offset generation) |
| `kernel/tk/m5_tk_task.c` | Sample dual-task test |
| `tk2-aarch64-port-spec.md` | Design spec (Japanese) |

Upstream **`tkernel_2` is not vendored** — clone separately ([NOTICE](NOTICE)).

---

## Documentation

| Document | Language | Purpose |
|----------|----------|---------|
| [tk2-aarch64-port-spec.md](tk2-aarch64-port-spec.md) | Japanese | Full design spec, verification logs |
| [docs/BUILD.ja.md](docs/BUILD.ja.md) | Japanese | Build / troubleshooting |
| [docs/GITHUB.ja.md](docs/GITHUB.ja.md) | Japanese | First-time GitHub upload |
| [docs/RELEASE.md](docs/RELEASE.md) | English | Release notes (v0.1.0) |
| [docs/COPYRIGHT_AND_PUBLISHING.en.md](docs/COPYRIGHT_AND_PUBLISHING.en.md) | English | TRON Forum, publication levels |
| [docs/INTENT.ja-en.md](docs/INTENT.ja-en.md) | JA / EN | Research intent, non-military use |

---

## Development intent

**English:** Research and education. Not official TRON Forum support. Military or weapons-related use is **not welcomed**. Other peaceful use is welcome under [LICENSE](LICENSE) and [NOTICE](NOTICE).

**日本語:** 研究開発・教育目的の非公式移植です。軍事用途は望みません。詳細は [docs/INTENT.ja-en.md](docs/INTENT.ja-en.md)。

---

## Disclaimer

- Provided **without warranty**; bring-up quality only.
- Do **not** claim TRON Forum endorsement or Pi/Fugaku verification unless you publish reproducible logs (see spec §0.6–§0.7).
