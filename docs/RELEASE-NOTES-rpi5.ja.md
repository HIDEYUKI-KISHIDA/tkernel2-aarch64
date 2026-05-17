# GitHub Release 用テキスト（コピペ用）

タグ例: `v0.2.2-rpi5-handoff`

---

## Raspberry Pi 5 実機テスト用（プレビュー）

**実機起動は未確認です。** Pi 5 をお持ちの方の協力テスト用パッケージです。

### ダウンロード

`tk2-rpi5-handoff-YYYYMMDD.tar.gz` を展開してください。

### 手順（5 分）

1. microSD の **boot**（FAT32、`config.txt` がある方）を PC で開く  
2. `kernel8.img` を boot 直下にコピー  
3. `config-rpi5-append.txt` の内容を `config.txt` **末尾に追記**（`enable_rp1_uart=1` 必須）  
4. GPIO UART を **3.3V・115200** で PC に接続  
5. 電源 ON → シリアルログを保存  

**詳細:** [docs/PI5-USER.ja.md](PI5-USER.ja.md)（ZIP 内 `README-Pi5.ja.md`）

### 成功の目安

`ABABABABAB` と `[M5b] kernel idle` がシリアルに出ること。

### 結果の共有

成功・失敗どちらでも [Issues](https://github.com/HIDEYUKI-KISHIDA/tkernel2-aarch64/issues) にログ全文を貼ってください。

### QEMU で検証済み

Pi 5 以外の方は `make M5B=1 run`（QEMU virt）でカーネル本体を確認済みです。

---

**免責:** 非公式コミュニティポート。保証なし・研究教育目的。
