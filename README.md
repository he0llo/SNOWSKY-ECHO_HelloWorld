<h1 align="center">Hello World</h1>
<p align="center"><strong>SNOWSKY (FiiO) ECHO 全尺寸版开源固件 · Open firmware for the full-size SNOWSKY (FiiO) ECHO</strong><br>480 × 222 · Material 3 UI · Firmware 3.0.0</p>
<p align="center">
  <img src="https://img.shields.io/badge/firmware-GPL--3.0--or--later-blue" alt="Firmware: GPL-3.0-or-later">
  <img src="https://img.shields.io/badge/image-HELLOWORLD.IMG-65d6b4" alt="Image: HELLOWORLD.IMG">
  <img src="https://img.shields.io/badge/languages-7-7c6af7" alt="7 built-in languages">
  <img src="https://img.shields.io/badge/author-he0llo-65d6b4" alt="Author: he0llo">
</p>

**Hello World** 是面向全尺寸 **SNOWSKY（FiiO）ECHO**（`480 × 222` / `222 × 480`，RKnano Cortex-M3 双核）的 Material 3 风格开源固件。在保留 Podium / EchoPod 底层音频解码、媒体库、USB DAC、蓝牙与电源管理架构的基础上，全面重构了交互体验、灵动岛、主页卡片、图片查看器与播放界面。

| Home | Now Playing |
|---|---|
| ![Home](site/assets/screens/home.png) | ![Now Playing](site/assets/screens/now-playing.png) |
| **音乐 / 更多 / 设置 侧边栏与可定制卡片** | **圆角封面、格式徽章、进度条与歌词** |

*(Simulator captures, sample library.)*

---

## 核心特性 / Features

- **全局灵动岛（Global Dynamic Island）**
  - 只要播放器当前有选曲（无论播放或暂停），灵动岛都会常驻顶部显示。
  - 任意菜单界面短按 **菜单键** 以浮层卡片形式展开灵动岛（非全屏）：**播放键** 控制播放/暂停，**音量 +/-** 切换上一首/下一首，再次按 **菜单键** 进入「正在播放」歌曲详情，按 **返回键** 收起灵动岛。
- **可定制主页卡片（Home Card Modes）**
  - 在 **设置 → 显示与文字 → 主页屏幕 → 主页卡片** 中可切换 3 种模式：
    - **歌曲信息**：显示当前专辑封面、标题、歌手与进度条。
    - **自定义图片**：在原卡片区域圆角满铺展示自选图片（通过 **主页图片** 或图片查看器设定，保存在 `/.helloworld/home_pic.bin`）。
    - **环形频谱**：实时音频驱动的 24 根径向渐变环形频谱与中心图标圆盘（暂停时自动平滑过渡）。
- **自定义「更多」菜单显示项**
  - 在 **设置 → 显示与文字 → 主页屏幕 → 更多显示** 中可逐项开关「正在播放、播放队列、混音带、收听统计、USB 模式、时钟、图片查看器、有声书、播客」。
  - **混音带默认隐藏**，可按需随时开启。
- **按文件夹浏览的图片查看器（Image Viewer）**
  - 位于 **更多 → 图片查看器**（独立动态模块 `SCREEN_MODULE_GALLERY`），支持从根目录逐级浏览文件夹，自动识别 `.png` / `.jpg` / `.jpeg` / `.bmp`。
  - 内置针对大分辨率 PNG（如 `1600×900`）的单遍流式解码与 200 MHz 加速，防看门狗卡死。
  - 全屏浏览时：音量 +/- 切换上一张/下一张，返回键退回文件夹列表，按 **菜单键**（选图模式下按播放键亦可）直接设为主页图片。
- **优化后的音乐播放界面（Now Playing）**
  - Material 3 氛围渐变背景、圆角抬升封面底座、无边框（Edge-to-Edge）封面支持、音频格式（如 `FLAC · 24-bit · 96 kHz`）胶囊徽章、圆形播放/暂停指示与切歌反馈徽章。
- **开关机体验与系统细节**
  - 修复冷启动开机方式设置，支持 **长按开机 / 点按开机** 切换。
  - 开机阶段高主频预加载存储与专辑封面，延长并重绘开关机环形光晕动效，消除进桌面卡顿。
  - 连接电脑进入 USB 存储模式时，内部存储默认卷标与设备名统一显示为 **`HELLO WORLD`**。
- **完整播放器功能**
  - 支持 FLAC / MP3 / M4A (AAC/ALAC) / Vorbis / Opus / DSD / APE / WMA / WAV / AIFF；封面流、播放队列、10 段图示 EQ 与参量 EQ（PEQ）、ReplayGain、耳机配置、有声书/播客断点记忆、LRC 歌词、USB DAC、蓝牙输出与 7 种内置语言（默认简体中文）。

