# Copyright and publication guide (English)

**Port author:** Hideyuki Kishida ([kishida19002709@gmail.com](mailto:kishida19002709@gmail.com), GitHub [@HIDEYUKI-KISHIDA](https://github.com/HIDEYUKI-KISHIDA))  
**Legal files in this repository:** [LICENSE](../LICENSE) (MIT, port code), [NOTICE](../NOTICE) (T-Kernel 2.0 / T-License 2.2)

This document is an English summary of spec §0.6–§0.7. The normative design spec remains [tk2-aarch64-port-spec.md](../tk2-aarch64-port-spec.md) (Japanese).

**Development intent (bilingual):** [INTENT.ja-en.md](INTENT.ja-en.md)

---

## Using your name in copyright notices

| Material | Who holds copyright | What you may put |
|----------|-------------------|------------------|
| Code you wrote in this port (`mmu.c`, `virt_a64`, `tk_sched.c`, etc.) | **Hideyuki Kishida** | `Copyright (c) 2026 Hideyuki Kishida` — correct |
| Code from [tron-forum/tkernel_2](https://github.com/tron-forum/tkernel_2) | **TRON Forum / original authors** | Keep their notices; add yours only for **your changes** |
| The combined repository | **Both** | MIT (port) + T-License 2.2 (TK2) — see [NOTICE](../NOTICE) |

You must **not** claim copyright over all of T-Kernel 2.0. You **may** claim copyright over your AArch64 port and documentation.

---

## TRON Forum verification (2026-05)

### Official sources

| Item | URL / note |
|------|------------|
| Hub | https://tron-forum.github.io/ |
| Download index | https://www.tron.org/source-code-download/ |
| **T-Kernel 2.0 source** | https://github.com/tron-forum/tkernel_2 (release **v2.02.00** class) |
| Extensions | https://github.com/tron-forum/t2ex |
| License | **T-License 2.2** (`docs/TEF000-219-200401.pdf` in `tkernel_2`) |
| Contact | https://www.tron.org |

### What the official tree actually ships

| Item | Official value |
|------|----------------|
| Build target | **`TETYPE=tef`**, **`MACHINE=em1d` only** |
| CPU port | `kernel/sysdepend/cpu/em1d/` (**32-bit ARM**) |
| Board port | `kernel/sysdepend/device/tef_em1d/` |
| Kernel entry | `sysinit` → **`t_kernel_main()`** |
| Create task (kernel) | **`_tk_cre_tsk()`** |
| Create task (user) | SVC stubs in `lib/libsvc` |

There is **no official AArch64 / ARMv8 BSP** in `tkernel_2` (search for `aarch64` in the upstream tree: no matches as of 2026-05).

### μT-Kernel 3.0 (do not confuse with TK2)

| | T-Kernel 2.0 | μT-Kernel 3.0 |
|--|--------------|----------------|
| Repository | `tkernel_2` | `mtkernel_3` |
| Standard | T-Kernel 2.0 | IEEE 2050-2018 |
| Role in **this** project | **Upstream for policy B** | **Different product** — not a substitute for this AArch64 TK2 port |

For articles mentioning **Fugaku (A64FX)** or generic AArch64: state clearly that this is a **community TK2 port**, not TRON Forum official support.

---

## When to publish (P0–P3)

Generic levels; milestone names match this project (M0–M7) but apply to other RTOS ports too.

| Level | Suggested milestone | Safe to claim | Avoid claiming |
|-------|---------------------|---------------|----------------|
| **P0** — tech notes | ~M2 | Goals, non-goals, QEMU command, known failures | “Official support”, “verified on hardware” |
| **P1** — reproducible repo | **M4 done** | `make run`, logs, spec, licenses, “unofficial port” | “Full TK2 compatibility”, “SMP supported” |
| **P2** — TK2 credibility | **M5b done** | `tkernel_2` linked, `t_kernel_main`, `tk_cre_tsk` on official kernel path | “Full userland”, “Pi verified” |
| **P3** — hardware / ecosystem | **M6+** | Board-specific logs, steps, limitations | “Works on X” without evidence |

### Checklists

**P1 (minimum open-source release)**

- [ ] Others can reproduce the same console log with `make run`
- [ ] [T-License 2.2](../NOTICE) + your license (MIT) are clearly separated
- [ ] One paragraph: unofficial AArch64 port, not TRON Forum BSP
- [ ] No secrets, third-party binaries without license, or personal paths in the tree

**P2 (credible “TK2 on AArch64”)**

- [ ] Build links against official `tkernel_2` via `TKERNEL2_ROOT` (M5b)
- [ ] `tk_cre_tsk` / `tk_sta_tsk` work through the official kernel path
- [ ] Spec revision history matches the code

**P3 (boards, Fugaku, Pi, etc.)**

- [ ] Only claim what you have logs and steps for
- [ ] Link official SoC / system documentation
- [ ] List out-of-scope items (SMP, production EL0, full drivers)

### Recommendation for this project (2026-05-16)

| Level | Status |
|-------|--------|
| P1 | **Reached** (M0–M4 verified) |
| P2 | **Reached** (M5b: `tkernel_2` linked, dual-task test on QEMU) |
| P3 | **Not yet** (M6 Pi 4 onward) |

- **Publish now:** **P2** — this repository + spec §13.6 + [LICENSE](../LICENSE) / [NOTICE](../NOTICE).  
- **Do not claim:** Pi hardware verified, full userland, SMP, or official TRON Forum BSP.  
- **Fugaku / Pi / Pixel stories:** wait for **P3** with real logs.

---

## Full name in public (privacy)

Using **Hideyuki Kishida** in [LICENSE](../LICENSE) and [README](../README.md) is normal for open-source authorship and is **not legally “dangerous”** by itself.

Practical privacy notes:

- Roman name alone is slightly less identifying than roman + kanji in the same prominent line.
- For papers or conferences, full roman name is usual; GitHub can stay roman-only (as in this repository).
- Do not imply employer endorsement unless your organization allows it.

---

*English summary for publication. Not legal advice.*
