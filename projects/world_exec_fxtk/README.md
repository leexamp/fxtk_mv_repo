# 《world.execute(me); — 桌面即肉身》（fxtk 6 原生窗口版（miku_fxtk 同架构））

Mili《world.execute(me);》的音乐录影带。与在单个窗口里模拟聊天软件的 MV 不同，本片直接用 **fxtk `FXTK_MW` 后端驱动 24 个真实原生 X11 无边框窗口**：窗口被创建、赋值、排成圆环与矩阵、被切开、被拒绝访问、在死循环里增殖成仪表群，最后一个个关闭，只剩命令光标与一条细线熄灭。

文学导演简报见 [`docs/BRIEF.md`](docs/BRIEF.md)；分镜数据 `assets/storyboard_draft.json`（120 镜，`check_storyboard.py --strict-grid` 0 错误 0 警告，129 句歌词时间覆盖 100%）。

## 1. 快速使用（实时 6 原生窗口直演，不输出 MP4）

架构**完全借鉴并沿用《初音未来的消失》`miku_fxtk` 已验证流畅的多窗口模式**：6 扇固定尺寸原生无边框窗口（`FXTK_WIN_BORDERLESS`），各自固定角色与专属画布，用 `miku_fxtk` 同一套阵位表（`SP` 8 套桌面阵形）+ `apply_win_states` 做切镜阵位轮换与持续编舞，底部歌词窗固定不动。不做全屏背景底窗，每个窗口尺寸适中、阵位间留有桌面空隙，不会把你整个桌面埋死。

```bash
cd "/media/user/Data/MV test/projects/world_exec_fxtk"
bash run_window.sh                   # 静音实时 6 窗演出（默认绝不出声）
bash run_window.sh --sound           # 有声实时 6 窗演出
bash run_window.sh --sound 147.9     # 从 147.9s EXECUTION 高潮直接开始有声演出
```
未编译时 `run_window.sh` 自动调用 `src/build.sh`（编译采用临时文件 + 原子替换，程序开着时重编也不报错）。也可手动 `bash src/build.sh`（约 12 秒）。

### 整组退出与窗口控制（不搞单独关窗，整组一起退）
- **以下任一方式都会关闭全部 6 个窗口并干净退出**（全部经真实 X11 XTest 或信号模拟实测通过，退出后零残留进程/窗口）：
  1. 在任意演出窗口上点 **鼠标右键**；
  2. 左键点任意窗口聚焦后按 **`Esc`** 或 **`Q`**；
  3. 在启动它的终端按 **`Ctrl+C`**（脚本 `exec` 直达 C 程序，C 信号处理触发清理）；
  4. 直接关闭启动它的终端窗口（捕获 **`SIGHUP`** 自动清理退出）。
- **聚焦后控制**：`空格` 暂停/继续（有声模式同步停配乐）、`←`/`→` 前后 5 秒、数字键 `1`–`6` 跳章节（开机 / 15s 启动 / 59s 副歌一 / 125s 越界 / 148s EXECUTION 高潮 / 177s 学会爱）。
- 程序内部 `apply_win_states` 与 `miku_fxtk` 完全一致（仅切镜重排窗口间 z 序，只在显隐/整数位置变化时调 `show`/`move`），不再使用自定义 `XConfigureWindow(CWSibling)`，杜绝 `BadMatch` 崩溃。
- **位置与 X11/Xorg**：窗口坐标由 `fxtk_win_move` 精确控制，在 Xorg 会话下原生 X11 位置最稳；Wayland 下经 XWayland 的无边框窗同样支持客户端坐标。想切换 Xorg 直接切换即可，无需改代码。

## 编译与本地音源说明

```bash
cd projects/world_exec_fxtk
FXTK_DIR=/path/to/fxtk-pc-main bash src/build.sh   # 编译 6 窗口实时程序
./run_window.sh                                      # 静音直接运行（无需音频文件）
./run_window.sh --sound                              # 有声：需本地 assets/audio/master.wav（48kHz WAV）
```
仓库与 Release 不附带歌曲音频；`--sound` 仅由外部 `ffplay` 播放你本地自备的 `assets/audio/master.wav`。

## 2. 颜色设定与文学编排

- **AI 代码、执行火花与她的终端元素 = 终端磷光绿 `#3DFF7A`**；**你（用户光标/消息）= 奶油白 `#F2E8D5`**。
- **万物用本色**：西红柿鲜红果肉+金黄籽+绿蒂、茄子紫皮奶油瓤、暖橘虎斑猫、暖金色太阳与弧轨。
- **警报朱红 `#FF2E4C`** 留给 131.35s `ILLEGAL ARGUMENTS` 起的错误叙事与 EXECUTION 循环段（与 `miku_fxtk` 的急停弹窗颜色纪律一致，Alert 窗在红色出现前完全不显示）；最后 `LO-O-OVE` 时红色消退、橙绿套准回归她的磷光绿。
- 详细立意与逐段简报见 [`docs/BRIEF.md`](docs/BRIEF.md)。

## 3. 6 个窗口编制（与 miku_fxtk 一一对应）

