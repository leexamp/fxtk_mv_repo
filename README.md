# fxtk_mv_repo — fxtk 多原生窗口实时 MV 合集

基于 **fxtk** `FXTK_MW`（一进程一 GL 上下文、多扇真实 X11 原生窗口）制作的**实时桌面多窗口 MV 演出工程**。窗口不是视频里画出来的假窗，而是直接在桌面上移动、排阵、跳动的原生窗口；**实时直跑无需预渲染视频，默认静音，可随时整组一键退出**。

本仓库包含三部 fxtk MV 的 C 源码、生成器、文学导演简报与分镜数据：

| 目录 | 曲目 | 窗口编制 | 视觉主题 |
| --- | --- | --- | --- |
| `projects/world_exec_fxtk` | Mili《world.execute(me); — 桌面即肉身》 | 6 原生窗（舞台 / 代码 / 参数 / 特写版画 / 警报 / 歌词） | 终端磷光绿 AI + 万物本色（红番茄、紫茄子、金太阳、橘猫），131.35s 首次警报红、Droste 窗中窗、心形曲线与切线、GPU 巨字标语牌 |
| `projects/gouzhi_fxtk` | ilem《勾指起誓 — 无名指金约》（洛天依） | 6 原生窗（舞台 / 信笺手账 / 心动计量 / 信物特写 / 金色契约弹窗 / 歌词） | 玫瑰粉 + 香槟金 + 深梅夜/奶油信纸交替，火漆印章压印动画，双环交织相扣，衬线宋体卡拉 OK，181.2s 无缝循环 |
| `projects/miku_fxtk` | 《初音未来的消失》多窗口版 | 6 原生窗（舞台 / 钢琴卷帘 / 监控终端 / 回忆相框 / 急停弹窗 / 歌词条） | 苍绿与深色终端面板，窗口阵位跳变与两次急停弹窗、随「さよなら」音节逐窗关闭至纯黑 |

## 快速开始（Release 预编译包）

从仓库 **Releases** 下载 `fxtk-mv-linux-x86_64-v1.0.0.tar.gz`，解压后（Linux x86_64，依赖系统 `libX11/libXi/libXcursor/libGL`，有声模式另需 `ffplay` 和系统 Noto CJK 字体）：

```bash
# 静音直接运行（无需任何音频文件，开箱即玩）
./world_exec_fxtk/run_window.sh
./gouzhi_fxtk/run_window.sh
./miku_fxtk/run_window.sh

# 有声模式：把你自己合法获取的音源母带放到对应项目的 assets/audio/master.wav（48kHz WAV）
./world_exec_fxtk/run_window.sh --sound
./gouzhi_fxtk/run_window.sh --sound 43.7   # 附加参数：起始秒数
./miku_fxtk/run_window.sh --sound
```

### 整组退出（全部演出窗口一起关闭）
- `world_exec_fxtk` / `gouzhi_fxtk`：任意演出窗上**点鼠标右键** / 点窗口聚焦后按 **`Esc` 或 `Q`** / 启动终端按 **`Ctrl+C`** / **直接关闭启动终端**（捕获 `SIGHUP` 自动清理全部窗口并回收 ffplay）。
- `miku_fxtk`：聚焦后按 **`Esc`** 或启动终端 **`Ctrl+C`**（保持该作原始窗口调度逻辑）。

## 从源码编译

依赖：GCC（C99）、`libX11-dev libxi-dev libxcursor-dev libgl1-mesa-dev`、Python 3（重新生成分镜数据时用）。需要本地 **fxtk** 源码树（默认 `/media/user/Data/fxtk-pc-main`，可用环境变量 `FXTK_DIR` 指定，需 v2.5.8+ 支持 `FXTK_MW` 的版本）。

```bash
cd projects/world_exec_fxtk && FXTK_DIR=/path/to/fxtk-pc-main bash src/build.sh
cd ../gouzhi_fxtk          && FXTK_DIR=/path/to/fxtk-pc-main bash src/build.sh
cd ../miku_fxtk            && FXTK_DIR=/path/to/fxtk-pc-main bash src/build.sh
```

## v1.1.0 更新（2026-12-31）

- `world_exec_fxtk` 大幅优化：中文歌词整字弹出、PLATE 随歌词特写卡、标语牌防超框裁切；**只唱一遍不循环**，唱完自动进入 12.5 秒新年寄语终幕后**全窗口自动退出**；按 **`0`** 可随时一键直达新年寄语。新增 **Windows 交叉编译**（`src/build_win.sh` 产出单文件 `world_exec_mw.exe`，Win32 MCI 原生音频 + 自动清除置顶样式）。
- 新增 `projects/dream_away_fxtk`（180 BPM 中文主歌词 6 窗版）、`projects/electric_hornet_fxtk`（实验小蜜蜂跳舞 6 窗版，含旋律钢琴卷帘窗）。
- 新增 `tools/bga_optics/`：WebGL2 光学色散/薄膜干涉材质模块与 BGA 镜头模板。

> 再次提醒：仓库与 Release **均不附带受版权保护的歌曲音源（WAV/MP3）或成片 MP4**。有声运行请本地自备合法音源转为对应文件名（见各项目 README）。

## 关于音源与歌词版权（重要）

仓库与 Release **均不附带三首歌曲的音频文件（`source.wav` / `master.wav`）或成片 MP4**：

- 《world.execute(me);》词曲/原唱 © Mili（音源参考本家 B站 `BV1ds411e7df`）；
- 《勾指起誓》词曲 © ilem，演唱 © 洛天依 / Vsinger（本家 `BV1Jb411U7u2`）；
- 《初音未来的消失》© 原词曲作者与 Crypton Future Media 等权利人。

歌曲录音仅限个人学习与现场非公开欣赏。使用 `--sound` 配乐时请在本地自备合法获取的音源并处理为对应项目的 `assets/audio/master.wav`（48kHz WAV，各项目 `src/` 中的音频准备脚本可用于本地响度限幅）。歌词通过 `assets/lyrics_indexed.json` / `lyrics_lines.txt` 索引加载，版权归原作者。

## 工程经验文档

- `docs/fxtk_window_mv_notes.md`：`FXTK_MW` 编译链接、字体/纹理缓存槽位、驱动 alpha 语义、无边框窗口行为与 X11 抓屏说明。
- 各项目 `README.md` 与 `docs/BRIEF.md`：完整的窗口编制、色彩纪律、文学编排与现场操作说明。
- 本仓库代码以 MIT 许可发布（仅源码部分）；`fxtk` 框架本身亦采用 MIT 许可。
