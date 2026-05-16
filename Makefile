# Makefile — TK2 AArch64 移植 (M0〜M5: QEMU virt)
#
# M5a (default): cooperative tk_sched + tk_cre_tsk shim
# M5b: link official tkernel_2 — make M5B=1
#   make M5B=1 TKERNEL2_ROOT=/path/to/tkernel_2-master
#
# 使い方:
#   make         # ビルド (M1)
#   make run     # QEMU 起動
#   make debug   # QEMU + GDB 待機
#   make clean
#
# 必要ツール（いずれか）:
#   aarch64-none-elf-gcc  — ARM GNU Toolchain（推奨・ベアメタル向け）
#   aarch64-linux-gnu-gcc — Ubuntu: sudo apt install gcc-aarch64-linux-gnu binutils-aarch64-linux-gnu
#   qemu-system-aarch64   — Ubuntu: sudo apt install qemu-system-arm
#
# ツールチェーン変更: make CROSS=aarch64-linux-gnu-

# 優先: none-elf → linux-gnu（apt で入る方）
CROSS ?= aarch64-none-elf-
ifeq ($(shell command -v $(CROSS)gcc 2>/dev/null),)
  ifneq ($(shell command -v aarch64-linux-gnu-gcc 2>/dev/null),)
    CROSS := aarch64-linux-gnu-
  endif
endif

CC       := $(CROSS)gcc
AS       := $(CROSS)gcc     # .S も gcc でプリプロセッサ通す
LD       := $(CROSS)ld
OBJCOPY  := $(CROSS)objcopy
GDB      := $(CROSS)gdb

TARGET   := build/tk2_aarch64.elf

M5B ?= 0
ifeq ($(M5B),1)
OFFSET_H := kernel/sysdepend/cpu/aarch64/offset.h
endif
# Default: sibling clone of https://github.com/tron-forum/tkernel_2
# Override: make M5B=1 TKERNEL2_ROOT=/path/to/tkernel_2
TKERNEL2_ROOT ?= ../tkernel_2
TK_SRC_DIR := $(TKERNEL2_ROOT)/kernel/tkernel/src

# ---- ソースファイル (M5a) ----
SRCS_S_M5A := \
    kernel/sysdepend/aarch64/reset.S \
    kernel/sysdepend/cpu/aarch64/exception.S \
    kernel/sysdepend/cpu/aarch64/cpu_support.S \
    kernel/sysdepend/cpu/aarch64/mmu_enable.S

SRCS_C_M5A := \
    kernel/tk/knl_main.c \
    kernel/tk/tk_sched.c \
    kernel/tk/m5_tk_task.c \
    kernel/sysdepend/cpu/aarch64/cpu_init.c \
    kernel/sysdepend/cpu/aarch64/mmu.c \
    kernel/sysdepend/cpu/aarch64/kernel_exception.c \
    kernel/sysdepend/cpu/aarch64/kernel_syscall.c \
    kernel/sysdepend/device/virt_a64/uart_pl011.c \
    kernel/sysdepend/device/virt_a64/gic_v2.c \
    kernel/sysdepend/device/virt_a64/timer.c \
    kernel/sysdepend/device/virt_a64/irq_handler.c \
    kernel/sysdepend/device/virt_a64/devinit.c

# ---- M5b: official tkernel_2 + AArch64 sysdepend ----
TKERNEL_C := \
    tkstart.c timer.c wait.c task.c klock.c task_manage.c task_sync.c \
    mutex.c subsystem.c objname.c misc_calls.c version.c

SRCS_S_M5B := \
    kernel/sysdepend/aarch64/reset.S \
    kernel/sysdepend/cpu/aarch64/exception.S \
    kernel/sysdepend/cpu/aarch64/cpu_support_tk.S \
    kernel/sysdepend/cpu/aarch64/mmu_enable.S

SRCS_C_M5B := \
    kernel/tk/knl_main.c \
    kernel/tk/m5_tk_task.c \
    kernel/sysdepend/cpu/aarch64/cpu_init.c \
    kernel/sysdepend/cpu/aarch64/mmu.c \
    kernel/sysdepend/cpu/aarch64/kernel_exception.c \
    kernel/sysdepend/cpu/aarch64/kernel_syscall.c \
    kernel/sysdepend/cpu/aarch64/cache.c \
    kernel/sysdepend/cpu/aarch64/chkplv.c \
    kernel/sysdepend/cpu/aarch64/cpu_calls_port.c \
    kernel/sysdepend/cpu/aarch64/cpu_dispatch_hook.c \
    kernel/sysdepend/cpu/aarch64/m5b_trace.c \
    kernel/sysdepend/device/virt_a64/uart_pl011.c \
    kernel/sysdepend/device/virt_a64/gic_v2.c \
    kernel/sysdepend/device/virt_a64/timer.c \
    kernel/sysdepend/device/virt_a64/virt_tk_timer.c \
    kernel/sysdepend/device/virt_a64/irq_handler.c \
    kernel/sysdepend/device/virt_a64/devinit.c \
    kernel/sysdepend/device/tef_virt_a64/tkdev_init.c \
    kernel/sysdepend/device/tef_virt_a64/patch.c \
    kernel/sysdepend/device/tef_virt_a64/power.c \
    kernel/tk/port/tk_port_boot.c \
    kernel/tk/port/tk_port_sysconf.c \
    kernel/tk/port/tk_port_mem.c \
    kernel/tk/port/tk_port_tm.c \
    kernel/tk/port/tk_port_scinfo.c \
    kernel/tk/port/tk_port_api.c \
    kernel/tk/port/tk_port_stub.c \
    kernel/tk/port/tk_port_diag.c \
    kernel/tk/port/tk_port_kernel.c \
    kernel/tk/port/offset_check.c

