# Release notes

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
