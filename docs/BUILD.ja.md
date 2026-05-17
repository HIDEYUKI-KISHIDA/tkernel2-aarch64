# ビルド手順（M5b）

**検証済み**: QEMU `virt`（`make M5B=1 run`）のみ。Pi 実機は [STATUS.ja.md](STATUS.ja.md) 参照。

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
Desktop/
  tk2-aarch64/          ← 本リポジトリ
  tkernel_2/            ← 公式カーネル（必須・兄弟に clone）
```

`~/tk2-aarch64` にコピーしていない場合は、**今いるディレクトリのまま**で構いません。

```bash
cd /mnt/c/Users/h_kis/Desktop/tk2-aarch64   # そのままで OK
```

B-Free に同梱の `tkernel_2-master` だけある場合:

```bash
make M5B=1 TKERNEL2_ROOT=../B-Free-master/archive/tkernel_2-master
```

（Makefile がそのパスを自動検出することもあります。）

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
| `basic.h: No such file` / `machine.h` not found | 公式 `tkernel_2` 未 clone。`make clone-tkernel2` または `TKERNEL2_ROOT=...` を指定 |
| `cd ~/tk2-aarch64` で No such file | ホームにコピーしていないだけ。Desktop のパスで作業してよい |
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

---

## ボード別ビルド（Pi 実機なしでも可）

| `BOARD` | 用途 | 実行確認（本プロジェクト） |
|---------|------|---------------------------|
| `virt`（既定） | QEMU | **○** `make M5B=1 run` |
| `rpi4` | Pi 4 向け `image` | ビルドのみ |
| `rpi5` | Pi 5 向け `kernel8.img` | ビルドのみ（メンテナは Pi 5 非所持） |

```bash
# Pi 5: イメージ + 受け渡し ZIP（実機・SD 不要）
export TKERNEL2_ROOT=../B-Free-master/archive/tkernel_2-master
make M5B=1 BOARD=rpi5 handoff-rpi5
# → build/tk2-rpi5-handoff-YYYYMMDD.tar.gz を Pi 所有者へ渡す
```

- Pi 4: [PI4.ja.md](PI4.ja.md)
- Pi 5 実機: [PI5-USER.ja.md](PI5-USER.ja.md) / 開発: [PI5.ja.md](PI5.ja.md) / ZIP 作成: [HANDOFF-rpi5.ja.md](HANDOFF-rpi5.ja.md)

### `make clone-tkernel2`

`../tkernel_2` が無いとき:

```bash
make clone-tkernel2
make M5B=1 run
```
