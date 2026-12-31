# v1.1.0 — 跨平台 Windows、自动谢幕新年寄语与 BGA 引擎组件

## 亮点
- `world_exec_fxtk`：视觉修订（整字中文歌词、随句变化的特写卡、防超框）、单次演出后进入 13 秒新年寄语终幕并**自动全窗退出**（墙钟计时 + 音频结束双触发，不受掉帧拖慢影响）；`0` 键一键直达寄语；Windows 原生 exe 交叉编译。
- `world_exec_fxtk`、`dream_away_fxtk`、`electric_hornet_fxtk` 的 Windows 版本均通过 MinGW 单文件编译，使用 Win32 MCI 原生播放本地 WAV，并在创建后清除 `WS_EX_TOPMOST` 非全局置顶（已在 Wine 离屏验证 0 置顶残留、MCI 音频时钟推进与自动退出）。
- 新增 `dream_away_fxtk`（180 BPM 中文歌词驱动 6 窗）与 `electric_hornet_fxtk`（小蜜蜂主题实验 6 窗，含 Melody 钢琴卷帘窗与 JPEG 帧序列视频播放器）。
- 新增 `tools/bga_optics/`：WebGL2 光学材质着色器与 BGA 镜头模板源码。

## 版权与音频
本 Release 不附带任何受版权保护的歌曲音源、成片 MP4 或第三方参考片。运行有声模式时请自行准备合法音源（Linux `world_exec_fxtk` 使用 `assets/audio/master.wav`；`dream_away_fxtk` / `electric_hornet_fxtk` 使用 `assets/audio/audio.wav`；Windows 便携目录内放置同名 `audio.wav`）。代码 MIT，歌曲版权归原权利人。
