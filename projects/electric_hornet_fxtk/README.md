# electric hornet (Ajajah!!!) · fxtk 小蜜蜂跳舞 6 原生窗口实时版

实验性“小蜜蜂跳舞”6 窗实时演出（192 BPM）：主舞台跳舞视频序列/矢量关节小蜜蜂、Melody 旋律钢琴卷帘窗、蜂巢六边形频谱窗、BEE CAM 2 副机位/节拍姿势连拍窗、4-3-2-1 倒计时与 Drop 弹窗、底部 192 BPM 节拍能量条。

## 编译与运行
```bash
bash src/build.sh                 # 需要 ~/.venvs/mv/bin/python（首次离线算音频包络缓存）或系统 python 装 librosa
./run_window.sh                   # 静音（内置矢量跳舞小蜜蜂可独立运行）
./run_window.sh --sound           # 有声（自备 48kHz/16bit PCM assets/audio/audio.wav）
bash src/build_win.sh             # MinGW 交叉编译 Windows 单文件 exe（Win32 MCI 原生音频 + 去置顶）
```
说明：仓库不含 AI 生成的舞姿帧序列与音源（可自行通过文生图/图生视频生成 480×270 24fps 的 JPEG 序列放入 `assets/clips/c0/f_0001.jpg...` 热加载，也可放 640×640 黑底舞姿图到 `assets/poses/pose_0.jpg..pose_3.jpg` 用于节拍姿势连拍）。
