# 美少女万華鏡 -呪われし伝説の少女- · Mac ネイティブ移植

[简体中文](README.md) | **日本語** | [English](README.en.md)

ωstar『美少女万華鏡 -呪われし伝説の少女-』（Artemis Engine）の Apple Silicon（arm64 + ANGLE Metal）ネイティブ macOS 移植です。Wine・CrossOver・Rosetta は不要です。

このリポジトリには**ゲームファイルは一切含まれていません**。正規版をご自身で購入のうえご利用ください。

> 非公式の移植です。ωstar（Omega Star）および各販売元とは関係ありません。

## テスト環境 & 対象版

- Apple M1 Pro / macOS 27.2.1 / Xcode 27.2
- 1280×720、4 巻 `root.pfs`、H.264+AAC `.dat` 動画 3 本、`.ogv` 外部 7 本・内蔵 29 本：
  - `篝之雾枝.exe`: `febac264b2077fd8a09a78a0ef291f498e653850bdc8412382f1ce9670d0fbfe`
  - `root.pfs`: `9685d9a6ad461cf294a618276a87ff70d775eff66d63c0f4b547ae70ea90eedc`

## ビルド & 実行

```sh
GAME_DIR="/path/to/美少女万华镜1" ./scripts/pipeline.sh
```

- `~/Applications/美少女万华镜1.app` をアトミック署名インストール（既存アプリは `~/.Trash` へ退避）。
- Retina 環境では自動 2× スーパーサンプリング描画（`1280×720 → 2560×1440` FBO＋200% CFF OTF HiDPI フォント、切替時もタイプライター進行を保持）、ProMotion 120Hz 60fps 固定、ノッチ回避フルスクリーン（`⌃⌘F`）に対応。
- セーブ・設定・バックアップ・ログ：`~/Library/Application Support/Mangekyou1/`（`MANGEKYOU1_HOME` で分離可能）。

## ライセンス

[GPL-3.0-or-later](LICENSE)（[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) 参照、ゲーム本体は対象外）。
