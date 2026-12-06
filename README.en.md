# Bishoujo Mangekyou 1 · Native macOS Port

[简体中文](README.md) | [日本語](README.ja.md) | **English**

A native Apple Silicon macOS port of ωstar's *Bishoujo Mangekyou: Norowareshi Densetsu no Shoujo* (*美少女万華鏡 -呪われし伝説の少女-* / *美少女万华镜1*, Artemis Engine): native `arm64` code, OpenGL ES via ANGLE Metal, and CoreAudio AudioUnit — no Wine, CrossOver, or Rosetta.

Built on [SIRENA-Core/artemis-compat](https://github.com/SIRENA-Core/artemis-compat), supporting the 4-volume `root.pfs` chain, dual CFF OTF fonts (bold/medium), external H.264+AAC `.dat` movies, external + packed Theora `.ogv` and `_m.ogv` alpha masks, native PC (`BOWX`/`BOWG`/`BOWS`) & `ARCV v2` saves, whitelist-only Full-CG unlock (`g.script` only), and a native Objective-C++/AppKit macOS shell.

This repository **contains no game files**. Building and running only read your own game folder in place.

> Unofficial port, not affiliated with ωstar (Omega Star).

## Tested edition

*Bishoujo Mangekyou 1* (`1280×720`, 4 `.pfs` volumes, tested on Apple M1 Pro / macOS 27.2.1 / Xcode 27.2):

| File | SHA-256 |
|---|---|
| `篝之雾枝.exe` | `febac264b2077fd8a09a78a0ef291f498e653850bdc8412382f1ce9670d0fbfe` |
| `root.pfs` | `9685d9a6ad461cf294a618276a87ff70d775eff66d63c0f4b547ae70ea90eedc` |

## Building & Running

```sh
GAME_DIR="/path/to/美少女万华镜1" ./scripts/pipeline.sh
```

- Installs `~/Applications/美少女万华镜1.app` (moving any previous copy to `~/.Trash`). Override with `APP_OUT_DIR`.
- Saves, backups, and logs live under `~/Library/Application Support/Mangekyou1/` (`MANGEKYOU1_HOME` for isolated testing).
- Default 60 fps pacing on ProMotion displays, automatic tiered Retina 2× supersampling (`1280×720 → 2560×1440` internal FBO + 200% dual CFF OTF HiDPI font rasterization with 20-page glyph atlas and typewriter-safe scale switching), notch-safe fullscreen (`⌃⌘F`), lossless PNG screenshots (`⌘S`), standard Edit menu, and full `csv.advkey` bindings.

## License

[GPL-3.0-or-later](LICENSE). Third-party notices in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). Does not cover the game itself.
