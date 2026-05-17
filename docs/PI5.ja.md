# Raspberry Pi 5 向け手順（M7 プレビュー・未実機）

> **Pi 5 実機の方:** 使い方は **[PI5-USER.ja.md](PI5-USER.ja.md)**（Release ZIP 向け・手順詳細）を先に読んでください。  
> 本文は **開発者向け**（ビルド・アドレス表）です。

> **重要**
>
> - 本プロジェクトのメンテナは **Raspberry Pi 5 実機を所持していません**。
> - 実機起動は **未検証** です。
> - 作者環境で確認しているのは **`make M5B=1 BOARD=rpi5 image` によるビルド成功** のみです。
> - 検証状況の一覧: [STATUS.ja.md](STATUS.ja.md)

**対象 SoC**: BCM2712（Pi 5 Model B 想定）  
**前提**: [QEMU `virt` で M5b](BUILD.ja.md) が通っていること

---

## 1. ビルド（Pi 5 不要）

WSL / Linux のみで可能です。

```bash
cd tk2-aarch64

export TKERNEL2_ROOT=../B-Free-master/archive/tkernel_2-master
# または: export TKERNEL2_ROOT=../tkernel_2

make clean
make M5B=1 BOARD=rpi5 TKERNEL2_ROOT="$TKERNEL2_ROOT"
make M5B=1 BOARD=rpi5 image
```

| 成果物 | 説明 |
|--------|------|
| `build/tk2_aarch64.elf` | デバッグ用 ELF |
| `build/kernel8.img` | Pi ファームウェア向けバイナリ（**実機未確認**） |

`Clock skew detected` は `/mnt/c` ビルド時に出ることがあります。気になる場合は `~/tk2-aarch64` にコピーして再ビルドしてください。

---

## 2. 実機所有者向け: SD カード

**Pi 5 実機がある場合のみ** 以下を実施してください。結果は Issue / PR で共有いただけるとプロジェクトに反映できます。

1. FAT32 **boot** パーティションに `build/kernel8.img` を `kernel8.img` としてコピー
2. [config-rpi5.txt](config-rpi5.txt) を `config.txt` に追記（**`enable_rp1_uart=1` 必須**）
3. GPIO 40pin UART を 3.3V・115200 8N1 でホストに接続
4. 電源 ON → シリアルログを保存

### 期待ログ（未実機のため目標値）

```
tk2-aarch64 (Raspberry Pi 5 / BCM2712)
[board_init] UART OK (RP1 PL011)
[board_init] GIC-400 OK
[board_init] MMU OK
...
ABABABABAB
[M5b] kernel idle (no runnable tasks)
```

---

## 3. 実装メモ（DT 由来）

| 機能 | 物理アドレス |
|------|----------------|
| RP1 PL011（40pin シリアル） | `0x1c00030000` |
| GIC-400 Distributor | `0x107fff9000` |
| GIC-400 CPU interface | `0x107fffa000` |
| Arch timer PPI | 30 |
| カーネルロード | `0x80000` |

Pi 5 の割込みは Linux DT 上 **GIC-400（`arm,gic-400`）** です。仕様書の「GICv3」表記は Pi 5 では **GIC-400** と読み替えてください。

ソース: `kernel/sysdepend/device/rpi5/board_hw.h`

---

## 4. トラブルシュート（実機）

| 現象 | 確認 |
|------|------|
| `EEEE...` だけ流れる | 旧 `exception.S` が QEMU UART 直書き → **再ビルド**（`el1_sync_early_mark` 修正後）。続く `KERNEL PANIC` の EC/ELR を確認 |
| シリアル無出力 | `enable_rp1_uart=1`、`kernel=kernel8.img` |
| 起動しない | `arm_64bit=1`、64bit 用 `kernel8.img` |
| ビルドで `basic.h` エラー | [BUILD.ja.md](BUILD.ja.md) の `TKERNEL2_ROOT` |
| QEMU で Pi 5 | **未対応** — 検証は [QEMU virt](../README.md) を使用 |

---

## 5. Pi 4 との違い

| | Pi 4 (`BOARD=rpi4`) | Pi 5 (`BOARD=rpi5`) |
|--|---------------------|---------------------|
| UART | SoC `0xFE201000` | RP1 `0x1c00030000` |
| GIC | `0xFF841000` | `0x107fff9000` |
| 手順 | [PI4.ja.md](PI4.ja.md) | 本書 |

---

## 6. Pi 5 を持っていない場合

**問題ありません。** 開発の主線は QEMU です。

```bash
make M5B=1 TKERNEL2_ROOT="$TKERNEL2_ROOT" run
make M5B=1 BOARD=rpi5 handoff-rpi5   # ZIP を Pi 実機所有者へ渡す
```

手順・理論的根拠: [HANDOFF-rpi5.ja.md](HANDOFF-rpi5.ja.md)  
（`<BOOTドライブ>` のようなプレースホルダは使わず、ZIP 受け取り側が SD の boot を開く）
