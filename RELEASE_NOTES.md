# v1.0.0 — fxtk 多原生窗口实时 MV 三部曲

首个公开源码版本！基于 **fxtk `FXTK_MW`**（一进程一 GL 上下文驱动多扇真实 X11 原生窗口）的**实时桌面多窗口 MV 演出**：不用预渲视频，窗口直接在桌面上排阵、跳动、弹栈与谢幕。

## 包含作品

1. **Mili《world.execute(me); — 桌面即肉身》**（`projects/world_exec_fxtk`）
   - 6 原生窗口：几何版画舞台 / 循环代码 / 参数开关 / 特写版画 / 警报弹窗 / 卡拉 OK 歌词。
   - 终端磷光绿 AI 与万物本色（红番茄、紫茄子、金太阳、暖橘猫）；131.35s `ILLEGAL ARGUMENTS` 首次警报红；Droste 窗中窗递归、窗墙矩阵、心形代数曲线与切线释放、GPU 巨字标语牌。
2. **ilem《勾指起誓 — 无名指金约》洛天依原版**（`projects/gouzhi_fxtk`）
   - 6 原生窗口：信笺舞台 / 信笺手账诗句 / 心动计量 / 信物特写 / 金色契约火漆弹窗 / 宋体卡拉 OK。
   - 玫瑰粉 + 香槟金 + 奶油信纸/深梅夜交替；双环交织相扣、火漆印章压印动画、金色长路透视、几何纸花万花筒、信物收藏墙；181.2s 无缝循环。
3. **《初音未来的消失》多窗口版**（`projects/miku_fxtk`）
   - 6 原生窗口：舞台 / 钢琴卷帘 / 监控终端 / 回忆相框 / 急停弹窗 / 歌词条；两次急停弹窗与逐窗谢幕至纯黑。

## 下载与运行（Linux x86_64）

下载附件 **`fxtk-mv-linux-x86_64-v1.0.0.tar.gz`**（约 1.3 MB，含三个预编译可执行程序与启动脚本，已在无音源干净目录实测直接运行）：

```bash
tar -xzf fxtk-mv-linux-x86_64-v1.0.0.tar.gz
cd fxtk-mv
./world_exec_fxtk/run_window.sh     # 静音开箱即玩，无需任何音频文件
./gouzhi_fxtk/run_window.sh        # 勾指起誓
./miku_fxtk/run_window.sh          # 初音未来的消失
```

- **有声模式**：把你本地合法获取的音源母带（48kHz WAV）放到对应项目的 `assets/audio/master.wav`，再运行 `./run_window.sh --sound`（可加起始秒数，如 `./gouzhi_fxtk/run_window.sh --sound 43.7`）。
- **整组退出**：
  - `world_exec_fxtk` / `gouzhi_fxtk`：任意演出窗口点**右键** / 点窗聚焦后按 **Esc 或 Q** / 终端 **Ctrl+C** / **直接关闭启动终端**。
  - `miku_fxtk`：聚焦后按 **Esc** 或 **Ctrl+C**。

## 版权说明

- 附件与仓库源码**不附带三首原曲音频或歌曲成片 MP4**（Mili / ilem·洛天依·Vsinger / Crypton 等版权归原权利人所有，仅限个人学习与现场非公开欣赏）。
- 代码与脚本以 MIT 许可发布；`fxtk` GUI 框架同样采用 MIT 许可。