---

## 固件镜像与刷机 / Firmware Images & Install

| 镜像文件 | 适用场景 | 大小 | Container CRC32 |
|---|---|---|---|
| `HELLOWORLD.IMG` | 已运行 **Hello World** 固件时的常规升级 | 5,242,884 bytes | `0xb0747fe8` |
| `GNARLYR.IMG` | 从 **Gnarlyr** 系统升级到 Hello World 时的过渡升级包（镜像头品牌 `GNARLYR`） | 5,242,884 bytes | `0x3e2659cf` |

### 升级步骤

1. 将播放器通过 USB 连接电脑并选择存储模式。
2. 将对应镜像（`HELLOWORLD.IMG`，若当前在 Gnarlyr 系统则使用 `GNARLYR.IMG`）直接拷贝到**内部存储根目录**（不要改名）。
3. 电脑安全弹出磁盘并断开 USB，播放器会自动校验并安装到试用槽位；按屏幕提示关机重启即完成更新（若新固件启动异常会自动回滚到旧槽位）。
4. 数据目录为 `/.helloworld`。如需显示歌词中内置字库之外的生僻汉字，可将 `extra.font` 放到内部存储 `/.helloworld/fonts/extra.font`。

> 注意：仅可通过 `firmware/tools/make_image.py` 生成的 `.IMG` 镜像刷机，请勿直接使用 `.elf` 或分析产物。

---

## 按键说明 / Key Map

| 按键 | 菜单界面 | 灵动岛展开时 | 正在播放界面 | 图片查看器（全屏） |
|---|---|---|---|---|
| 音量 + / − | 上下移动选项 | 下一首 / 上一首 | 点按：快进/快退，长按：切歌 | 下一张 / 上一张 |
| 播放键 | 打开/切换当前项 | 播放 / 暂停 | 播放 / 暂停 | 选图模式下设为主页图片 |
| 菜单键 | 展开灵动岛（有选曲时） | 打开「正在播放」详情 | 点按：快捷设置，长按：歌词 | 设为主页图片 |
| 返回键 | 返回上一级 | 收起灵动岛 | 退出播放页 | 返回文件夹列表 |

---

## 编译构建 / Build

环境要求：CMake 3.24+、Python 3.12+、`arm-none-eabi-gcc`（ARM GNU 工具链）在 `PATH` 中；构建桌面模拟器还需 SDL2。

```sh
cmake -S firmware --preset release
cmake --build firmware/build/release --parallel 8
```

产物位于 `firmware/build/release/HELLOWORLD.IMG`，构建完成会自动校验 LTO 边界、生成 RKnano CRC 并输出各内存区域与模块占用报告（`size-summary.txt`）。

### 当前 Release 内存占用摘要

| 区域 / 模块 | 已用 | 上限 | 剩余 |
|---|---:|---:|---:|
| Resident Code (`CODE_RAM`) | 157,136 B | 157,292 B | 156 B |
| Static RAM | 270,440 B | 278,528 B | 8,088 B |
| `module extension`（含灵动岛绘制） | 7,772 B | 8,192 B | 420 B |
| `module gallery`（图片查看器 + 流式 PNG/JPEG/BMP） | 32,344 B | 44,032 B | 11,688 B |
| `module settings` | 41,636 B | 44,032 B | 2,396 B |
| `module equalizer` | 41,400 B | 44,032 B | 2,632 B |
| `module playing` | 42,904 B | 44,032 B | 1,128 B |
| `language zh` | 10,795 B | 18,432 B | 7,637 B |

---

## 目录结构 / Repository Map

| 路径 | 说明 |
|---|---|
| `firmware/` | 可移植 C11 固件源码：`src/`、`platform/`（板级驱动、Core 1 解码器、模拟器）、`tests/`、`tools/`、`assets/`、`docs/` |
| `site/` | 项目展示页与截图资源 |
| `tools/` | 根级打包与 RKnano CRC 工具 |
| `tests/` | 主机侧脚本与站点检查 |
| `docs/` | 开发流程、设备协议与文档 |
| `ghidra/` | 固件逆向分析脚本 |

---

## 开源协议与致谢 / License & Credits

- 固件代码采用 **GPL-3.0-or-later** 协议发布，详见 [LICENSE](LICENSE)、[firmware/CREDITS.md](firmware/CREDITS.md) 与 [firmware/UPSTREAM.md](firmware/UPSTREAM.md)。
- 本项目基于 [Podium](https://podium-echo.online) 与 [EchoPod](https://github.com/BasilSkyWalk/echopod) 演进而来；SNOWSKY、FiiO 与 ECHO 商标归其各自所有者所有。
