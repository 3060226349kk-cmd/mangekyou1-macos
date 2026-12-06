# 美少女万华镜1 · Mac 原生移植

**简体中文** | [日本語](README.ja.md) | [English](README.en.md)

把 ωstar《美少女万华镜 -被诅咒之传说少女-》（日文原名『美少女万華鏡 -呪われし伝説の少女-』，Artemis 引擎）做成在 Apple Silicon 上原生运行的 macOS 应用：arm64 指令，OpenGL ES 经 ANGLE 转到 Metal，音频走 CoreAudio AudioUnit，不经过 Wine、CrossOver 或 Rosetta。

引擎底座来自 [SIRENA-Core/artemis-compat](https://github.com/SIRENA-Core/artemis-compat)。本仓库在其上完整支持 4 卷 `root.pfs` 分卷链、双 CFF OTF 字体渲染（粗体/常规）、外置 H.264+AAC `.dat` 影片与内外置 Theora `.ogv` + `_m.ogv` 灰度遮罩动画解码、PC 原生存档（`BOWX`/`BOWG`/`BOWS`）与 `ARCV v2` 读写、全 CG 白名单解锁（仅合并 `g.script` 图鉴字段，过滤幽灵槽位），以及原生 Objective-C++/AppKit 外壳。

本仓库**不含任何游戏文件**，请自行购买正版游戏。构建和运行时只原位只读挂载您自己的游戏目录，不会修改原目录。

> 这是非官方移植，与 ωstar（Omega Star）或任何发行方无关。

## 测试环境

| 项目 | 版本 |
|---|---|
| 机型 | Apple M1 Pro（MacBook Pro 16 英寸） |
| 系统 | macOS 27.2.1（26B131） |
| Xcode | 27.2（27B52），Apple clang 21.0.0 |
| Homebrew（仅构建工具） | cmake 4.5.1、ninja 1.13.2 |

## 已测试的游戏版本

《美少女万华镜1》（1280×720 舞台，4 卷 `root.pfs` 分卷链，3 段外置 H.264+AAC `.dat` 影片，7 段外置 + 29 段封包内 `.ogv` 动画）。

| 文件 | SHA-256 |
|---|---|
| `篝之雾枝.exe` | `febac264b2077fd8a09a78a0ef291f498e653850bdc8412382f1ce9670d0fbfe` |
| `root.pfs` | `9685d9a6ad461cf294a618276a87ff70d775eff66d63c0f4b547ae70ea90eedc` |

## 依赖与构建

- 依赖：Xcode（或命令行工具）、`brew install cmake ninja`、`/Applications` 下任一内置 ANGLE 的应用（Chrome/Edge/Electron，或设置 `ANGLE_LIB_DIR`）、首次构建网络下载校验 FFmpeg 7.1.1 与 Khronos 头文件。

```sh
GAME_DIR="/path/to/美少女万华镜1" ./scripts/pipeline.sh
```

- 默认执行 6 阶段可断点续跑流水线并原子安装至 `~/Applications/美少女万华镜1.app`（旧包移入 `~/.Trash` 留作回滚副本；可用 `APP_OUT_DIR` 自定义输出路径）。

## 运行

- 首次启动若未在默认路径（`~/Projects/Gal/美少女万华镜1`）找到游戏，会弹出中文面板选择含 `root.pfs` 的游戏目录。
- 存档、设置、自动备份与日志：`~/Library/Application Support/Mangekyou1/`（`savedata/`、`Backups/`、`Logs/engine.log`；设置 `MANGEKYOU1_HOME` 可隔离测试）。
- 高刷屏（120 Hz ProMotion）默认锁稳 60 FPS；Retina 屏自动启用分档 2× 超采样渲染（`1280×720 → 2560×1440` 离屏 FBO + 200% 双 CFF OTF HiDPI 字体光栅化，20 页字形图集且跨倍率切换保留打字机进度）；刘海屏全屏避让（`⌃⌘F`）；无损 PNG 截图（`⌘S` → `~/Pictures/美少女万华镜1/`）；标准「编辑」菜单；全 CG 解锁严格仅合并 `全CG存档/savedata/saveg.dat` 的 `g.script` 图鉴字段，绝不覆盖进度槽；键位对齐 `csv.advkey`（`Esc`/`Backspace` 独立键码、`F1` 履历、`F2` 菜单、`F3` 自动、`F4` 快进、`F7`/`F8` 存读档、方向键左右快存快读）。

## 致谢与许可证

- [SIRENA-Core/artemis-compat](https://github.com/SIRENA-Core/artemis-compat)、ANGLE（Google）、FFmpeg、Lua 5.1（PUC-Rio）、stb（Sean Barrett）、bc7decomp（Richard Geldreich, Jr.）
- 许可证：[GPL-3.0-or-later](LICENSE)（第三方组件见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)，不涵盖游戏本身）。
