# Dream Away (feat. Yukacco) · fxtk 6 原生窗口实时版

DJ Noriken & DJ Genki《Dream Away (feat. Yukacco)》的 6 原生无边框窗口实时 MV（180 BPM 校准拍网格、中文意译主歌词 + 日语副行、联唱联动排布与底鼓跳动、非置顶与整组退出）。

## 编译与运行
```bash
bash src/build.sh                 # 需本地 fxtk 源码（FXTK_DIR 指定路径）与 Python（生成数据头文件）
./run_window.sh                   # 默认静音预览
./run_window.sh --sound [起始秒]  # 带配乐（需自备 assets/audio/audio.wav，48kHz/16bit PCM WAV）
```
Windows 交叉编译：`bash src/build_win.sh`（生成单文件 `electric_...` 同架构 exe，Windows 端用系统 MCI 原生播放同目录 `audio.wav` 并自动去除 `WS_EX_TOPMOST` 置顶样式）。
