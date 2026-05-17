# Raspberry Pi 5 実機 — 使い方（コミュニティ検証用）

**対象読者:** Raspberry Pi 5 実機をお持ちの方（ビルド環境は不要です）

| 項目 | 内容 |
|------|------|
| 状態 | **実験的プレビュー** — メンテナは Pi 5 非所持のため **実機起動は未確認** |
| 目的 | T-Kernel 2.0 AArch64 移植（M5b）を Pi 5 で起動し、ログをプロジェクトに返す |
| 所要時間 | SD 準備 10〜15 分 + 起動・ログ保存 5 分 |

公式 TRON Forum の BSP ではありません。研究・教育目的のコミュニティポートです。

---

## 1. 用意するもの

| 必須 | 説明 |
|------|------|
| **Raspberry Pi 5** | Model B 想定（BCM2712） |
| **microSD** | Raspberry Pi OS 等が入ったカードで可。**FAT32 の boot パーティション**が読めること |
| **電源** | 公式推奨の Pi 5 用 USB-C 電源 |
| **USB シリアル変換** | **3.3V** TTL（5V 専用アダプタは GPIO 破損の恐れ） |
| **Release 資産** | `tk2-rpi5-handoff-YYYYMMDD.tar.gz`（GitHub Releases 等） |

| あると便利 | 説明 |
|------------|------|
| HDMI モニタ | カーネルは主に **シリアル** でログ出力（画面は出ないことが多い） |
| 別 PC | Windows / Linux / macOS いずれも可 |

---

## 2. Release パッケージの中身

ZIP（`.tar.gz`）を展開すると、だいたい次のファイルがあります。

| ファイル | 用途 |
|----------|------|
| `kernel8.img` | SD の boot にコピーするカーネル本体 |
| `config-rpi5-append.txt` | `config.txt` **末尾に追記**する行 |
| `README-Pi5.ja.md` | 本書（または同等の利用ガイド） |
| `SHA256SUMS` | コピー後の確認用（任意） |

### チェックサム（任意）

Linux / WSL:

```bash
cd <展開したフォルダ>
sha256sum -c SHA256SUMS
```

---

## 3. SD カードの準備（手順）

### 3.1 boot パーティションを開く

1. Pi の電源を **切る**
2. microSD を PC に挿す
3. **小さい方の FAT32 ドライブ**（数十〜数百 MB）を開く  
   - Windows: エクスプローラで `boot` や `config.txt` があるドライブ（例: `D:`）  
   - **Linux の root パーティション（ext4）は触らない**

### 3.2 バックアップ（推奨）

boot 内の次のファイルを別フォルダにコピーしておくと安全です。

- `config.txt`
- 既存の `kernel8.img`（あれば）

### 3.3 カーネルを置く

1. 受け取った **`kernel8.img`** を boot パーティションの **直下** にコピー  
2. 同名ファイルがあれば **上書き** でよい

### 3.4 config.txt を編集

1. boot 内の **`config.txt`** をテキストエディタで開く（メモ帳で可）
2. **`config-rpi5-append.txt` の内容をファイル末尾に追記**  
3. 特に次の行が入っていることを確認:

```ini
arm_64bit=1
enable_uart=1
enable_rp1_uart=1
uart_2ndstage=1
kernel=kernel8.img
```

> **`enable_rp1_uart=1` が無いとシリアルが出ない**ことがあります（Pi 5 の 40pin UART は RP1 経由）。

4. 保存して SD を安全に取り外す → Pi に挿し直す

---

## 4. シリアル接続

### 配線（40pin ヘッダ・一般的な UART0）

| Pi 5 GPIO | 接続先（USB シリアル） |
|-----------|------------------------|
| **GND** (例: Pin 6) | GND |
| **TXD** (GPIO14, Pin 8) | **RXD**（アダプタ側） |
| **RXD** (GPIO15, Pin 10) | **TXD**（アダプタ側） |

※ TX/RX は **クロス**（Pi TX → アダプタ RX）

### ターミナル設定

| 項目 | 値 |
|------|-----|
| 速度 | **115200** |
| データ | 8 bit |
| パリティ | なし |
| ストップ | 1 |
| フロー制御 | なし |

