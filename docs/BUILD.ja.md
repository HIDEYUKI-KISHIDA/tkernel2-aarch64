# ビルド手順（M5b）

## 必要環境

| 項目 | 推奨 |
|------|------|
| OS | Ubuntu 22.04+ / WSL2 |
| コンパイラ | `aarch64-linux-gnu-gcc`（apt） |
| QEMU | `qemu-system-aarch64`（`qemu-system-arm` パッケージ） |
| 上流 | [tron-forum/tkernel_2](https://github.com/tron-forum/tkernel_2) を別 clone |

```bash
sudo apt update
sudo apt install -y gcc-aarch64-linux-gnu binutils-aarch64-linux-gnu qemu-system-arm git
```

## ディレクトリ例

```
work/
  tk2-aarch64/          ← 本リポジトリ
  tkernel_2/            ← 公式カーネル（必須）
```

## ビルド

```bash
cd tk2-aarch64
make clean
make M5B=1 TKERNEL2_ROOT=../tkernel_2
make M5B=1 run
```

`TKERNEL2_ROOT` の既定は `../tkernel_2`（兄弟ディレクトリ）。別の場所に clone した場合は必ず指定してください。

## 成功時の UART（抜粋）

```
ABABABABAB
[task_a] done
[task_b] start
...
[task_b] done
[M5] COMPLETE (returned to idle)
[M5b] init_task done
[M5b] kernel idle (no runnable tasks)
```

全文は [tk2-aarch64-port-spec.md](../tk2-aarch64-port-spec.md) §13.6。

## よくある問題

| 現象 | 対処 |
|------|------|
| `machine.h` not found | `TKERNEL2_ROOT` が正しいか確認 |
| `Clock skew detected` | `/mnt/c` 上のビルドで出ることがある。`~/tk2-aarch64` にコピーして再ビルド |
| QEMU が止まらない | `Ctrl+A` → `X` |
| 古い ELF | `make clean && make M5B=1` |

## デバッグ

```bash
make M5B=1 debug
# 別端末
aarch64-linux-gnu-gdb build/tk2_aarch64.elf
(gdb) target remote :1234
```
