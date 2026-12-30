# 《初音未来的消失 · fxtk 多真实窗口版》

用 `fxtk` 的多真实窗口后端（`FXTK_MW`，一进程、一个 GL 上下文、N 个原生 X11 窗口）让**窗口本身跳舞讲故事**的《初音未来的消失 -DEAD END-》MV。文学与视觉简报见 `docs/BRIEF.md`。

- 源码与工程独立放在 `projects/miku_fxtk/`（音源自包含拷贝到 `assets/audio/source.wav`，时长 290.133s，BPM 240，`beat_sec=0.25`）。
- **不修改 `fxtk-pc-main` 仓库**：只通过 `-I` 与源码路径引用编译，构建脚本 `src/build.sh` 同时产出单窗口版 `build/miku_fxtk` 和多窗口版 `build/miku_fxtk_mw`。
- **默认静音**：`run_window.sh` 不带 `--sound` 时绝不启动任何音频播放；带 `--sound`（内部设 `MIKU_AUDIO=1`）才会拉起 `ffplay -nodisp` 播放配乐。所有自动化测试均在 `xvfb-run` 离屏显示 + 软件 GL 下运行，不外放声音、不在桌面弹窗。

## 一、六个原生窗口与角色分工

窗口创建时用 `fxtk_win_create_ex(..., FXTK_WIN_BORDERLESS)`（Linux 下为 `override_redirect` 窗口，不受窗口管理器位置摆布，坐标精确），**全程尺寸固定不 resize**（避免每帧换尺寸导致的画布纹理淘汰），叙事只通过 `fxtk_win_show`（开关窗）、`fxtk_win_move`（平滑走位 / 拍点跳动 / 冲击波推开）、`fxtk_win_raise`（按层级分数重排前后遮挡）驱动。

| 窗口 ID | 角色 | 客户区尺寸 | 画面内容与剧情职责 |
| --- | --- | --- | --- |
| `W_STAGE` (0) | 心象主舞台 | 1088×612 (16:9) | 无五官双马尾几何剪影（同根发梢行波、领带与分离袖套、百褶裙阴影线）、胸口红心圆点变质、大葱抛掷、废墟倾倒、镜面双生、Master 手掌、守护光环、高速排印与像素还原。回忆窗/急停窗弹出时退为氛围背景不抢戏。 |
| `W_EDITOR` (1) | 声库编辑器窗 | 920×430 | `MIKU // VOCALOID EDITOR` 窗框、左侧文件列表（随剧情逐个划掉删除：`MEMORY` 剩余容量条同步递减）+ **真实 882 个旋律音符块**的钢琴卷帘 + 实时电平波形。唱完的音符在删除段被逐格抹除。 |
| `W_TERM` (2) | 自检/系统监控终端窗 | 460×360 | 前 23.39s 纯灰度音节自检（70 个“もう”音节点亮 10×7 矩阵与固定日志字符串 `SLOT_xx`）；之后变成系统监控（`STATUS // PLAY / MEM / ERASE / E-STOP / FATAL`、苍绿/朱红状态、BASS/MID/HIGH 三段音频能量条与滚动固定日志）。 |
| `W_MEMORY` (3) | 回忆胶片相框窗 | 500×340 | `MEMORY_001.MOV` 暖米白纸底 + 滚动胶片齿孔 + 双马尾她与**短发人形 Master 剪影**隔光对望。只在回忆段落（60.1–75s、92.48–99.8s）和临别最后几分钟出现。 |
| `W_ALERT` (4) | 系统急停/致命弹窗 | 760×420 | 106.429s 前**绝不显示**。第一次急停满屏红边 + 警示斜纹弹窗砸下；211.168s 第二次急停变成**开裂成三片漂移、半红熄灭的失效弹窗**（`E-STOP OVERRIDE FAILED`）；276.956s 致命错误弹窗。 |
| `W_LYRIC` (5) | 独立卡拉 OK 歌词条窗 | 1180×132 | 日文主词（字号自适应行宽）+ 中文释义 + 底部跟唱进度条。主舞台大字正显示整句日文时，歌词条只显示中文释义不重复。无唱段呼吸间隙自动隐藏让出桌面。 |

## 二、颜色纪律与高潮结构（硬约束）

- **0–23.39s**：纯灰度冷开机（舞台灰剪影从头到脚扫描拼合，终端 70 格矩阵点亮），无一滴苍绿。
- **23.39s**：第 0 句 `(モウ…)` 开唱，全片第一抹苍绿 `#39C5BB` 同时出现在主舞台剪影与卷帘音符上。
- **106.429s 前红色禁令**：代码中所有 `C_ERR` 只出现在 `t >= 106.429` 的分支、急停/致命窗口（按精确 cue 秒数 `s_cues` 触发）和 `t >= E_STOP1_T` 的歌词条下划线/监控条里。
- **高潮递进**：240BPM 最高速告别（120.33s 起 Stage 大字高速切版 + 卫星窗每半秒拍点跳动）；211.168s 第二次急停失效弹窗裂开 → 212s 守护光环窗口重生；228–244s 压缩告别崩坏排印；250.57s `0と1に還元され` 像素掩码逐格擦除她的形体化为 `0/1` 字符流。
- **10 个“さよなら”逐窗关闭（269.2s 起）**：告别音节每响一次都化为主舞台扩散暖白圆环；钢琴编辑器窗在 `s_say[3]`（≈271.49s）关闭，终端监控窗在 `s_say[5]`（≈273.00s）关闭，回忆相框窗在 `s_say[7]`（≈274.55s）最后关闭，歌词窗在 276.75s 隐去；276.96s 致命错误弹窗短促出现后消失，只剩主舞台最后一圈微光环缩成一点，286.25s **所有窗口全部关闭**，纯黑桌面直到结束。

