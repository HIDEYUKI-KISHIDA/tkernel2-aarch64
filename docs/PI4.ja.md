# Raspberry Pi 4 向けメモ（M6 プレビュー・未実機）

**対象**: Raspberry Pi 4 Model B（BCM2711）  
**検証**: **実機・QEMU とも未確認**（ビルドのみ）

## ビルド

```bash
export TKERNEL2_ROOT=../B-Free-master/archive/tkernel_2-master   # 例

make clean
make M5B=1 BOARD=rpi4 TKERNEL2_ROOT="$TKERNEL2_ROOT"
make M5B=1 BOARD=rpi4 image    # → build/tk2_aarch64.img
```

## QEMU（実験）

```bash
make M5B=1 BOARD=rpi4 run-rpi4
```

`raspi4b` マシンは Pi 4 近似ですが、**本プロジェクトではログ未掲載**です。

## 実機（未検証・参考）

1. `build/tk2_aarch64.img` を boot パーティションに `kernel8.img` として配置
2. `config.txt` に `arm_64bit=1`、`enable_uart=1`、`kernel=kernel8.img`
3. GPIO UART 115200 8N1（PL011 @ `0xFE201000`）

成功ログが取れたら [STATUS.ja.md](STATUS.ja.md) の表更新を PR で歓迎します。

## アドレス（実装）

| 機能 | 物理アドレス |
|------|----------------|
| PL011 | `0xFE201000` |
| GIC-400 Distributor | `0xFF841000` |
| GIC-400 CPU IF | `0xFF842000` |
| ロード | `0x80000` |

詳細は `kernel/sysdepend/device/rpi4/board_hw.h`。