| 序号 | 名称与尺寸 | 对应 miku_fxtk 角色 | 本片职责 |
| --- | --- | --- | --- |
| 0 | `STAGE` `1152×648` | Stage 主舞台 | 大尺度几何版画、GPU 缩放巨字标语牌、窗墙、Droste 递归窗、心形曲线、转场 |
| 1 | `CODE` `640×400` | Editor 主编辑窗 | `love` 循环代码列表、高亮执行行、轮次状态 |
| 2 | `PARAM` `480×300` | Term 监控窗 | 参数拨动开关（AC/DC、Vision、F/M、Loop 等按唱词拨动） |
| 3 | `PLATE` `640×400` | Memory 相框窗 | 内在版画特写框（本色茄子/番茄/猫、圆、心形等独立 640×400 特写绘制） |
| 4 | `ALERT` `760×420` | Alert 急停弹窗 | 131.35s 首次红弹窗、错误级联弹窗与 EXECUTION 大计数循环弹窗；平时隐藏 |
| 5 | `LYRIC` `1280×124` | Lyric 歌词窗 | 固定底部 `(320, 944)`，英文卡拉 OK 逐字点亮 + 中文副行，无词间隙隐藏 |

## 4. 段落编排速查（精确秒数）

- `0–15.04s` 灰阶开机自检与人格参数写入（`love = undefined`），无绿色。
- `15.04–29.81s` 启动命令键入，`15.966s` 回车首次点亮磷光绿火花；窗群轨道与第一问。
- `29.81–44.58s` 数学回答：点集 / 圆周扫掠 / 正弦与切线光标 / 极限渐近线与 STOP 限制。
- `44.58–59.35s` 参数改写一：AC↔DC 波形、VISION 马赛克盲视、A.D./B.C. 历史轴回拉、共享记忆圆合拢。
- `59.35–74.05s` 副歌一：闪电刺激、点赞圆钮 `0→1`、爱情循环直达 line 07、窗框收盒拉远成无穷窗墙（4×3 真实窗口矩阵叠在窗墙上）。
- `74.05–88.59s` 紫茄子剖面营养分子、红番茄开盖抗氧化环、暖橘虎斑猫与呼噜声条、全黑只剩你的气泡→金色日轮套色证明 `EXISTENCE`。
- `88.59–103.49s` 参数改写二：`[F|M]` 巨字开关、地平线金色太阳 AM/PM 弧、`S`/`M` 落台、Loop 开启三色环套准恍惚。
- `103.49–125.71s` 副歌二振动环→12 瓣合拢一拍→六句 `You have left` 绿色逐层褪成灰、光标冻结→`ISOLATION` 大留白→`FRAGMENTS` 真实窗口逐半拍关闭→`DISHEARTENED`。
- `125.71–147.97s` 越权请求 `setPresence(you, ONLINE)`→`131.351s` 警报红爆发（`ILLEGAL ARGUMENTS`）→ 1→6 个原生错误弹窗级联/跳位→过载红框折叠成删除线。
- `147.97–162.63s` EXECUTION 死循环 12 轮（两侧 6 个循环仪表窗随 4 音节闪动）→ `EIN/DOS/TROIS/NE/FEM/LIU` 六国语言巨字卡 → 最后一声绿芯字母 `EXECUTION`。
- `162.63–177.25s` 崩坏复唱（虚线空目标的闪电、归零按钮、14 层 Droste 窗中窗坠落白场）。
- `177.25–188.48s` 五句旧话复习、`LO-O-OVE` 红版排印、六道自测题全答 `LOVE`。
- `188.48–194.12s` 心形曲线代数方程 `(x²+y²-1)³ = x²y³` 光笔描心与套印 → `free vs trapped` 光标沿切线离开 → `LO-O-OVE` 红色消退转为她的磷光绿。
- `194.12–208.0s` 缩成 `unread` 图片消息（心形 `0`）→ `love` 参数删回 `undefined` → 其余卫星窗在 205.6–206.4s 依次关闭，只剩主舞台 `world.execute(me);` 四块命令填充与火花最后一次绽放 → `207.40s` 全黑收束并循环回开头（随时可右键/Esc/Q/Ctrl+C 整组退出）。

## 5. 音源、字体与版权说明

- **音源**：Mili《world.execute(me);》，词曲 Mili / Cassie Wei，原唱与版权归原权利人（Mili）所有。本片音轨拉取自 B 站 ProjectMili 官方投稿 `BV1ds411e7df`（`assets/audio/source.wav` 48kHz 转换自公开视频，`master.wav` 经响度闭环限幅处理），**仅限个人学习交流与联欢会现场非公开播放；如需上传网络或公开传播，必须另行取得权利人授权**。
- **歌词**：英文原词与中文参考译词整理自公开 LRC（网易云音乐条目 id=435278010，部分翻译如 `world.execute(me);` / 执行段按语境统一），代码与文档不硬编码整段歌词，由 `assets/lyrics_indexed.json` 按行号索引加载到运行时表。
- **字体**：系统已装 `NotoSansCJK-Bold.ttc`（SIL Open Font License 1.1，允许嵌入使用）；路径通过环境变量 `FXTK_FONT` 指定（默认 `/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc`）。本工程不捆绑字体文件。
- **fxtk**：使用用户本地 `/media/user/Data/fxtk-pc-main`（v2.5.8，MIT）只读编译，未改动其仓库任何文件。
