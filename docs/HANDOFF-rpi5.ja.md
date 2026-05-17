# Pi 5 実機検証 — 受け渡しパッケージ（実機なし開発者向け）

**あなた（実機なし）がやること**はビルドと ZIP の渡しだけです。SD へのコピーは **Pi 5 を持つ人** が行います。

---

## 1. 理論上なぜ可能か

| 根拠 | 内容 |
|------|------|
| **ブート方式** | Raspberry Pi 公式と同じ **64bit `kernel8.img`** を `0x80000` にロード（`arm_64bit=1`） |
| **SoC 情報** | UART / GIC の物理アドレスは **Linux `bcm2712.dtsi`**（Pi 5 カーネルと同じ DT）に合わせている |
| **周辺 IP** | PL011 UART + **GIC-400** は Pi 4 実装と同型（`BOARD=rpi4` で既にドライバ共有） |
| **カーネル本体** | M5b（公式 `tkernel_2` + 本ポート）は **QEMU `virt` で実行確認済**（AArch64・MMU・例外・スケジューラ） |
| **残る不確実性** | RP1 の PCIe 窓 MMU マップ、ファームウェア版による `config.txt` 差、GIC PPI 番号 — **実機ログで初めて確定** |

つまり「仕様と既存 bare-metal / DT 知見から **妥当な第一実装**」であり、**動く可能性は高いが未証明**、という位置づけです（[STATUS.ja.md](STATUS.ja.md)）。

---

## 2. 実機なしで作る受け渡し ZIP

```bash
cd tk2-aarch64
export TKERNEL2_ROOT=../B-Free-master/archive/tkernel_2-master   # または ../tkernel_2

make clean
make M5B=1 BOARD=rpi5 TKERNEL2_ROOT="$TKERNEL2_ROOT" handoff-rpi5
```

成果物:

| ファイル | 説明 |
|----------|------|
| `build/rpi5-handoff/kernel8.img` | Pi に置くイメージ |
| `build/rpi5-handoff/config-rpi5-append.txt` | `config.txt` へ追記する行 |
| `build/rpi5-handoff/README-Pi5.ja.md` | [PI5-USER.ja.md](PI5-USER.ja.md) のコピー |
| `build/rpi5-handoff/README-Pi5.en.md` | 英語版 |
| `build/rpi5-handoff/SHA256SUMS` | 改ざん確認用 |
| `build/tk2-rpi5-handoff-YYYYMMDD.tar.gz` | 上記をまとめた ZIP（日付付き） |

**USB メモリ・メール・GitHub Release** などで Pi 側の人に `build/tk2-rpi5-handoff-*.tar.gz` を渡してください。  
**`<BOOTドライブ>` のようなプレースホルダは使いません** — 受け取った人が自分の PC で boot ドライブを開きます。

---

## 3. Pi 5 実機がある人がやること

**手順の正本:** [PI5-USER.ja.md](PI5-USER.ja.md)（ZIP 内の `README-Pi5.ja.md` と同じ）

要約: 展開 → boot に `kernel8.img` → `config.txt` 追記 → シリアル 115200 → ログを Issue へ

---

## 4. よくある誤解

| 誤り | 正しい |
|------|--------|
| WSL で `<BOOTドライブ>` を指定する | 実機・SD が無い環境では **不要**。ZIP を渡すだけ |
| 「Pi 5 対応済」と言える | **ビルド可能・理論上妥当**まで。実機はコミュニティ検証待ち |
| QEMU で Pi 5 を再現できる | **未対応**。検証は `make M5B=1 run`（`virt`） |

---

## 5. 関連ドキュメント

- [PI5-USER.ja.md](PI5-USER.ja.md) — **実機向け使い方**  
- [PI5.ja.md](PI5.ja.md) — 技術メモ  
- [STATUS.ja.md](STATUS.ja.md) — 検証マトリクス  
- [BUILD.ja.md](BUILD.ja.md) — WSL ビルド全般  
