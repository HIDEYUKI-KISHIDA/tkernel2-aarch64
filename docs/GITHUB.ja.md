# GitHub への初回アップロード手順

## 事前確認

- [ ] `gemini_inquiry/` / `relit_inquiry/` など調査用フォルダが **含まれていない**
- [ ] `build/` が **コミットされていない**（`.gitignore` 済み）
- [ ] `B-Free-master/` や個人の `tkernel_2` コピーが **含まれていない**
## 1. GitHub で空リポジトリを作る

1. https://github.com/new
2. **Repository name**（URL 用・**スペース不可**）の例:
   - 推奨: `tkernel2-aarch64`
   - 可: `T-Kernel-2.0-aarch64`（ハイフン区切り）
   - **不可**: `T-kernel 2.0 - aarch64`（スペースがあると作成できない）
3. **Description**（任意）: `T-Kernel 2.0 - AArch64 community port (QEMU virt)`
4. **Public**（公開する場合）
5. **Add a README** はオフ（ローカルに README があるため）
6. Create repository

作成後の URL 例: `https://github.com/HIDEYUKI-KISHIDA/tkernel2-aarch64.git`

**表示名について:** リポジトリ一覧に「T-Kernel 2.0 - AArch64」と見せたい場合は、上記 **Description** を書くか、リポジトリページ右上 **About** の歯車から説明文を設定する（URL の名前とは別）。

**ローカルフォルダ名**（例: `tk2-aarch64`）と **GitHub のリポジトリ名**は一致させなくてよい。`git remote` の URL だけ合わせれば push できる。

## 2. ローカルで Git 初期化（初回のみ）

WSL または Linux で:

```bash
cd /path/to/tk2-aarch64

git init
git branch -M main

git config user.name "Hideyuki Kishida"
git config user.email "kishida19002709@gmail.com"
```

（GitHub アカウント **HIDEYUKI-KISHIDA** に登録したメールと一致させる）

## 3. コミット

```bash
git add .
git status    # gemini_inquiry 等が無いことを確認
git commit -m "Initial release v0.1.0 (M5b on QEMU virt)"
```

## 4. リモート追加と push

```bash
git remote add origin https://github.com/HIDEYUKI-KISHIDA/tkernel2-aarch64.git
git push -u origin main
```

HTTPS でパスワードを聞かれたら、GitHub の **Personal Access Token (classic)** を使う（パスワード認証は不可）。

### SSH を使う場合

```bash
# 鍵がある場合
git remote add origin git@github.com:HIDEYUKI-KISHIDA/tkernel2-aarch64.git
git push -u origin main
```

## 5. リリースタグ（任意・推奨）

```bash
git tag -a v0.1.0 -m "M5b: official tkernel_2 on QEMU virt"
git push origin v0.1.0
```

GitHub の **Releases** → **Draft a new release** → tag `v0.1.0` を選び、[docs/RELEASE.md](RELEASE.md) の内容を貼る。

## 2 回目以降の更新

```bash
git add -A
git status
git commit -m "Describe your change"
git push
```

## Windows だけで操作する場合

1. [Git for Windows](https://git-scm.com/download/win) を入れる  
2. `cd C:\Users\...\Desktop\tk2-aarch64`  
3. 上記と同じ `git init` / `add` / `commit` / `push`  

または **GitHub Desktop** で「Add existing repository」→ Publish。

## 注意

- **upstream `tkernel_2` はこのリポジトリに含めない**（ライセンス・サイズ）。README で clone 手順を案内する。
- 仕様書にあったローカル絶対パス（`C:\Users\...`）は公開前に削除済みであること。
