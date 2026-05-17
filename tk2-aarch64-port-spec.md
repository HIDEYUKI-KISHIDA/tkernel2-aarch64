# T-Kernel 2.0 AArch64 移植 設計仕様書

**版数**: 0.8.0（M5b 検証済・GitHub 公開向け整理）  
**日付**: 2026-05-16  
**実装ツリー（正本）**: 本リポジトリ `tk2-aarch64/`（GitHub 公開想定）  
**Port copyright (original files in this repo)**: Hideyuki Kishida（[kishida19002709@gmail.com](mailto:kishida19002709@gmail.com), GitHub [HIDEYUKI-KISHIDA](https://github.com/HIDEYUKI-KISHIDA)）— [LICENSE](LICENSE) (MIT), [NOTICE](NOTICE), [README.md](README.md), [docs/COPYRIGHT_AND_PUBLISHING.en.md](docs/COPYRIGHT_AND_PUBLISHING.en.md), [docs/INTENT.ja-en.md](docs/INTENT.ja-en.md)（研究開発目的・平和的非軍事利用の意向、和英）
**対象アーキテクチャ**: AArch64（ARMv8-A、LP64）  
**対象 OS**: T-Kernel 2.0（TK2）  
**想定ベース**: B-Free 派生（`bfree_x86_64` の `kernel/sysdepend/` 構成）または TRON Forum [`tron-forum/tkernel_2`](https://github.com/tron-forum/tkernel_2)

**実装ブランチ想定**: `bfree_aarch64`（本書の参照コードは §9 に集約）

> **v0.8.0 改訂概要**: **M5b QEMU 検証済**（§13.6）。**§0.7.5 移植レビュー知見**（外部レビュー整理）。調査用ディレクトリはリポジトリから削除。
>
> **v0.7.0 改訂概要**: **§0.6 TRON Forum 確認**（公式リポジトリ・ライセンス・AArch64 非同梱）。**§0.7 公開タイミング**ガイド。
>
> **v0.6.1 改訂概要**: **M4 MMU** を WSL+QEMU で検証済に更新（§13）。デバッグログ整理・リンカ `(NOLOAD)` 分離。
>
> **v0.6 改訂概要**: **M4 MMU** を追加（`mmu.c` / `mmu.h`、`mmu_enable.S`、identity 1GB block、§9.13）。`board_init` で **GIC の後・Timer の前**に有効化。
>
> **v0.5 改訂概要**: WSL + QEMU で **M1〜M3 実行確認**（§13）。ビルド手順・[B4][B5]・D15/D16。
>
> **v0.4 改訂概要**: v0.3 の致命バグ 3 件（VBAR・BSS・SCR_EL3）と懸念 4 件を修正（§11）。

---

## 0. 目標端末とスコープ

### 0.1 一次ターゲット（M0〜M7 の公式ルート）

| ID | 機種 / 環境 | SoC | マイルストーン |
|----|-------------|-----|----------------|
| T0 | **QEMU `virt`** | 仮想 `cortex-a57` | **M0〜M5**（必須） |
| T1 | **Raspberry Pi 4 Model B** | BCM2711（A72×4） | **M6** |
| T2 | **Raspberry Pi 5** | BCM2712（A76×4） | **M7**（GICv3） |

**ブート（T0/T1）**: U-Boot または QEMU 直接ロード → **`Image` + DTB**（Pi）／ELF エントリ `_start`（QEMU `-kernel`）。

**QEMU 起動コマンド（確定・M0〜M5）**:

```bash
# GICv2 固定（本仕様の初期実装は gic_v2.c のみ）
qemu-system-aarch64 -machine virt,virtualization=off,gic-version=2 \
  -cpu cortex-a57 -m 512M -nographic \
  -kernel build/tk2_aarch64.elf
# GDB: 上記に -s -S を付与
```

### 0.2 二次ターゲット

| 機種 | SoC | 条件 |
|------|-----|------|
| PinePhone | Allwinner A64 | **M6 完了後** |
| PinePhone Pro | RK3399S | GIC/電源/モデムが別途 |

### 0.3 初期スコープ外（製品機能）

次は **TK2 コア bring-up では実装しない**（仕様に含めない）。

- ディスプレイ・タッチ・カメラ・モデム・Wi‑Fi/BT ファームウェア連携
- Android アプリ互換・HAL
- SMP（**M8 以降**）

### 0.4 Google Pixel（研究ターゲット・別マイルストーン **PX**）

| 項目 | 内容 |
|------|------|
| 例 | Pixel 3a（SDM670）、4a 5G（SDM765G） |
| 本仕様 M0〜M6 | **対象外** |
| PX の目的 | **M1〜M4 相当**（EL1・tick・2 タスク・MMU）の検証のみ |
| 工数感 | Pi M6 完了者が初挑戦する場合 **約 2〜4×**（フルスマホ BSP 前提の 5〜10× 見積は過大） |
| 主な作業 | **boot.img パッキング**、**メモリマップ/DTB 解釈**、**ログ手段の確保**（コード量よりリサーチ） |

**外部レビューで正しい点（PX に効く）**

- ABL / **AVB** により、Pi のような裸 `Image` + `booti` だけでは足りないことが多い
- 起動は **EL2/EL3** 経由が多く、**EL1 降下 + タイマ権限**が Pi より調査増
- **DTB** は ABL が渡す（**x0**）か、自前マップを AOSP から抽出する必要がある

**レビューで正しい点（過剰評価の修正）**

- **UART ピンなし ≠ bring-up 不可能**（下記ログ手段）
- **ITS 不要**（タイマ + 少数 SPI のみなら GICv3 の Distributor/Redistributor 最小で可）
- 表示・タッチ・モデムは **PX でもスコープ外**なら論点にしない

**PX 用ログ手段（優先順）**

1. **QEMU / Pi で M5 まで完成**（本線）
2. PX: **`fastboot boot boot.img`** で RAM 上起動（フラッシュ不要の試行）
3. PX: **固定 RAM ログバッファ**（アドレスは機種ごとに AOSP `msm_shared` 等から抽出。仕様ではアドレスを固定しない）
4. PX: 既知 **フレームバッファ物理アドレス**への 1 ワード書き込み（点灯確認）
5. PX: USB シリアル（Qualcomm DM）は **ドライバ未実装なら後回し**

**PX 用 boot 形式（方針のみ・詳細は PX 別紙）**

```
boot.img = kernel(Image) + ramdisk(空でも可) + dtb
         + Android boot image header（mkbootimg / 同等ツール）
```

OEM 解除済みでも **署名検証方針は機種・ビルドで異なる**。PX 着手前に **当該 Pixel の fastboot 実機確認**を必須とする。

### 0.5 公式・商用代替

- GitHub **tkernel_2** に AArch64 完成 BSP は **同梱されていない**（詳細 §0.6）
- **μT-Kernel 3.0** は TRON Forum の現行公開系統だが **TK2 とは別 OS**（AArch64 完成 BSP も未確認）
- **OpenTK**（Cortex-A 向け商用）は自前移植の代替になり得る

### 0.6 TRON Forum 確認（2026-05）

本節は **TRON Forum 公式公開物**（Web・GitHub）と手元 `tkernel_2` ツリーの照合結果。他プロジェクトの AArch64 移植でも流用できる。

#### 0.6.1 公式ソースとライセンス

| 項目 | 内容 |
|------|------|
| ハブ | [tron-forum.github.io](https://tron-forum.github.io/) |
| ダウンロード一覧 | [tron.org/source-code-download](https://www.tron.org/source-code-download/) |
| **T-Kernel 2.0 正本** | [github.com/tron-forum/tkernel_2](https://github.com/tron-forum/tkernel_2)（公開版 **v2.02.00** 相当） |
| 拡張 | [github.com/tron-forum/t2ex](https://github.com/tron-forum/t2ex)（ネットワーク・ファイルシステム等） |
| ライセンス | **T-License 2.2**（リポジトリ内 `docs/TEF000-219-200401.pdf`） |
| 問い合わせ | [tron.org](https://www.tron.org) |

公開・再配布時は **T-License 2.2 の表示義務**に従い、「AArch64 移植は TRON Forum 公式 BSP ではない」旨を README 等で明示する。

#### 0.6.2 公式が同梱する CPU / BSP（TK2）

| 項目 | 公式値 |
|------|--------|
| ビルドターゲット | **`TETYPE=tef`**, **`MACHINE=em1d`** のみ（`etc/makerules`） |
| CPU `sysdepend` | `kernel/sysdepend/cpu/em1d/`（**ARM 32bit**） |
| 板 `sysdepend` | `kernel/sysdepend/device/tef_em1d/`（T-Engine EM1-D512 系） |
| カーネル入口 | `sysinit` → **`t_kernel_main()`**（`tkernel/src/tkstart.c`） |
| タスク生成（カーネル内） | **`_tk_cre_tsk()`**（`task_manage.c`） |
| タスク生成（ユーザ） | `lib/libsvc` の SVC スタブ（`sysdepend/em1d/*.S`） |

**`aarch64` / `AArch64` / `ARMv8` の公式 BSP・`sysdepend` は存在しない**（2026-05 時点の `tkernel_2` 全文検索でも 0 件）。

#### 0.6.3 μT-Kernel 3.0 との関係（混同防止）

| | T-Kernel 2.0 | μT-Kernel 3.0 |
|--|--------------|----------------|
| リポジトリ | `tkernel_2` | `mtkernel_3` |
| 規格 | T-Kernel 2.0 仕様 | **IEEE 2050-2018** |
| 用途 | 組込み高性能 RTOS（従来 TK 系） | IoT エッジ・小規模組込み |
| 公式 CPU 例 | em1d（ARM32） | Cortex-M3/M4、**Cortex-A9（32bit）**、RX 等 |
| 本移植との関係 | **正本・API 互換の対象** | **別プロダクト**（Pi/AArch64 本線の代替にはならない） |

富岳 **A64FX（ARMv8.2-A + SVE）** や **AArch64 汎用**は、TRON Forum 公式のサポート一覧には **載っていない**。記事・README では「**コミュニティによる TK2 AArch64 移植**」と書く。

#### 0.6.4 本移植（方針 B）との対応

| TRON 公式パターン | 本プロジェクト（AArch64） |
|-------------------|---------------------------|
| `cpu/em1d` + `device/tef_em1d` | **`cpu/aarch64` + `device/virt_a64`**（新設） |
| `t_kernel_main` | **M5b** で `tkernel_2` 本体リンク後に接続（**M5a** は `knl_main` + API 互換層） |
| `make` in `sysmain/build/tef_em1d` | 単一 `Makefile` + `TKERNEL2_ROOT`（§9.12） |

TRON Forum に「公式 AArch64 BSP がある」と書かない。参照するのは **API・ソース構造** と **T-License** のみ。

### 0.7 公開タイミング（ガイドライン）

「いつ GitHub / 記事 / 登壇で出すか」の **汎用指針**。マイルストーン名は本仕様の M0〜M7 に対応するが、他 RTOS 移植にもそのまま使える。

#### 0.7.1 公開レベル（推奨 4 段階）

| レベル | 目安（本仕様） | 公開してよい内容 | 避ける表現 |
|--------|----------------|------------------|------------|
| **P0 技術メモ** | M2 前後 | 目的・非目標・QEMU コマンド・既知の失敗 | 「公式対応」「実機検証済」 |
| **P1 再現可能リポジトリ** | **M4 完了** | `make && make run`、§13 ログ、設計仕様書、ライセンス表示 | 「TK2 完全互換」「SMP 対応」 |
| **P2 TK2 としての主張** | **M5b 完了**（`tkernel_2` 本体リンク + `t_kernel_main`） | `tk_cre_tsk` が公式カーネル経路で動作、API 表 | 「ユーザランド完備」「Pi 実機済」 |
| **P3 実機・エコシステム** | **M6+** | Pi 4 の `Image`+DTB、再現手順、ベンチ・制限事項 | 未検証機種での「動作確認済」 |

**推奨**: 初回の **GitHub 公開は P1（M4 完了時点）** がバランス良い。README に「研究用・bring-up 中」とマイルストーン表を載せる。

#### 0.7.2 段階ごとの最低要件（チェックリスト）

**P1（最低限のオープンソース公開）**

- [ ] 第三者が `make run` で **同じログ**まで再現できる（§13 相当の記録）
- [ ] **T-License 2.2** 表示 + 自著コードのライセンス（例: MIT / Apache-2.0）の区別
- [ ] 「TRON Forum 非公式・AArch64 独自移植」の **免責 1 段落**
- [ ] 秘密情報・他社バイナリ・個人パスが含まれない

**P2（TK2 移植としての信頼性）**

- [ ] `TKERNEL2_ROOT` で **公式 `tkernel_2` とリンク**できる（M5b）
- [ ] `tk_cre_tsk` / `tk_sta_tsk` が **公式カーネルパス**で成功（サンプル + ログ）
- [ ] 仕様書の **改訂履歴**と実装の対応（§10）

**P3（実機・話題性: 富岳・Pi 等）**

- [ ] 対象機の **実ログ・手順・既知不具合**のみ主張
- [ ] SoC 名・スーパーコンピュータ名は **公式資料リンク**付き（§0.6.3 と整合）
- [ ] 未実装機能（SMP・EL0 本番・ドライバ群）は **スコープ外**と明記

#### 0.7.3 公開を遅らせる理由（いつでも有効）

- MMU / 割込みが **未安定**（再現不能なクラッシュ）
- ライセンス未整理（`tkernel_2` 由来ファイルの境界が不明）
- 社内・契約上の **公開審査**が未了

#### 0.7.4 本プロジェクトの現状（2026-05-17 更新）

| 項目 | 状態 |
|------|------|
| P1 | **到達済**（M0〜M4 検証済） |
| P2 | **到達済**（M5b: `tkernel_2` リンク、`t_kernel_main`、デュアルタスク mutex テスト成功） |
| P3 | **未到達**（Pi 実機起動ログなし） |

| マイルストーン | QEMU | 実機 |
|----------------|------|------|
| M5b `virt` | **検証済**（§13.6） | — |
| M6 `BOARD=rpi4` | 未（`raspi4b` 実験のみ） | **未** |
| M7 `BOARD=rpi5` | 未対応 | **未**（**メンテナ Pi 5 非所持**。`kernel8.img` はビルドのみ確認） |

**結論（推奨）**: 公開・記事では **「QEMU virt で M5b 検証済」** と書く。「Pi 5 対応済」「最新ラズパイ実機確認済」とは書かない。検証表の正本は **`docs/STATUS.ja.md`**。富岳・Pi・Pixel の話題性は **実機ログが取れてから P3**。

#### 0.7.5 移植レビューで確定した知見（M5b）

外部レビュー（コミュニティ／AI レビュー含む）と実装試行で、次が **有効だった**。

| 論点 | 採用した対策 |
|------|----------------|
| `tk_ext_tsk` 中の `END_CRITICAL_SECTION` が IRQ を再開し、タイマで `dispatch()` が割込む | `m5b_ext_tsk_hold_int` + `virt_timer_on_irq_tk` でブロック；ポート側 `tk_ext_tsk` で upstream `_tk_ext_tsk` をバイパス |
| `make_dormant` / `setup_context` が `isstack` を書きつつ C がタスク SP を使用 | `m5b_use_tmp_stack()`（`tmp_dispatch_stack`）で終了処理をカーネルスタック上で実行 |
| `force_dispatch` が outgoing タスクを誤保存 | `dispatch_to_schedtsk` は保存せず `schedtsk` のみ復元 |
| `TCB_tskctxb` オフセット誤り | ビルド時生成 `offset.h`（現値 **272**） |
| HLNG 協調ディスパッチ | 288B フレーム、`ret` 復帰（`+88` x30 / `+96` ELR スロット、`csel` で dormant 判定） |

**レビューで誤りだった例**: 「`+96` から x30 を復元していない」— 実装では `ldp` 後に `csel` 済み。

**全タスク終了後**: `schedtsk == NULL` のとき `[M5b] kernel idle` を 1 回表示し `wfi` 待機（デバッグ用 `[FD] no runnable task` は廃止）。

---

## 1. 概要

**AArch64 TK2 は QEMU virt → Pi 4 で技術的に可能。** ARMv7 のコピーでは不可。`sysdepend/cpu/aarch64` + `sysdepend/device/<board>/` を新設する。

---

## 2. 確定設計判断

| # | 項目 | 決定 |
|---|------|------|
| D1 | カーネル EL | **EL1h**、ユーザ **EL0 AArch64** |
| D2 | EL2/EL3 | 起動時のみ使用し **非セキュア EL1 へ降下**（§9.1） |
| D3 | AArch32 | **不採用** |
| D4 | カーネル SP | **SP_EL1**（`SPSel=1`） |
| D5 | FP/SIMD フェーズ1 | **`CPACR_EL1.FPEN = 0b01`**（EL1 のみ可、EL0 トラップ） |
| D6 | SMP | **CPU0 のみ**（CPU1 以降は `wfi` ループで待機。§9.1） |
| D7 | QEMU GIC | **v2 固定**（`-machine virt,gic-version=2`） |
| D8 | MMU | **M4**: L1 root（`SL0=1`）identity 1GB block。**L1[0]=Device、L1[1+]=Normal**。`SCTLR.M` のみ（C/I は後） |
| D9 | Syscall ABI | **x86_64 番号とは別**に `aarch64_syscall.h` で定義 |
| D10 | リンク | カーネルロード **`0x40080000`**（QEMU `-kernel` 互換。§9.4） |
| D11 | GIC グループ | タイマ PPI を **Group0** に配置（GICC_CTLR.EnableGrp0=1） |
| D12 | SCR_EL3 | **`0x501`**（RW\|HCE\|NS のみ。IRQ ルーティングビットは立てない） |
| D13 | ディスパッチ | **`knl_dispatch` 入口で `daifset #0x3`**（I/F マスク）。出口で `daifclr` |
| D14 | タイマ IRQ | **`timer_on_irq` は TVAL 再武装を先頭**（CTL 全停止＋uart は行わない） |
| D15 | M3 A/B 切替 | **有限回**（`M3_AB_ROUNDS`）で `main` に復帰。無限 A/B ループはデバッグ専用としない |
| D16 | ビルド | C は **`-std=gnu11`**（`asm` 使用）。`.S` が `cpu_attr.h` を include する場合は **`#ifndef __ASSEMBLER__`** で C 型を除外 |

> **D11・D12 追加理由（v0.4）**: v0.3 の `gic_v2.c` は Group1 設定＋IGROUPR RMW であり、Non-secure EL1 環境で不安定。`SCR_EL3=0x3b1` は IRQ bit=1 が立っており EL3 へのルーティングリスクがあった（§11 参照）。

---

## 3. ディレクトリ構成

```
bfree_aarch64/kernel/
├── sysdepend/
│   ├── aarch64/
│   │   ├── reset.S           # §9.1 確定
│   │   └── Kernel.ld         # §9.4 確定
│   ├── cpu/aarch64/
│   │   ├── exception.S       # §9.2 確定（.org 版・全16エントリ）
│   │   ├── cpu_support.S     # §9.9 確定（M3 knl_dispatch）
│   │   ├── cpu_init.c        # §9.3 確定
│   │   ├── mmu.c / mmu.h     # §9.13 M4
│   │   ├── cpu_attr.h        # §9.8 確定（オフセット定義）
│   │   ├── m1_main.c         # §9.3.1 確定
│   │   ├── m3_switch.c       # M3 コンテキスト切替
│   │   ├── kernel_exception.c
│   │   └── kernel_syscall.c
│   └── device/
│       ├── virt_a64/         # T0
│       │   ├── uart_pl011.c  # §9.5 確定
│       │   ├── gic_v2.c      # §9.6 確定
│       │   ├── timer.c       # §9.7 確定
│       │   ├── irq_handler.c # §9.10 確定
│       │   └── devinit.c     # §9.11 確定
│       └── rpi4/             # T1（M6）
└── sysmain/                  # 可能な限り x86_64 と共通化
```

**ビルド（確定・`tk2-aarch64/Makefile`）**

```bash
cd tk2-aarch64
make          # check-deps → build/tk2_aarch64.elf
make run      # QEMU virt GICv2
make debug    # -s -S + $(CROSS)gdb
```

| 項目 | 内容 |
|------|------|
| ツールチェーン | 優先 `aarch64-none-elf-`、無ければ **`aarch64-linux-gnu-` を自動選択** |
| apt（WSL） | `gcc-aarch64-linux-gnu` `binutils-aarch64-linux-gnu` `qemu-system-arm` |
| C 標準 | **`-std=gnu11`**（`-std=c11` では `asm` 不可） |
| フラグ | `-ffreestanding -fno-stack-protector -fno-pic -mgeneral-regs-only` |
| 注意 | `/mnt/c` ビルドで **Clock skew** 警告が出ることがある（§13.3） |

---

## 4. プラットフォーム定数（QEMU virt・確定）

| デバイス | 物理アドレス | 備考 |
|----------|--------------|------|
| PL011 UART | `0x0900_0000` | 出力先（`-nographic` でコンソール） |
| GIC Distributor | `0x0800_0000` | GICv2 GICD |
| GIC CPU Interface | `0x0801_0000` | GICv2 GICC |
| Generic Timer PPI | **IRQ 30** | Non-secure Physical Timer PPI |
| CNTFRQ（QEMU virt） | **62,500,000 Hz** | hz=1 時 tval=62,500,000 < 2^32 ✓ |
| RAM | `0x4000_0000` 〜 | `Kernel.ld` と一致 |

Pi 4 は **DTB から取得**（ハードコードしない）。

> **注記**: v0.3 の §4 では Generic Timer を「GIC SPI」と誤記していた。正しくは **PPI（Private Peripheral Interrupt）**。PPI はコアごとに banked であり、GICD_ISENABLER(0) ビット[30] で有効化する。

---

## 5. マイルストーン

| ID | 内容 | 成功基準 | ターゲット | 状態（v0.5） |
|----|------|----------|------------|--------------|
| M0 | ツール・QEMU・GDB | `make` / `make run`、Ctrl+A X で終了 | T0 | **検証済** §13 |
| M1 | EL 降下 + UART | `Hello AArch64 TK2` + `Running at EL1` + `M1 OK` | T0 | **検証済** |
| M2 | VBAR + GICv2 + Timer | `[board_init]` 4 行 + 1 Hz `tick` | T0 | **検証済** |
| M3 | コンテキストスイッチ | `ABABABAB`（4 往復）→ `[M3] done` → `main` 復帰 | T0 | **検証済** |
| M4 | MMU ON | `[board_init] MMU OK` + M3 継続 + `M4 OK` | T0 | **検証済** §9.13 / §13 |
| M5 | TK2 API | `tk_cre_tsk` サンプル | T0 | **M5a 実装済** / **M5b 検証済**（§13.6） |
| M6 | 実機 Pi 4 | M5 相当 | T1 | 未実装 |
| M7 | Pi 5 / GICv3 | M6 相当 | T2 | 未実装 |
| **PX** | Pixel 研究 | M4 相当 + ログ 1 手段 | 別紙・**M6 後** | — |

**M3 仕様（D15）**: `m3_switch.c` の `M3_AB_ROUNDS`（既定 4）× 2 回 dispatch で終了。終了後は **WFI idle** + 周期 `tick` のみ。

---

## 6. 外部レビュー整理

| 論点 | 採用する見解 |
|------|----------------|
| 最初のターゲット | **QEMU → Pi**（両者一致） |
| Pixel 5〜10× 工数 | **PX（コアのみ）なら 2〜4×** に修正 |
| UART なし | **致命ではない**。RAM ログ / fastboot / FB パターンを PX で選択 |
| ITS 必須か | **不要**（D7/D12 の範囲） |
| 表示・モデム | **スコープ外**（議論に含めない） |
| boot.img / AVB | **PX の本丸**（§0.4） |

---

## 7. ツール

| 用途 | 確定 |
|------|------|
| GCC（推奨） | `aarch64-none-elf-gcc` 12+ |
| GCC（apt） | **`aarch64-linux-gnu-gcc`**（`-ffreestanding -nostdlib` で M0〜M3 検証済） |
| QEMU | `qemu-system-aarch64`（パッケージ `qemu-system-arm`） |
| GDB | `make debug` → `$(CROSS)gdb` + `target remote :1234` |
| Pi | U-Boot `booti $kernel_addr - $fdt_addr`（M6 以降） |
| ビルド | `make` / `make run` / `make clean`（§9.12） |

**WSL 初回セットアップ（記録済み）**:

```bash
sudo apt update
sudo apt install -y gcc-aarch64-linux-gnu binutils-aarch64-linux-gnu qemu-system-arm
cd tk2-aarch64   # clone 先
make && make run
```

---

## 8. 次アクション

1. ~~M0〜M3 QEMU 検証~~ → **完了**（§13）
2. ~~**M4** MMU identity map~~ → **完了**（§9.13 / §13）
3. ~~**M5** TK2 API サンプル~~ → **M5b 完了**（§13.6）
4. **M6**: `device/rpi4/` + DTB パース
5. **M7**: GICv3（Pi 5）
6. **PX**: M6 後に boot.img 別紙
7. （任意）`timer.c` の `tick` ログを `#ifdef DEBUG_TICK` で抑制

---

## 9. 参照コード（確定版・M1/M2/M3 ベースライン）

以下は **そのままコンパイル可能な実装**。`make` でビルド・`make run` で QEMU 起動できる。  
TK2 本体との結合（`knl_main` 呼び出し等）は M5 で行う。

### 9.1 `reset.S` — EL 降下・BSS クリア・スタック設定

```asm
/* kernel/sysdepend/aarch64/reset.S */
.section .text.boot, "ax", %progbits
.global _start

/* SPSR: EL1h (0x5) + DAIF 全マスク (0x3C0) = 0x3C5 */
#define PSR_EL1H_DAIF  0x3C5

/* SCR_EL3: bit10=RW(AArch64), bit8=HCE, bit0=NS
 *   = 0x501
 * ※ v0.3 の 0x3b1 は bit1=IRQ=1（EL3 ルーティング）と
 *      bit4=ST, bit5(RES0) が立っており誤り（D12 参照）
 */
#define SCR_EL3_BOOT  0x501

_start:
    /* 他コア停止（D6: SMP 未実装） */
    mrs     x0, mpidr_el1
    and     x0, x0, #0xFF
    cbz     x0, .Lprimary_core
.Lsecondary_wfi:
    wfi
    b       .Lsecondary_wfi

.Lprimary_core:
    /* CurrentEL[3:2] = EL */
    mrs     x0, CurrentEL
    and     x0, x0, #0xC
    cmp     x0, #0xC
    b.eq    .Lfrom_el3
    cmp     x0, #0x8
    b.eq    .Lfrom_el2
    b       .Lel1_setup

.Lfrom_el3:
    mov     x0, #SCR_EL3_BOOT
    msr     scr_el3, x0
    isb
    mov     x0, #PSR_EL1H_DAIF
    msr     spsr_el3, x0
    adr     x0, .Lel1_setup
    msr     elr_el3, x0
    eret

.Lfrom_el2:
    mov     x0, #(1 << 31)        /* HCR_EL2.RW: EL1 は AArch64 */
    msr     hcr_el2, x0
    mov     x0, #3
    msr     cnthctl_el2, x0       /* EL1 物理タイマアクセス許可 */
    msr     cntvoff_el2, xzr      /* 仮想タイマオフセット = 0 */
    mov     x0, #PSR_EL1H_DAIF
    msr     spsr_el2, x0
    adr     x0, .Lel1_setup
    msr     elr_el2, x0
    eret

.Lel1_setup:
    msr     spsel, #1             /* SP_EL1 を使用（D4） */
    isb
    ldr     x0, =knl_kernel_stack_top
    mov     sp, x0
    mov     x29, #0               /* バックトレース終端 */

    /* BSS ゼロクリア（必須: cpu_el1_init より前に実施）
     * v0.3 ではこの処理が欠落しており、グローバル変数が不定値になっていた。
     */
    ldr     x0, =__bss_start
    ldr     x1, =__bss_end
    cmp     x0, x1
    b.hs    .Lbss_done
.Lbss_loop:
    str     xzr, [x0], #8
    cmp     x0, x1
    b.lo    .Lbss_loop
.Lbss_done:

    bl      cpu_el1_init          /* §9.3: CPACR/SCTLR/VBAR */
    bl      board_init            /* §9.11: UART→GIC→Timer→IRQ 許可 */
    bl      m1_main               /* §9.3.1: 後に knl_main へ */

.Lhang:
    wfi
    b       .Lhang
```

### 9.2 `exception.S` — VBAR_EL1 ベクタテーブル（全 16 エントリ版）

```asm
/* kernel/sysdepend/cpu/aarch64/exception.S
 *
 * v0.3 との差分（致命的バグ修正）:
 *   旧: .fill 128-(.-el1h_sync) は前方参照で GNU as がアセンブルエラーまたは
 *       不正パディングを生成。b el1h_sync がオフセット 0x000（SP_EL0 Sync スロット）
 *       にあり、SPSel=1 のカーネルでは割込みを一切捕捉できなかった。
 *   新: .org で全エントリを厳密配置。カーネル内例外は 0x200 以降に正しく配置。
 *
 * AArch64 VBAR 構造（各エントリ 128B = 0x80）:
 *   0x000  Current EL, SP_EL0, Sync    ← spin（カーネルは SPSel=1 のため来ない）
 *   0x080  Current EL, SP_EL0, IRQ
 *   0x100  Current EL, SP_EL0, FIQ
 *   0x180  Current EL, SP_EL0, SError
 *   0x200  Current EL, SP_ELx, Sync    ← カーネル同期例外
 *   0x280  Current EL, SP_ELx, IRQ     ← タイマ割込み（GICv2）
 *   0x300  Current EL, SP_ELx, FIQ
 *   0x380  Current EL, SP_ELx, SError
 *   0x400  Lower EL, AArch64, Sync     ← syscall（M5 で実装）
 *   0x480  Lower EL, AArch64, IRQ
 *   0x500  Lower EL, AArch64, FIQ
 *   0x580  Lower EL, AArch64, SError
 *   0x600-0x780  Lower EL, AArch32    ← 全 spin（D3: AArch32 不採用）
 */

.section .text.vectors, "ax", %progbits
.balign 2048
.global vectors
vectors:

/* SP_EL0 グループ */
.org vectors + 0x000
    b       .Lel1_sp0_sync
.org vectors + 0x080
    b       .Lel1_sp0_irq
.org vectors + 0x100
    b       .Lel1_sp0_fiq
.org vectors + 0x180
    b       .Lel1_sp0_serr

/* SP_ELx グループ（カーネル内例外） */
.org vectors + 0x200
    b       .Lel1_sync
.org vectors + 0x280
    b       .Lel1_irq
.org vectors + 0x300
    b       .Lel1_fiq
.org vectors + 0x380
    b       .Lel1_serr

/* 下位EL AArch64 グループ */
.org vectors + 0x400
    b       .Lel0_sync
.org vectors + 0x480
    b       .Lel0_irq
.org vectors + 0x500
    b       .Lel0_fiq
.org vectors + 0x580
    b       .Lel0_serr

/* 下位EL AArch32 グループ（不採用） */
.org vectors + 0x600
    b       .
.org vectors + 0x680
    b       .
.org vectors + 0x700
    b       .
.org vectors + 0x780
    b       .

.org vectors + 0x800   /* テーブル末尾（2KB） */

/* ---- ハンドラ実装 ---- */

.Lel1_sp0_sync:
.Lel1_sp0_irq:
.Lel1_sp0_fiq:
.Lel1_sp0_serr:
    b       .

.Lel1_sync:
    /* TODO M5: ESR_EL1.EC で SVC / abort を判別 */
    b       .

/* EL1 IRQ ハンドラ: 揮発レジスタ保存 → C → 復元 → eret */
.Lel1_irq:
    stp     x0,  x1,  [sp, #-16]!
    stp     x2,  x3,  [sp, #-16]!
    stp     x4,  x5,  [sp, #-16]!
    stp     x6,  x7,  [sp, #-16]!
    stp     x8,  x9,  [sp, #-16]!
    stp     x10, x11, [sp, #-16]!
    stp     x12, x13, [sp, #-16]!
    stp     x14, x15, [sp, #-16]!
    stp     x16, x17, [sp, #-16]!
    stp     x18, x30, [sp, #-16]!
    mrs     x0, elr_el1
    mrs     x1, spsr_el1
    stp     x0,  x1,  [sp, #-16]!

    bl      irq_handler             /* §9.10 */

    ldp     x0,  x1,  [sp], #16
    msr     elr_el1, x0
    msr     spsr_el1, x1
    ldp     x18, x30, [sp], #16
    ldp     x16, x17, [sp], #16
    ldp     x14, x15, [sp], #16
    ldp     x12, x13, [sp], #16
    ldp     x10, x11, [sp], #16
    ldp     x8,  x9,  [sp], #16
    ldp     x6,  x7,  [sp], #16
    ldp     x4,  x5,  [sp], #16
    ldp     x2,  x3,  [sp], #16
    ldp     x0,  x1,  [sp], #16
    eret

.Lel1_fiq:
.Lel1_serr:
    b       .

.Lel0_sync:
    /* TODO M5: SVC ハンドラ */
    b       .

.Lel0_irq:
.Lel0_fiq:
.Lel0_serr:
    b       .

/* VBAR_EL1 設定（cpu_init.c から呼ぶ） */
.global vbar_setup
vbar_setup:
    adr     x0, vectors
    msr     vbar_el1, x0
    isb
    ret
```

### 9.3 `cpu_init.c` — EL1 初期化

```c
/* kernel/sysdepend/cpu/aarch64/cpu_init.c
 *
 * v0.3 との差分:
 *   - SCTLR_EL1 で M のみでなく C（Dcache）・I（Icache）も明示クリア
 *   - m1_main を別ファイル（§9.3.1）に分離
 */
#include <stdint.h>

extern void vbar_setup(void);   /* exception.S */

#define SCTLR_M     (1ULL << 0)
#define SCTLR_C     (1ULL << 2)
#define SCTLR_I     (1ULL << 12)

void cpu_el1_init(void)
{
    uint64_t v;

    /* CPACR_EL1.FPEN = 0b01: EL1 FP/SIMD 可, EL0 トラップ（D5） */
    asm volatile("mrs %0, cpacr_el1" : "=r"(v));
    v &= ~(3ULL << 20);
    v |=  (1ULL << 20);
    asm volatile("msr cpacr_el1, %0" :: "r"(v));
    asm volatile("isb");

    /* SCTLR_EL1: MMU・Dcache・Icache を明示的に OFF（M4 で有効化） */
    asm volatile("mrs %0, sctlr_el1" : "=r"(v));
    v &= ~(SCTLR_M | SCTLR_C | SCTLR_I);
    asm volatile("msr sctlr_el1, %0" :: "r"(v));
    asm volatile("isb");

    vbar_setup();
}
```

### 9.3.1 `m1_main.c` — M1 エントリ

```c
/* kernel/sysdepend/cpu/aarch64/m1_main.c
 * M5 で knl_main() に差し替える。
 */
#include <stdint.h>

extern void uart_puts(const char *);
extern void uart_putc(char);

static unsigned int get_current_el(void)
{
    uint64_t v;
    asm volatile("mrs %0, CurrentEL" : "=r"(v));
    return (unsigned int)((v >> 2) & 3);
}

void m1_main(void)
{
    uart_puts("Hello AArch64 TK2\r\n");
    uart_puts("Running at EL");
    uart_putc('0' + (char)get_current_el());
    uart_puts("\r\n");
    uart_puts("M1 OK - entering idle loop\r\n");
    for (;;) { asm volatile("wfi"); }
}
```

### 9.4 `Kernel.ld` — リンカスクリプト（変更なし）

```ld
/* kernel/sysdepend/aarch64/Kernel.ld */
OUTPUT_ARCH(aarch64)
ENTRY(_start)

MEMORY {
    RAM (rwx) : ORIGIN = 0x40080000, LENGTH = 128M
}

SECTIONS {
    . = ORIGIN(RAM);
    .text.boot : { *(.text.boot) } > RAM
    .text : {
        *(.text.vectors)
        *(.text*)
    } > RAM
    .rodata : { *(.rodata*) } > RAM
    .data   : { *(.data*)   } > RAM
    .bss : {
        __bss_start = .;
        *(.bss*)
        *(COMMON)
        __bss_end = .;
    } > RAM
    . = ALIGN(16);
    knl_kernel_stack_bottom = .;
    . += 16384;                 /* カーネルスタック 16KB */
    knl_kernel_stack_top = .;
}
```

### 9.5 `uart_pl011.c` — PL011 UART

```c
/* kernel/sysdepend/device/virt_a64/uart_pl011.c
 *
 * v0.3 との差分:
 *   - init で CR/LCR_H を明示設定（v0.3 は空実装）
 *   - uart_getc() 追加（非ブロック受信）
 *   - board_init() はこのファイルから除去（§9.11 devinit.c へ移動）
 */
#include <stdint.h>

#define UART_BASE  0x09000000UL
#define UART_DR    (*(volatile uint32_t *)(UART_BASE + 0x00))
#define UART_FR    (*(volatile uint32_t *)(UART_BASE + 0x18))
#define UART_LCR_H (*(volatile uint32_t *)(UART_BASE + 0x2C))
#define UART_CR    (*(volatile uint32_t *)(UART_BASE + 0x30))
#define UART_IMSC  (*(volatile uint32_t *)(UART_BASE + 0x38))

#define FR_TXFF    (1u << 5)
#define FR_RXFE    (1u << 4)
#define CR_UARTEN  (1u << 0)
#define CR_TXE     (1u << 8)
#define CR_RXE     (1u << 9)
#define LCR_FEN    (1u << 4)
#define LCR_WLEN8  (3u << 5)

void uart_pl011_init(void)
{
    UART_CR    = 0;
    UART_LCR_H = LCR_FEN | LCR_WLEN8;
    UART_IMSC  = 0;                    /* UART 割込み不使用 */
    UART_CR    = CR_UARTEN | CR_TXE | CR_RXE;
}

void uart_putc(char c)
{
    while (UART_FR & FR_TXFF) { }
    UART_DR = (uint32_t)(unsigned char)c;
}

void uart_puts(const char *s)
{
    while (*s) {
        if (*s == '\n') uart_putc('\r');
        uart_putc(*s++);
    }
}

int uart_getc(void)
{
    if (UART_FR & FR_RXFE) return -1;
    return (int)(UART_DR & 0xFF);
}
```

### 9.6 `gic_v2.c` — GICv2 初期化（M2）

```c
/* kernel/sysdepend/device/virt_a64/gic_v2.c
 *
 * v0.3 との差分（D11 反映）:
 *   旧: IGROUPR |= ... → Group1 設定, RMW（NS 環境で不安定）
 *   新: IGROUPR(0) = 0 → 全 IRQ を Group0 に統一
 *       ISENABLER はセット専用（RMW 不要）
 *       IPRIORITYR で優先度 0（最高）を設定
 *       初期化順序を GICv2 spec に準拠
 */
#include <stdint.h>

#define GICD_BASE  0x08000000UL
#define GICC_BASE  0x08010000UL

#define GICD_CTLR          (*(volatile uint32_t *)(GICD_BASE + 0x000))
#define GICD_TYPER         (*(volatile uint32_t *)(GICD_BASE + 0x004))
#define GICD_IGROUPR(n)    (*(volatile uint32_t *)(GICD_BASE + 0x080 + 4*(n)))
#define GICD_ISENABLER(n)  (*(volatile uint32_t *)(GICD_BASE + 0x100 + 4*(n)))
#define GICD_IPRIORITYR(n) (*(volatile uint32_t *)(GICD_BASE + 0x400 + 4*(n)))
#define GICC_CTLR          (*(volatile uint32_t *)(GICC_BASE + 0x000))
#define GICC_PMR           (*(volatile uint32_t *)(GICC_BASE + 0x004))
#define GICC_BPR           (*(volatile uint32_t *)(GICC_BASE + 0x008))
#define GICC_IAR           (*(volatile uint32_t *)(GICC_BASE + 0x00C))
#define GICC_EOIR          (*(volatile uint32_t *)(GICC_BASE + 0x010))

#define TIMER_IRQ  30
#define IRQ_BIT(n) (1u << ((n) % 32))
#define IRQ_REG(n) ((n) / 32)

void gic_v2_init(void)
{
    /* 1. 無効化 */
    GICD_CTLR = 0;
    GICC_CTLR = 0;

    /* 2. IRQ 0-31 を Group0（セキュア）に設定（D11） */
    GICD_IGROUPR(0) = 0x00000000u;

    /* 3. タイマ PPI(IRQ 30) の優先度を 0（最高）に設定 */
    {
        volatile uint32_t *p = &GICD_IPRIORITYR(TIMER_IRQ / 4);
        uint32_t shift = (TIMER_IRQ % 4) * 8;
        *p = (*p & ~(0xFFu << shift)) | (0x00u << shift);
    }

    /* 4. タイマ PPI 有効化（set-only レジスタ: RMW 不要） */
    GICD_ISENABLER(IRQ_REG(TIMER_IRQ)) = IRQ_BIT(TIMER_IRQ);

    /* 5. CPU Interface 設定 */
    GICC_PMR = 0xFF;   /* 全優先度を通過 */
    GICC_BPR = 0;
    GICC_CTLR = 1;     /* EnableGrp0=1 */

    /* 6. Distributor 有効化 */
    GICD_CTLR = 1;     /* EnableGrp0=1 */
}

unsigned int gic_ack(void)  { return GICC_IAR & 0x3FFu; }
void         gic_eoi(unsigned int irq) { GICC_EOIR = irq & 0x3FFu; }
```

### 9.7 `timer.c` — Generic Timer（M2）

```c
/* kernel/sysdepend/device/virt_a64/timer.c
 *
 * v0.3 との差分:
 *   - CTL を一旦 0 クリアして ISTATUS をリセットしてから TVAL 設定
 *   - CNTKCTL_EL1 で EL0 からのカウンタ読み取りを許可
 *   - g_timer_tval をグローバルにキャッシュして再武装を効率化
 *
 * CNTP_TVAL_EL0 は 32bit レジスタ。
 * QEMU virt の CNTFRQ = 62,500,000 Hz の場合 hz=1 → tval=62,500,000 < 2^32 ✓
 * Pi 4 の CNTFRQ = 54,000,000 Hz の場合も同様に安全。
 */
#include <stdint.h>

#define CTL_ENABLE   (1ULL << 0)
#define CTL_IMASK    (1ULL << 1)
#define CTL_ISTATUS  (1ULL << 2)

static uint32_t g_timer_tval;

void timer_init(unsigned int hz)
{
    uint64_t freq;
    asm volatile("mrs %0, cntfrq_el0" : "=r"(freq));
    if (hz == 0) hz = 1;
    g_timer_tval = (uint32_t)(freq / (uint64_t)hz);

    /* EL0 からの物理カウンタ読み取りを許可 */
    uint64_t v;
    asm volatile("mrs %0, cntkctl_el1" : "=r"(v));
    v |= (1ULL << 0) | (1ULL << 1);   /* PL0PCTEN | PL0VCTEN */
    asm volatile("msr cntkctl_el1, %0" :: "r"(v));

    asm volatile("msr cntp_ctl_el0, %0" :: "r"(0ULL));  /* 停止 */
    asm volatile("isb");
    asm volatile("msr cntp_tval_el0, %0" :: "r"((uint64_t)g_timer_tval));
    asm volatile("isb");
    asm volatile("msr cntp_ctl_el0, %0" :: "r"(CTL_ENABLE));
    asm volatile("isb");
}

void timer_on_irq(void)
{
    extern void uart_puts(const char *);
    /* TVAL 書込みで ISTATUS クリア。先に武装してから uart（ドリフト抑制） */
    asm volatile("msr cntp_tval_el0, %0" :: "r"((uint64_t)g_timer_tval));
    asm volatile("isb");
    uart_puts("tick\r\n");
}
```

### 9.8 `cpu_attr.h` — コンテキストフレーム定義

```c
/* kernel/sysdepend/cpu/aarch64/cpu_attr.h
 *
 * v0.3 との差分:
 *   旧: 「34×8=272 → 16B align → 288」は説明が不正確（272 は既に 16B アライン済み）
 *   新: 288 = 96（callee-saved 汎用）+ 32（ELR/SPSR/SP/pad）
 *             + 128（FP v8-v15 予約）+ 32（余裕）
 *   旧: TK2_CTX_X0=0 始まりで x0-x30 全保存を想定（不要）
 *   新: callee-saved レジスタ（x19-x30）のみ保存に変更
 *       SP_EL1 を明示的に保存（コンテキストスイッチに必要）
 */
#ifndef CPU_ATTR_H
#define CPU_ATTR_H

#include <stdint.h>

#define TK2_CTX_SIZE      288        /* 16B アライン */

/* フレーム内オフセット（cpu_support.S と一致させること） */
#define TK2_CTX_X19        0
#define TK2_CTX_X20        8
#define TK2_CTX_X21       16
#define TK2_CTX_X22       24
#define TK2_CTX_X23       32
#define TK2_CTX_X24       40
#define TK2_CTX_X25       48
#define TK2_CTX_X26       56
#define TK2_CTX_X27       64
#define TK2_CTX_X28       72
#define TK2_CTX_X29       80        /* frame pointer */
#define TK2_CTX_X30       88        /* link register */
#define TK2_CTX_ELR       96        /* ELR_EL1 */
#define TK2_CTX_SPSR     104        /* SPSR_EL1 */
#define TK2_CTX_SP_KSP   112        /* カーネル SP 先端 (frame+288)。復元は TCB.sp 主導 */
/* [120..159] padding（将来予約） */
/* [160..287] FP callee-saved 予約（v8-v15 × 16B = 128B） */

typedef struct {
    uint64_t sp;                     /* knl_dispatch が保存する SP 値 */
} TSKCTXB;

/* 初期 SPSR */
#define TK2_INITIAL_SPSR_EL1H_IRQ_ENABLED  0x00000005UL  /* EL1h, IRQ 許可 */
#define TK2_INITIAL_SPSR_EL1H_IRQ_MASKED   0x000003C5UL  /* EL1h, DAIF マスク */

#endif /* CPU_ATTR_H */
```

### 9.9 `cpu_support.S` — コンテキストスイッチ（M3）

```asm
/* kernel/sysdepend/cpu/aarch64/cpu_support.S */
.section .text, "ax", %progbits

/* knl_dispatch(cur_sp*, nxt_sp*)
 *   x0 = &curtask->tskctxb.sp
 *   x1 = &nexttask->tskctxb.sp
 *
 * 保存: x19-x28, x29(fp), x30(lr), ELR_EL1, SPSR_EL1, SP_EL1
 * x0-x18 は caller-saved（呼び出し元が保存済み）
 * FP v8-v15 は M4+ で lazy save/restore を実装予定
 */
.global knl_dispatch
knl_dispatch:
    msr     daifset, #0x3           /* D13: ディスパッチ中 IRQ 禁止 */
    sub     sp, sp, #288

    stp     x19, x20, [sp,  #0]
    stp     x21, x22, [sp, #16]
    stp     x23, x24, [sp, #32]
    stp     x25, x26, [sp, #48]
    stp     x27, x28, [sp, #64]
    stp     x29, x30, [sp, #80]

    mrs     x2, elr_el1
    mrs     x3, spsr_el1
    stp     x2,  x3,  [sp, #96]

    add     x2, sp, #288
    str     x2,       [sp, #TK2_CTX_SP_KSP]

    mov     x2, sp
    str     x2, [x0]              /* *cur_sp = フレーム先頭 */

    ldr     x2, [x1]
    mov     sp, x2

    ldp     x2,  x3,  [sp, #96]
    msr     elr_el1, x2
    msr     spsr_el1, x3

    ldp     x29, x30, [sp, #80]
    ldp     x27, x28, [sp, #64]
    ldp     x25, x26, [sp, #48]
    ldp     x23, x24, [sp, #32]
    ldp     x21, x22, [sp, #16]
    ldp     x19, x20, [sp,  #0]

    add     sp, sp, #288
    msr     daifclr, #0x3
    ret

/* knl_task_start_frame(stack_top, task_func) → sp（TCB に保存する値）
 * 新規タスクの初期フレームを構築する。
 */
.global knl_task_start_frame
knl_task_start_frame:
    sub     x0, x0, #288
    mov     x2, #0
    mov     x3, #36
.Lzero:
    str     xzr, [x0, x2, lsl #3]
    add     x2, x2, #1
    cmp     x2, x3
    b.lo    .Lzero
    /* fp=0, lr=entry（[80]=x29, [88]=x30。ret は x30 を使用） */
    stp     xzr, x1, [x0, #TK2_CTX_X29]
    add     x2, x0, #288
    str     x2, [x0, #TK2_CTX_SP_KSP]
    ret
```

> **v0.5 [B4]**: v0.4.1 実装では `str x1,[x0,#80]` とし **x29 に入口・x30=0** となり `ret` でアドレス 0 へ飛んでいた。上記 `stp` が正。

### 9.10 `irq_handler.c` — IRQ ディスパッチ（M2）

```c
/* kernel/sysdepend/device/virt_a64/irq_handler.c
 * exception.S の .Lel1_irq から bl irq_handler で呼ばれる。
 */
#include <stdint.h>

extern unsigned int gic_ack(void);
extern void         gic_eoi(unsigned int irq);
extern void         timer_on_irq(void);

#define IRQ_TIMER_PPI  30
#define GIC_SPURIOUS   1023

void irq_handler(void)
{
    unsigned int irq = gic_ack();
    if (irq == GIC_SPURIOUS) return;

    switch (irq) {
    case IRQ_TIMER_PPI:
        timer_on_irq();
        break;
    default:
        break;
    }

    gic_eoi(irq);
}
```

### 9.11 `devinit.c` — ボード初期化（M1/M4）

```c
/* kernel/sysdepend/device/virt_a64/devinit.c
 * reset.S から bl board_init で呼ばれる。
 * 初期化順序: UART → GIC → MMU → Timer → IRQ 許可
 */
#include <stdint.h>

extern void uart_pl011_init(void);
extern void uart_puts(const char *);
extern void gic_v2_init(void);
extern void mmu_init_identity(void);
extern void timer_init(unsigned int hz);

static inline void enable_irq(void)
{
    asm volatile("msr daifclr, #0x2" ::: "memory");  /* I ビットのみクリア */
}

void board_init(void)
{
    uart_pl011_init();
    uart_puts("[board_init] UART OK\r\n");
    gic_v2_init();
    uart_puts("[board_init] GIC OK\r\n");
    mmu_init_identity();
    uart_puts("[board_init] MMU OK\r\n");
    timer_init(1);
    uart_puts("[board_init] Timer OK\r\n");
    enable_irq();
    uart_puts("[board_init] IRQ enabled\r\n");
}
```

### 9.12 `Makefile` — ビルド・QEMU 実行

実体はリポジトリ直下の `Makefile`。**抜粋**:

```makefile
# ツールチェーン: none-elf 優先 → 無ければ linux-gnu
CROSS ?= aarch64-none-elf-
# … command -v で aarch64-linux-gnu- にフォールバック …

SRCS_C += m3_switch.c kernel_exception.c kernel_syscall.c

CFLAGS := -ffreestanding -fno-stack-protector -fno-pic -mgeneral-regs-only ...

build/%.o: %.c
	$(CC) $(CFLAGS) -std=gnu11 -c -o $@ $<

.PHONY: check-deps
all: check-deps $(TARGET)
```

完全版・`check-deps` メッセージは `tk2-aarch64/Makefile` を参照。

### 9.13 `mmu.c` — Stage-1 identity map（M4）

**初期化タイミング**: `gic_v2_init` の後、`timer_init` の前（`enable_irq` より前）。ページテーブルは `Kernel.ld` の **`.mmu_bss (NOLOAD)`**（4KB アライン）。

**構成**

| 項目 | 値 |
|------|-----|
| 粒度 | 4KB（`TCR_EL1.TG0=4K`） |
| 階層 | **L1 直結**（`TCR.SL0=01`、`TTBR0`→`g_mmu_l1`、512×1GB block） |
| L1[0] | 0x0000_0000–0x3FFF_FFFF → **Device**（GIC/UART） |
| L1[1..] | 0x4000_0000– → **Normal**（RAM・カーネル） |
| `MAIR_EL1` | Attr0=`0xFF` Normal、Attr1=`0x00` Device |
| 有効化 | `mmu_enable.S` で **`SCTLR.M` のみ**（C/I は OFF）。`tlbi` / `ic iallu` 後 |

> **[B7]**: 全領域 Normal + `SCTLR.C\|I` 同時 ON だと UART が壊れる → GB0=Device、**M のみ**。
>
> **[B8]**: PTE の **NS ビット未設定**だと Non-secure EL1 で `SCTLR.M` 直後に例外終了 → 全記述子に `PTE_NS (1<<5)` を付与。
>
> **[B9]**: `TCR_EL1` のビット位置誤り（`(1<<6)`=RES0違反、`(3<<10)`=ORGN0=0b11）→ **IRGN0 `(1<<8)`、ORGN0 `(1<<10)`、SH0 `(3<<12)`**。

**成功基準（M4）**: `[board_init] MMU OK` 表示後、M2 tick・M3 A/B が継続。

**将来（M5+）**: RAM 領域のみ `SCTLR.C\|I` 有効化、4KB ページ・ユーザ空間マップ。

---

## 10. 改訂履歴

| 版 | 日付 | 内容 |
|----|------|------|
| 0.1 | 2026-05-16 | 初稿 |
| 0.2 | 2026-05-16 | 目標端末・技術レビュー |
| 0.3 | 2026-05-16 | 外部レビュー反映、設計判断 D1-D10 確定、§9 参照コード追加、PX マイルストーン分離 |
| **0.4** | **2026-05-16** | **技術レビュー反映。致命バグ 3 件・懸念 4 件を修正（§11）。§9 参照コードを全面改訂（M1/M2/M3 完成）。D11/D12 追加。** |
| **0.4.1** | **2026-05-16** | **実装ツリー `tk2-aarch64` に第2レビュー反映（§12）。例外ハンドラ・SVC スタブ・M3 切替・D13/D14。** |
| **0.5.0** | **2026-05-16** | **M0〜M3 を WSL+QEMU で検証済みに更新（§13）。ビルド手順・[B4][B5]・D15/D16・§5/§7/§8/§9.12 改訂。** |
| **0.8.0** | **2026-05-16** | **M5b QEMU 検証（§13.6）、§0.7.5 レビュー知見、P2 到達、公開向けドキュメント整理。** |
| **0.7.0** | **2026-05-17** | **§0.6 TRON Forum 確認、§0.7 公開タイミングガイド。** |
| **0.6.1** | **2026-05-17** | **M4 QEMU 検証済（§13）。デバッグログ整理、`Kernel.ld` NOLOAD 分離。** |
| **0.6.0** | **2026-05-16** | **M4 MMU 実装（`mmu.c`/`mmu.h`/`mmu_enable.S`、§9.13）。`board_init` 順序更新。** |

---

## 11. 技術レビューノート（v0.4 修正内容）

### 11.1 致命的バグ（コンパイル・動作不可）

**[B1] `exception.S` — VBAR テーブル構造の根本的誤り**

| 項目 | v0.3 | v0.4 |
|------|------|------|
| 手法 | `.fill 128-(.-el1h_sync)` で前方参照 | `.org` で各エントリを厳密配置 |
| 症状 | GNU as がエラーまたは不正パディング | 正常アセンブル |
| 別の問題 | `b el1h_sync` が 0x000（SP_EL0 Sync スロット）に配置される | SP_ELx IRQ を 0x280 に正しく配置 |
| 影響 | SPSel=1 のカーネルでは割込みが一切捕捉されない | タイマ割込みが正常ハンドル |

**[B2] `reset.S` — BSS ゼロクリアの欠落**

`cpu_el1_init` 呼び出し前に `.bss` をゼロにしていなかった。`g_timer_tval` 等のグローバル変数が不定値になりタイマが誤動作する可能性があった。

**[B3] `SCR_EL3 = 0x3b1` — IRQ EL3 ルーティングビットの誤設定**

`0x3b1` のビット1（IRQ=1）が立っており、IRQ が EL3 へルーティングされる可能性があった。また bit4（ST）・bit5（RES0 相当）も根拠なく立っていた。正しい値は `0x501`（RW\|HCE\|NS のみ）。QEMU では動くケースもあるが Pi 実機で問題になりうる（D12 参照）。

### 11.2 設計上の懸念（動作するが不安定・将来問題になる）

**[W1] `gic_v2.c` — IGROUPR の RMW と Group1 設定**

PPI のバンクドレジスタに対して `|=` を使った Read-Modify-Write は GICD 無効化中でも初期値依存のリスクがある。また Group1 設定は Non-secure EL1 での受信に追加条件が必要。Group0 に統一して `GICC_CTLR.EnableGrp0=1` で受信する方が確実（D11 参照）。

**[W2] `timer.c` — `timer_on_irq` の再武装タイミング（v0.4.1 で方針更新）**

v0.4 文書では「CTL をゼロにして ISTATUS クリア」を推奨していたが、**CTL 停止中に `uart_puts` すると tick が遅れる**。v0.4.1 実装では **TVAL 再書込みを先頭**に移し（CNTP は ISTATUS をクリア）、その後デバッグ出力する（D14）。

**[W3] `timer.c` — `CNTKCTL_EL1` 未設定**

EL0 からのカウンタ読み取りが必要な場合に `PL0PCTEN` が無効のままだった。初期化時に設定を追加。

**[W4] `cpu_attr.h` §9.8 — コンテキストフレームサイズ説明の誤り**

「34×8=272 → 16B align → 288」は不正確（272 は既に 16B アライン済み）。288 の根拠は FP callee-saved レジスタ（v8-v15、128B）の予約領域を含むため（§9.8 参照）。保存レジスタの定義も x0 始まりの全保存から callee-saved（x19-x30）のみに整理。

### 11.3 v0.5 で発見・修正した実装バグ（QEMU 検証中）

**[B4] `knl_task_start_frame` — 初期 lr のオフセット誤り**

| 項目 | 誤 | 正 |
|------|----|----|
| 書き込み | `str x1, [x0, #80]` → **x29** に入口 | `stp xzr, x1, [x0, #TK2_CTX_X29]` → **x30(lr)** に入口 |
| 症状 | 初回 `knl_dispatch` 復帰で `ret` → **PC=0** | `ABAB...` デモが動作 |
| 例外 | `KERNEL PANIC` ELR=0, ESR≈`0x02000000`（EC=0） | — |

**[B5] `m3_switch.c` — 無限 A/B ループ（「暴走」）**

| 項目 | 内容 |
|------|------|
| 症状 | ターミナルが `ABABAB...` で埋まる（クラッシュではない） |
| 対策 | `M3_AB_ROUNDS` で打ち切り → `knl_dispatch(..., &tcb_main)` で **main 復帰**（D15） |

**[B6] ビルド環境（WSL）— ツール・標準・ヘッダ**

| 問題 | 対策 |
|------|------|
| `aarch64-none-elf-gcc` 不在 | Makefile で **`aarch64-linux-gnu-` 自動選択** + `check-deps` |
| `-std=c11` で `asm` エラー | **`-std=gnu11`** |
| `.S` + `cpu_attr.h` で `typedef` がアセンブルされる | **`#ifndef __ASSEMBLER__`**（D16） |

**[B7] `mmu.c` — MMIO を Normal + D/I キャッシュ ON**

| 症状 | `Timer OK` の直後に QEMU 終了（`MMU OK` 未到達） |
| 原因 | L1[0]（UART/GIC 帯）が Write-Back 扱い + `SCTLR.C\|I` |
| 対策 | L1[0]=Device、L1[1+]=Normal、**`SCTLR.M` のみ**、`.mmu_bss` 4KB 配置（**検証済** §13.3） |

---

## 12. 実装ツリー評価（第2レビュー → v0.4.1 反映）

**対象**: 本リポジトリ `tk2-aarch64/`（Makefile 付き。`make` / `make run`）

### 12.1 総合評価

| 観点 | 評価 |
|------|------|
| 起動・EL 降下・BSS | **良好**（`reset.S`） |
| VBAR / GIC / Timer | **良好**（`.org` ベクタ、Group0 GIC、D14 タイマ） |
| M3 コンテキスト | **良好**（callee-saved + DAIF マスク、[B4][B5] 修正後 **QEMU 検証済**） |
| M4 MMU | **良好**（§9.13、**QEMU 検証済** §13） |
| 未実装 | **TK2 本体結合**、**Pi DTB**、**PX boot.img** |

致命的バグは **v0.4 時点で解消済み**。[B4] は初回 M3 実行時に発見し v0.5 で修正。詳細ログは §13。

### 12.2 第2レビュー指摘への対応

| # | 指摘 | 対応（v0.4.1） |
|---|------|----------------|
| G1 | `knl_dispatch` のオフセット 112 が死にステータス | **TCB.sp がフレーム先端**。112 は KSP 記録用。無用 `ldr` を削除（D13 コメント） |
| G2 | `timer_on_irq` で CTL 停止中 uart → ドリフト | **TVAL 先頭再武装**（D14） |
| G3 | `knl_dispatch` 中の IRQ でスタック破壊 | **`daifset #0x3` / `daifclr`** を dispatch 内に追加（D13） |
| G4 | `.Lel1_sync` / `.Lel0_sync` TODO | **`kernel_exception.c` + `kernel_syscall.c` + exception.S 実装** |

### 12.3 追加したファイル

| ファイル | 役割 |
|----------|------|
| `kernel/sysdepend/aarch64/Kernel.ld` | リンクスクリプト（Makefile 参照。欠落していた） |
| `kernel_exception.c` | EL1 パニック（ESR/ELR/FAR 表示） |
| `kernel_syscall.c` | EL0 SVC スタブ（`ENOSYS` 返却） |
| `m3_switch.c` | 2 タスク A/B 協調スイッチ |

### 12.4 残タスク（v0.5 時点）

| ID | 内容 |
|----|------|
| M5 | `knl_main` / `tk_cre_tsk` 結合、`aarch64_syscall.h` |
| M6 | `device/rpi4/` + DTB |
| M7 | GICv3（Pi 5） |
| PX | boot.img 別紙 |

---

## 13. QEMU 検証記録（T0）

### 13.1 環境

| 項目 | 値 |
|------|-----|
| ホスト | WSL2 Ubuntu 24.04 または Linux |
| ツールチェーン | `aarch64-linux-gnu-gcc` 13.x（apt） |
| QEMU | `qemu-system-aarch64` 8.x（`qemu-system-arm` パッケージ） |
| 上流 | `TKERNEL2_ROOT` → [tron-forum/tkernel_2](https://github.com/tron-forum/tkernel_2) clone |
| ELF サイズ（参考・M5b） | text≈49K, bss≈2M（カーネルヒープ・スタック含む） |

### 13.2 確認済みコンソールログ（M0〜M3: 2026-05-16）

M1〜M3 は v0.5.0 時点で確認。`board_init` は当時 Timer のみ（MMU 未実装）。

### 13.3 M4 確認ログ（2026-05-17）

```
tk2-aarch64 (QEMU virt)
[board_init] UART OK
[board_init] GIC OK
[board_init] MMU OK
[board_init] Timer OK
[board_init] IRQ enabled
Hello AArch64 TK2
Running at EL1
M1 OK
M4 OK

[M3] context switch (4 rounds A/B)
ABABABAB[M3] done — back in main (switches=8)
Timer ticks continue below.

Idle (WFI). Ctrl+A X to quit QEMU.
tick
…
```

**M4 要点**: L1[0]=Device / L1[1+]=Normal、全 PTE に **NS**、`TCR.SL0=1`（L1 root）、`SCTLR.M` のみ（[B7][B8]）。

### 13.4 既知の運用上の注意

| 現象 | 説明 |
|------|------|
| `Clock skew detected` | `/mnt/c` 上でビルドした際の Windows↔Linux 時刻差。動作には通常影響なし。回避: `~/tk2-aarch64` にコピーしてビルド |
| `File ... modification time in the future` | 同上 |
| `tick` が多い | `timer_on_irq` のデバッグ出力。本番ではマクロで無効化可 |

### 13.5 API 整合（実装メモ）

| シンボル | 実際の引数（AAPCS） |
|----------|---------------------|
| `knl_dispatch` | `x0` = `TSKCTXB *`（`&tcb.sp`）、`x1` = 次タスクの `TSKCTXB *` |
| `knl_task_start_frame` | 戻り値 `x0` = フレーム先頭（`tcb.sp` に格納） |

C 側プロトタイプは `void knl_dispatch(TSKCTXB *cur, TSKCTXB *nxt)` とする（`TSKCTXB **` ではない）。

### 13.6 M5b 確認ログ（2026-05-16）

コマンド: `make clean && make M5B=1 TKERNEL2_ROOT=../tkernel_2 run`（パスは環境に合わせる）。

```
[M5] tk_cre_tsk (dual task)
...
BABABABAB
[task_a] done
[task_b] start
...
[task_b] done
[M5] COMPLETE (returned to idle)
[M5b] init_task done
[M5b] kernel idle (no runnable tasks)
```

**M5b 要点**: 公式 `task.c` / `mutex.c` 等をリンク。ポート `tk_port_api.c` の `tk_ext_tsk`、`cpu_support_tk.S` ディスパッチ、`aarch64_force_dispatch` フック。`TCB_tskctxb=272` は `offset_vals.c` から自動生成。

---

## 14. 仕様書の正本

| パス | 備考 |
|------|------|
| `tk2-aarch64-port-spec.md`（リポジトリ直下） | **正本** — GitHub 上もここだけを更新する |

---

*§9 の参照コードは M1/M2/M3/M4/M5a のベースライン。M5b の実装の正は `kernel/sysdepend/cpu/aarch64/` および `kernel/tk/port/`（v0.8.0）。*
