# Release notes

## v0.2.2-rpi5-handoff — 2026-05-17

### For Raspberry Pi 5 owners

- **[docs/PI5-USER.ja.md](PI5-USER.ja.md)** — step-by-step SD + serial guide (Japanese).
- **[docs/PI5-USER.en.md](PI5-USER.en.md)** — same guide (English).
- Release asset: `tk2-rpi5-handoff-YYYYMMDD.tar.gz` (`make M5B=1 BOARD=rpi5 handoff-rpi5`).
  - Includes `kernel8.img`, `config-rpi5-append.txt`, `README-Pi5.ja.md`, `README-Pi5.en.md`, `SHA256SUMS`.

### Still not verified by maintainer

- Pi 5 real hardware boot (community testing welcome via Issues).

### Verified (unchanged)

- QEMU `virt` M5b (`make M5B=1 run`).

## v0.2.1-docs — 2026-05-17

### Documentation

- [docs/STATUS.ja.md](STATUS.ja.md): verification matrix (QEMU verified; Pi 4/5 build-only).
- [docs/PI5.ja.md](PI5.ja.md): clarified **maintainer has no Pi 5**; community hardware guide.
- [docs/PI4.ja.md](PI4.ja.md): Pi 4 build notes (unverified).
- README / BUILD.ja.md: do not imply Pi hardware testing.

### Verified (unchanged)

- QEMU `virt` M5b only (`make M5B=1 run`).

## v0.2.0-m7-preview — 2026-05-17

**Pi 5: build verified, hardware not verified (maintainer has no Pi 5).**

### Added

- `BOARD=rpi5`: BCM2712 addresses, RP1 UART `0x1c00030000`, GIC-400, `build/kernel8.img`.
- [docs/config-rpi5.txt](config-rpi5.txt), [docs/PI5.ja.md](PI5.ja.md).

### Not verified

- Raspberry Pi 5 (or Pi 4) real hardware boot.

## v0.2.0-m6-preview — 2026-05-17

**Publication level:** still P2 on QEMU `virt`; M6 scaffolding only.

### Added

- `BOARD=virt|rpi4` in Makefile (default `virt`).
- `kernel/sysdepend/device/common/` — board-neutral UART/GIC/timer/IRQ.
- `kernel/sysdepend/device/rpi4/` — Pi 4 addresses, MMU layout, `fdt_stub.c`.
- `Kernel-rpi4.ld` (load `0x80000`), `make image`, `make run-rpi4` (QEMU `raspi4b`).
- `DEBUG_TICK=1` to re-enable 1 Hz `tick` console spam (off by default).

### Not verified yet

- Real Raspberry Pi 4 hardware (UART/GPIO/clock may need firmware-specific setup).
- Full DTB parse (stub only).

## v0.1.0 — 2026-05-16

**Publication level:** P2 (official `tkernel_2` linked on QEMU `virt`; not hardware-verified).

### Included

- M0–M4: QEMU `virt` bring-up, GICv2, timer, MMU identity map, cooperative context switch (M5a path).
- **M5b:** Links [tron-forum/tkernel_2](https://github.com/tron-forum/tkernel_2) with AArch64 port layer.
- Sample test: two tasks, mutex, `tk_rot_rdq`, `tk_ext_tsk` (`kernel/tk/m5_tk_task.c`).
- Auto-generated `offset.h` (`TCB_tskctxb=272`).
- Design spec: `tk2-aarch64-port-spec.md` (Japanese).

### Verified on

- WSL2 / Ubuntu, `aarch64-linux-gnu-gcc` 13.x, QEMU 8.x
- Command: `make M5B=1 TKERNEL2_ROOT=../tkernel_2 run`

### Not included (out of scope)

- Raspberry Pi 4/5 (M6/M7)
- SMP, full EL0 user tasks, device drivers beyond QEMU `virt`
- B-Free userland or vendored `tkernel_2` tree

### Known limitations

- HLNG tasks use cooperative `ret`-based dispatch (not full `eret` user model).
- Debug ring (`m5b_trace`) remains in kernel; disable for production experiments.
- `TKERNEL2_ROOT` must point to a separate `tkernel_2` clone.

### Credits

Port code: Hideyuki Kishida ([kishida19002709@gmail.com](mailto:kishida19002709@gmail.com), https://github.com/HIDEYUKI-KISHIDA) (MIT). T-Kernel 2.0: TRON Forum (T-License 2.2). External review during bring-up informed dispatch/`tk_ext_tsk` fixes (documented in spec §0.7.5).