LIBSYS_C := bitset.c bitclr.c bittest.c bitsearch0.c bitsearch1.c

TKERNEL_OBJS := $(addprefix build/tk/,$(TKERNEL_C:.c=.o)) \
                build/lib/libstr_string.o \
                $(addprefix build/libsys/,$(LIBSYS_C:.c=.o))

ifeq ($(M5B),1)
  SRCS_S := $(SRCS_S_M5B)
  SRCS_C := $(SRCS_C_M5B)
  OBJS := $(patsubst %.S, build/%.o, $(SRCS_S)) \
          $(patsubst %.c, build/%.o, $(SRCS_C)) \
          $(TKERNEL_OBJS)
else
  SRCS_S := $(SRCS_S_M5A)
  SRCS_C := $(SRCS_C_M5A)
  OBJS := $(patsubst %.S, build/%.o, $(SRCS_S)) \
          $(patsubst %.c, build/%.o, $(SRCS_C))
endif

# ---- コンパイルフラグ ----
CFLAGS := \
    -ffreestanding \
    -fno-stack-protector \
    -fno-pic \
    -mgeneral-regs-only \
    -Wall \
    -Wextra \
    -O1 \
    -g \
    -I include \
    -I kernel/sysdepend/cpu/aarch64 \
    -I kernel/sysdepend/device/virt_a64 \
    -I kernel/sysdepend/device/tef_virt_a64 \
    -I$(TKERNEL2_ROOT)/include \
    -I$(TK_SRC_DIR)

ifeq ($(M5B),1)
# Force port config.h before tk/src/config.h ("config.h" resolves in the .c file dir first)
CFLAGS := -I kernel/tk/port $(CFLAGS)
CFLAGS += -include kernel/tk/port/config.h
CFLAGS += -DM5B_TKERNEL -D_TEF_VIRT_A64_ -DTEF_VIRT_A64=1
endif

# アセンブラフラグ (.S は gcc 経由でプリプロセッサを通す)
AFLAGS := $(CFLAGS)
ifeq ($(M5B),1)
AFLAGS += -include kernel/sysdepend/cpu/aarch64/offset.h
endif

LDFLAGS := -T kernel/sysdepend/aarch64/Kernel.ld \
           -nostdlib \
           --no-warn-rwx-segments

# ---- ルール ----
.PHONY: all run debug clean check-deps

ifeq ($(M5B),1)
all: check-deps $(OFFSET_H) $(TARGET)
else
all: check-deps $(TARGET)
endif

check-deps:
ifeq ($(M5B),1)
	@test -f "$(TKERNEL2_ROOT)/include/machine.h" || { \
	  echo "ERROR: TKERNEL2_ROOT invalid (machine.h missing): $(TKERNEL2_ROOT)"; \
	  echo "  Clone: git clone https://github.com/tron-forum/tkernel_2.git ../tkernel_2"; \
	  echo "  Example: make M5B=1 TKERNEL2_ROOT=../tkernel_2"; \
	  exit 1; \
	}
endif
	@command -v $(CC) >/dev/null 2>&1 || { \
	  echo "ERROR: $(CC) not found."; \
	  echo "  WSL/Ubuntu: sudo apt update && sudo apt install -y gcc-aarch64-linux-gnu binutils-aarch64-linux-gnu qemu-system-arm"; \
	  echo "  Or install ARM GNU Toolchain (aarch64-none-elf-) and add to PATH."; \
	  echo "  Then: make   (auto-uses aarch64-linux-gnu- if none-elf is missing)"; \
	  exit 127; \
	}
	@command -v qemu-system-aarch64 >/dev/null 2>&1 || { \
	  echo "WARN: qemu-system-aarch64 not found (make run will fail). apt install qemu-system-arm"; \
	}
	@echo "Toolchain: $(CROSS)  CC=$$($(CC) --version | head -1)"
	@echo "Build mode: M5B=$(M5B)  TKERNEL2_ROOT=$(TKERNEL2_ROOT)"

ifeq ($(M5B),1)
build/offset_vals.s: kernel/tk/port/offset_vals.c | build_dirs
	$(CC) $(CFLAGS) -std=gnu11 -S -o $@ $<

