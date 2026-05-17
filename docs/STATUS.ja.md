# 検証状況とドキュメント案内

本リポジトリで **実際に再現確認できているもの** と **ソースのみ（未実機）** を分けます。

## 検証マトリクス

| 対象 | ビルド | 実行確認 | 確認者・環境 |
|------|--------|----------|----------------|
| **QEMU `virt` + M5b** | ○ | **○** | WSL2/Ubuntu、`make M5B=1 run`（§13.6 ログ） |
| **QEMU `virt` + M5a** | ○ | ○（旧経路） | 同上（協調 `tk_sched`） |
| **Pi 4 実機** | ○ (`BOARD=rpi4`) | **未** | — |
| **Pi 4 QEMU `raspi4b`** | ○ | **未** | `make run-rpi4`（実験的） |
| **Pi 5 実機** | ○ (`BOARD=rpi5`) | **未** | **メンテナは Pi 5 非所持**（下記） |
| **Pi 5 QEMU** | — | **未対応** | エミュレータ未整備 |

**公開レベル（仕様書 §0.7）**: 現状は **P2**（QEMU + 公式 `tkernel_2`）。Pi 実機は **P3 未到達**。

## メンテナについて（Pi 5）

- 作者は **Raspberry Pi 5 実機を所持していません**。
- `BOARD=rpi5` は Linux DT（`bcm2712.dtsi`）とコミュニティ bare-metal 情報に基づく **ソフトウェア先行実装** です。
- `build/kernel8.img` は **リンク成功まで確認**（WSL ビルドログ）ですが、**実機起動ログは未掲載**です。
- Pi 5 で動作した方は [Issue](https://github.com/HIDEYUKI-KISHIDA/tkernel2-aarch64/issues) または PR でログ・`config.txt` を共有いただけると助かります。

## シリアルに `E` だけ暴走する場合

EL1 同期例外の入口が **QEMU 用 UART `0x09000000` 直書き** だと、Pi 等で MMIO 誤アクセス → 再例外の無限ループ（`EEEE...`）になります。`exception.S` はボード別 `uart_putc('E')` に修正済み。**再ビルド**後は `!!! KERNEL PANIC !!!` と EC/ELR/FAR が出る想定です。

## ドキュメント一覧

| ファイル | 内容 |
|----------|------|
| [../README.md](../README.md) | 概要・クイックスタート（**virt 推奨**） |
| [BUILD.ja.md](BUILD.ja.md) | ビルド・`TKERNEL2_ROOT`・トラブルシュート |
| [PI5.ja.md](PI5.ja.md) | Pi 5 向け SD 手順（**コミュニティ検証用**） |
| [PI5-USER.ja.md](PI5-USER.ja.md) | **Pi 5 実機向け使い方**（Release 同梱 README） |
| [HANDOFF-rpi5.ja.md](HANDOFF-rpi5.ja.md) | **実機なし** → ZIP 作成・受け渡し |
| [PI4.ja.md](PI4.ja.md) | Pi 4 向けメモ（未実機） |
| [config-rpi5.txt](config-rpi5.txt) | `config.txt` 追記例 |
| [../tk2-aarch64-port-spec.md](../tk2-aarch64-port-spec.md) | 設計仕様・QEMU 検証ログ（正本） |
| [RELEASE.md](RELEASE.md) | リリースノート（英語） |
| [GITHUB.ja.md](GITHUB.ja.md) | GitHub 初回公開 |
| [INTENT.ja-en.md](INTENT.ja-en.md) | 研究目的・非軍事 |

## 推奨ワークフロー（Pi を持っていない場合）

1. **必ず** QEMU で M5b を通す: `make M5B=1 run`
2. Pi 5 向けは **ビルド + 受け渡し ZIP**: `make M5B=1 BOARD=rpi5 handoff-rpi5` → `build/tk2-rpi5-handoff-*.tar.gz`
3. 実機検証は Pi 所有者に ZIP を渡す（手順: [HANDOFF-rpi5.ja.md](HANDOFF-rpi5.ja.md)）。SD コピーは **相手の PC** で実施

## 表記ルール（README・記事用）

| 書いてよい | 書かない |
|------------|----------|
| 「QEMU virt で M5b 検証済」 | 「Pi 5 で動作確認済」 |
| 「Pi 5 向けビルド（未実機）」 | 「最新ラズパイ対応済」 |
| 「`kernel8.img` ビルド可能」 | 「TRON Forum 公式 BSP」 |
