# 《勾指起誓 — 无名指金约》（fxtk 6 原生窗口实时版）

ilem《勾指起誓》（洛天依 V3 官方原版）的实时多窗口桌面演出。沿用已验证的 **`miku_fxtk` / `world_exec_fxtk` 6 原生窗口架构**（固定尺寸无边框窗 + 8 套桌面阵位 `SP` + `miku_fxtk` 同款 `apply_win_states`），**不输出 MP4、直接运行、默认静音、整组退出**。

文学导演简报见 [`docs/BRIEF.md`](docs/BRIEF.md)；分镜 `assets/storyboard_draft.json`（54 镜，`check_storyboard.py --strict-grid` 0 错误 0 警告，40 句歌词时间覆盖 100%）。

## 1. 直接运行

```bash
cd "/media/user/Data/MV test/projects/gouzhi_fxtk"
./run_window.sh                   # 静音实时 6 窗演出（默认绝不出声）
./run_window.sh --sound           # 有声演出（外部 ffplay 播放 master.wav）
./run_window.sh --sound 43.7      # 从 43.7s 副歌一「靠近一点点」直接开始有声演出
```
也可从工作区根目录执行：
```bash
bash "projects/gouzhi_fxtk/run_window.sh" --sound
```
未编译时自动调用 `src/build.sh`（约 11 秒，临时文件 + 原子改名，程序开着时重编不冲突）。字体默认用系统衬线字体 `NotoSerifCJK-Bold.ttc`（书信请柬质感，可用 `FXTK_FONT` 环境变量覆盖）。

### 整组退出（六窗一起关闭，不做单独关窗；均已实测零残留）
- 任意演出窗口上点 **鼠标右键**；
- 左键点窗口聚焦后按 **`Esc`** 或 **`Q`**；
- 启动终端按 **`Ctrl+C`**（`run_window.sh` 用 `exec` 直接启动 C 程序）；
- **直接关闭启动它的终端窗口**（捕获 `SIGHUP` 自动销毁全部窗口并回收 ffplay）。

聚焦后其它控制：`空格` 暂停/继续、`←`/`→` 前后 5 秒、数字键 `1`–`6` 跳章节（`0s 前奏` / `22s 主歌一` / `43.7s 副歌一` / `90s 主歌二` / `123.1s 契约二` / `157.6s 终副歌`）。全曲循环时长 **181.2s**（音乐在 180.8s 淡出干净，末段画面回落到与第 0 秒一致的深梅夜色，循环播放无缝衔接）。

## 2. 6 个窗口分工与色彩

| 窗口 | 尺寸 | 角色 |
| --- | --- | --- |
| `STAGE` | `1152×648` | 主几何版画舞台：信封展开、信/诗/童话三联画、奇迹星芒、金色弯月星轨、礼盒弹盖喷星、三千世界水滴涟漪、双环阶梯靠近、温暖光晕、坚强多边形护甲、柔软丝带、金色契约双环、牵手长路透视与心形门、几何纸花万花筒、等高线山地图与标记旗、人生分割线与缝合金线、前世回眸弧光、水晶球小世界、四芒星闪亮、平凡素色对照、敏感涟漪、信物收藏墙、契约花环、灯火长廊 |
| `LETTER` | `640×400` | 信笺手账窗：邮票方框 + 邮戳 + 信纸横线，按 `lyrics_indexed.json` 行号索引显示上一句/当前卡拉 OK 句/下一句预告（不硬编码歌词） |
| `PARAM` | `480×300` | 心动计量窗：温暖度 / 柔软度 / 心意靠近 / 契约值四条心形游标进度条（契约值单调累积不回落） |
| `PLATE` | `640×400` | 信物特写版画框：640×400 原生绘制当前信物的特写版画 |
| `VOW` | `760×420` | **金色契约弹窗（对应 miku 急停弹窗机制）**：平时隐藏，三次「交换无名指金色的契约」与契约花环段弹出——香槟金双框契约书 + 相扣双环 + **火漆「契约」圆章压印动画** |
| `LYRIC` | `1280×124` | 底部卡拉 OK 歌词窗：固定 `(320, 944)`，48px 宋体大字逐字填充 + 16px 英文小标签，器乐间奏自动隐藏 |

- **配色**：AI/心意用**玫瑰粉 `#FF6B95`**，契约与星光用**香槟金 `#F2B84B`**，底色在**深梅夜 `#221726`** 与**奶油信纸 `#FFF3E6`** 之间交替制造明暗切点；`尽管我太平凡` 一句刻意切到素粉灰 `pure` 收素，下一句「再柔软/再闪亮」恢复彩色形成情绪落差。水滴保留少量自然清透青（面积 <5%）。
- **母题复现**：三次金色契约镜头用 `reprise_of` 关联，第二、三次金环更大、弹窗回返，第三段终副歌后接 `G_FESTIVAL` 花环新构图。

## 3. 编译与校验复现

```bash
cd "/media/user/Data/MV test"
bash projects/gouzhi_fxtk/src/build.sh
python3 tools/check_storyboard.py projects/gouzhi_fxtk --strict-grid --fps 30
```
- 源码结构：`src/draw_base.h`（基础图元/心形/双环交织/星芒/弯月/蝴蝶结/拍网格）、`src/placards.h`（支持中文 UTF-8 的启动烘焙 GPU 缩放巨字标语牌）、`src/gz_stage.h`（23 套舞台版画）、`src/gz_wins.h`（其余 5 窗绘制）、`src/gz_mw.c`（主循环、阵位、退出清理）、`src/prepare_assets.py` 与 `src/gen_storyboard.py`（数据与分镜生成）。
- 测试纪律：所有开发期测试均通过 `xvfb-run` + `LIBGL_ALWAYS_SOFTWARE=1` 离屏运行，不向扬声器播放音频，不留临时截图/中间帧（离屏 PPM 检查后即刻删除）。fxtk 源仓库（`/media/user/Data/fxtk-pc-main`）只读编译，未做任何修改。

## 4. 版权说明

- **音源**：ilem《勾指起誓》，词曲 ilem，演唱洛天依（VOCALOID V3）。拉取自 B站 UP 主 **ilem 官方投稿** `BV1Jb411U7u2`（`assets/audio/source.wav` 及经响度限幅闭环处理的 `assets/audio/master.wav`）。版权归 ilem 与相关权利人所有，**仅限个人学习交流与联欢会现场非公开演出**；公开上传或商业使用须另行取得授权。
- **歌词**：中文原词整理自公开 LRC（网易云 id=1995758478，40 句有效词），代码与文档不硬编码整段歌词，运行时通过 `LYR_TXT[行号]` 从生成的 `build/gz_data.h` 读取。
- **字体**：系统 `NotoSerifCJK-Bold.ttc`（SIL Open Font License 1.1），不捆绑字体文件。
- **fxtk**：本地 `/media/user/Data/fxtk-pc-main`（MIT）只读使用。