**例**

- Windows: [PuTTY](https://www.putty.org/) — Serial, COMx, 115200  
- Linux: `sudo apt install minicom` → `minicom -D /dev/ttyUSB0 -b 115200`  
- macOS: `screen /dev/cu.usbserial-* 115200`

シリアルターミナルを **先に開いてから** Pi の電源を入れると、先頭ログを取りこぼしにくいです。

---

## 5. 起動と成功の目安

1. 配線・ターミナルを確認  
2. Pi 5 に電源投入  
3. 数十秒以内にテキストが流れるか確認  

### うまくいったときの例（目標ログ）

```
tk2-aarch64 (Raspberry Pi 5 / BCM2712)
[board_init] UART OK (RP1 PL011)
[board_init] GIC-400 OK
[board_init] MMU OK
...
ABABABABAB
[M5b] kernel idle (no runnable tasks)
```

`ABABABABAB` は M5b サンプル（2 タスク・ミューテックス）の動作印です。

---

## 6. うまくいかないとき

| 現象 | 確認すること |
|------|----------------|
| **何も出ない** | `enable_rp1_uart=1` / `kernel=kernel8.img` / 配線・COM ポート・115200 / 電源 |
| **`EEEE...` だけ** | 古いイメージの可能性 — Release の新しい `kernel8.img` で再試行 |
| **`!!! KERNEL PANIC !!!`** | **失敗だが有用** — 表示された **EC, ESR, ELR, FAR** をすべてコピー |
| **すぐ再起動ループ** | `config.txt` の追記ミス、`arm_64bit=1` の有無 |
| **HDMI に何も出ない** | 想定内のことが多い（本ポートはシリアル前提） |

元の Raspberry Pi OS 用 `kernel8.img` に戻す場合は、バックアップしたファイルを boot に戻してください。

---

## 7. 結果の報告（協力いただける場合）

以下を [GitHub Issues](https://github.com/HIDEYUKI-KISHIDA/tkernel2-aarch64/issues) に貼ってください（成功・失敗どちらでも歓迎）。

```
## 環境
- ボード: Raspberry Pi 5 Model B（他なら記載）
- 電源: 
- シリアル: （アダプタ名・OS）
- 使用ファイル: tk2-rpi5-handoff-YYYYMMDD.tar.gz
- config.txt: enable_rp1_uart=1 あり/なし

## 結果
- [ ] 起動ログあり
- [ ] ABABABABAB まで見えた
- [ ] KERNEL PANIC

## ログ（起動から電源切るまで全文）
（ここに貼る）
```

ログは **起動直後から** 電源を切るまでをそのまま貼ると助かります。

---

## 8. ソースから自分でビルドする場合（上級者）

Release の `kernel8.img` の代わりに、リポジトリから作れます。

```bash
git clone https://github.com/HIDEYUKI-KISHIDA/tkernel2-aarch64.git
cd tkernel2-aarch64
git clone https://github.com/tron-forum/tkernel_2.git ../tkernel_2

export TKERNEL2_ROOT=../tkernel_2
make M5B=1 BOARD=rpi5 handoff-rpi5
# → build/tk2-rpi5-handoff-*.tar.gz と同内容
```

詳細: [BUILD.ja.md](BUILD.ja.md) / 技術メモ: [PI5.ja.md](PI5.ja.md)

---

## 9. 制限・免責

- **保証なし** — 実験的プレビューです  
- 公式 TRON Forum / Raspberry Pi Ltd のサポート対象外です  
- 軍事用途は想定していません（[INTENT.ja-en.md](INTENT.ja-en.md)）  
- 検証状況一覧: [STATUS.ja.md](STATUS.ja.md)

---

## 関連リンク

| 文書 | 内容 |
|------|------|
| [PI5.ja.md](PI5.ja.md) | アドレス表・技術メモ |
| [STATUS.ja.md](STATUS.ja.md) | QEMU 済 / Pi 未実機の整理 |
| [RELEASE.md](RELEASE.md) | リリースノート（英語） |