## 三、工程要点（基于 fxtk 源码核实）

- **GPU 批渲染原语**：`fx_fill_rect`、自算坐标的 `fx_fill_triangle` 与凸四边形两三角扇（`fx_fill_polygon` GPU 三角扇）。旋转四边形在 C 内算好顶点，不走 CPU `fx_fill_quad` 单应扫描，也不依赖 `push_affine`（GPU 三角扇快路径不读仿射栈）。
- **驱动 alpha 注意**：fxtk sokol 驱动的 `fill_rect`/`fill_tri`/`draw_line` 把顶点 alpha 强制置 255（`0xFF000000 | (c & 0xFFFFFF)`），所以**不能靠 `FX_RGBA` 画半透明色块**——本项目柔光/残影颜色统一在 C 里先与背景预混成纯 RGB 不透明色（`rgba()` 预混函数与 `shade()` 暗色函数）。
- **文字纹理缓存零颠簸**：`fx_draw_text_c` 的缓存键含字号与前景色（含 alpha）。因此文字只用 7 个固定字号档位（16/22/30/44/64/96/144，`FONT_MAX=8` 内）与固定几种 `FX_RGB` 纯色；字效揭示全部用**自维护的 `fx_set_clip` 裁剪栈**（嵌套转场裁剪与内层文字裁剪互不覆盖），不逐帧改字色/透明度，也不逐字拼接重影。整曲重复字符串（固定日志 `SLOT_00..63`、`"0"`/`"1"` 数字流等）全部预生成，缓存稳定命中。
- **无硬编码歌词**：`prepare_data.py` 将歌词导出为运行时读取的 `assets/lyrics_lines.txt`（制表符分隔日/中，共 95 行），C 按行号读取；分镜 `assets/storyboard.json`（184 镜，平均 1.58s；同一连续终端/胶片/告别屏合并为自然长镜，不做无意义碎片硬切）经 `tools/check_storyboard.py --strict-grid` 校验 0 错误 0 警告。

## 四、构建、现场运行与复现

> 实测补充：成片验收看 `output/verification_mw.json`（`pass` 字段）与 `output/motion_check_mw.json`；`miku_shoushitsu_fxtk_mw_1080p30.mp4` 为 H.264 + AAC，体积约 60–70MB，小于原生视频读取 100MB 上限，可直接用 `ReadMediaFile` 读取视频。

```bash
cd "/media/user/Data/MV test"

# 1. 数据表/分镜生成 + 分镜硬检查
python3 projects/miku_fxtk/src/prepare_data.py
python3 tools/check_storyboard.py projects/miku_fxtk --strict-grid

# 2. 编译单窗口与多窗口两个版本（默认引用 /media/user/Data/fxtk-pc-main，可用 FXTK_DIR 覆盖）
bash projects/miku_fxtk/src/build.sh

# 3. 现场桌面实时窗口演出（默认静音！）
bash projects/miku_fxtk/run_window.sh
# 现场正式演出带声音（拉起外部 ffplay 配乐）：
bash projects/miku_fxtk/run_window.sh --sound
# 现场从指定秒数起播（例如副歌预览）：MIKU_T0=120.3 bash projects/miku_fxtk/run_window.sh --sound
# 交互快捷键：空格/回车 暂停继续（同时暂停/恢复音频进程 SIGSTOP/SIGCONT）；Esc 退出；窗口位置按屏幕分辨率比例缩放。
```

音频母带、无头全曲批量出片与全量验收（零中间帧落盘、全程静音，音频仅编码进文件）：

```bash
# 母带：源 WAV 峰值 1.00003 顶满 0dBFS，loudnorm + 限幅 + 闭环实测 AAC 峰值 ≤0.86 -> assets/audio/master.wav
python3 projects/miku_fxtk/src/audio_master.py

# 无头全曲渲染（约 7 分钟；默认 1920×1080 30fps，产物 output/miku_shoushitsu_fxtk_mw_1080p30.mp4）
bash projects/miku_fxtk/src/render_mw_batch.sh
# 可选环境变量覆盖窗口参数：MIKU_T0（起始秒）MIKU_FPS MIKU_FRAMES MIKU_OUT_MP4

# 全量验收：check_motion 像素指标 + 音画互相关延迟 + 解码 AAC 峰值 + SRT 字幕 -> output/verification_mw.json
python3 projects/miku_fxtk/src/verify_mw.py
```

## 五、素材与版权说明

- 音源与歌词数据沿用工作区 `projects/miku_shoushitsu` 已对齐素材（原曲：cosMo@暴走P《初音ミクの消失 -DEAD END-》feat. 初音ミク，音源来自作者 B 站官方投稿 `BV1sb411M7be`）。
- 画面由代码实时生成，无外部插画素材；字体使用系统 `Noto Sans CJK`（可通过环境变量 `FXTK_FONT` 指定其他字体）。
- 仅限个人学习与 **12.31 联欢会现场非公开演出/播放**；公开上传网络需取得歌曲版权授权。