# offset.h: read .xword/.quad initializer (nm address != offsetof value)
$(OFFSET_H): build/offset_vals.s
	@set -e; \
	off_dec() { \
	  v=$$(awk -v sym="off_export_$$1" ' \
	    $$0 ~ ("^[[:space:]]*" sym "[[:space:]]*:") { \
	      while (getline > 0) { \
	        if ($$1 == ".xword" || $$1 == ".quad" || $$1 == ".dword") { print $$2; exit } \
	        if ($$0 ~ /^[^ \t#\.]/) exit \
	      } \
	    }' build/offset_vals.s); \
	  test -n "$$v" || { echo "ERROR: offset.h: missing off_export_$$1 in offset_vals.s"; exit 1; }; \
	  echo "$$v"; \
	}; \
	tskid=$$(off_dec tskid); tskatr=$$(off_dec tskatr); state=$$(off_dec state); \
	reqdct=$$(off_dec reqdct); tskctxb=$$(off_dec tskctxb); \
	ctx_uatb=$$(off_dec CTXB_uatb); ctx_lsid=$$(off_dec CTXB_lsid); \
	ctx_svc_ssp=$$(off_dec CTXB_svc_ssp); \
	{ \
	  echo "/* AUTO-GENERATED from offset_vals.s ($(CROSS)gcc) - do not edit */"; \
	  echo "#ifndef _OFFSET_"; echo "#define _OFFSET_"; echo ""; \
	  echo "#define _ALIGN_CPU(x) (((x)+7)&0xFFFFFFFFFFFFFFF8ULL)"; echo ""; \
	  echo "#define TCB_tskid $$tskid"; \
	  echo "#define TCB_tskatr $$tskatr"; \
	  echo "#define TCB_state $$state"; \
	  echo "#define TCB_reqdct $$reqdct"; \
	  echo "#define TCB_tskctxb $$tskctxb"; \
	  echo "#define CTXB_ssp 0"; \
	  echo "#define CTXB_uatb $$ctx_uatb"; \
	  echo "#define CTXB_lsid $$ctx_lsid"; \
	  echo "#define CTXB_svc_ssp $$ctx_svc_ssp"; \
	  echo "#define TA_FPU 0"; echo ""; \
	  echo "#endif"; \
	} > $@.tmp; \
	mv -f $@.tmp $@; \
	echo "Generated $@ (TCB_tskctxb=$$tskctxb)"

build/kernel/sysdepend/cpu/aarch64/cpu_support_tk.o: kernel/sysdepend/cpu/aarch64/cpu_support_tk.S $(OFFSET_H) | build_dirs
	$(AS) $(AFLAGS) -c -o $@ $<

build/tk/%.o: $(TK_SRC_DIR)/%.c | build_dirs
	$(CC) $(CFLAGS) -std=gnu11 -c -o $@ $<
build/lib/libstr_string.o: $(TKERNEL2_ROOT)/lib/libstr/src/string.c | build_dirs
	$(CC) $(CFLAGS) -std=gnu11 -c -o $@ $<
build/libsys/%.o: $(TKERNEL2_ROOT)/lib/libsys/src/%.c | build_dirs
	$(CC) $(CFLAGS) -std=gnu11 -c -o $@ $<
endif

$(TARGET): $(OBJS) | build
ifeq ($(M5B),1)
$(TARGET): | $(OFFSET_H)
endif
	$(LD) $(LDFLAGS) -o $@ $(OBJS)
	@echo "Built: $@"
	@$(CROSS)size $@

build/%.o: %.S | build_dirs
	$(AS) $(AFLAGS) -c -o $@ $<

build/%.o: %.c | build_dirs
	$(CC) $(CFLAGS) -std=gnu11 -c -o $@ $<

# /mnt/c 上でタイムスタンプが狂うと再コンパイルされないことがある
build/kernel/sysdepend/cpu/aarch64/mmu.o: kernel/sysdepend/cpu/aarch64/mmu.c \
		kernel/sysdepend/cpu/aarch64/mmu.h
	$(CC) $(CFLAGS) -std=gnu11 -c -o $@ $<

build/kernel/sysdepend/cpu/aarch64/exception.o: kernel/sysdepend/cpu/aarch64/exception.S
	$(AS) $(AFLAGS) -c -o $@ $<

build_dirs:
	@mkdir -p $(sort $(dir $(OBJS)))

build:
	@mkdir -p build

# ---- QEMU 起動 ----
QEMU_FLAGS := \
    -machine virt,virtualization=off,gic-version=2 \
    -cpu cortex-a57 \
    -m 512M \
    -nographic \
    -kernel $(TARGET)

run: $(TARGET)
	qemu-system-aarch64 $(QEMU_FLAGS) $(QEMU_EXTRA)

# UART をファイルへ（panic 後の dispatch log を保存）
run-log: $(TARGET)
	qemu-system-aarch64 $(QEMU_FLAGS) $(QEMU_EXTRA) 2>&1 | tee build/qemu.log

# 例: make run QEMU_EXTRA='-d guest_errors,unimp'
QEMU_EXTRA ?=

debug: check-deps $(TARGET)
	qemu-system-aarch64 $(QEMU_FLAGS) -s -S &
	$(GDB) -ex "file $(TARGET)" \
	                     -ex "target remote :1234" \
	                     -ex "b _start" \
	                     -ex "continue"

clean:
	rm -rf build
