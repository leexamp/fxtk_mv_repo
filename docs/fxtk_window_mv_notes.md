# fxtk 窗口 MV 路线调研笔记（2026-12-27 只读静默探索）

来源：用户指定工具目录 `/media/user/Data/fxtk-pc-main`（v2.5.8，MIT，C99 GUI 框架，sokol/OpenGL 后端，可选内嵌 Lua 5.4 与 Rust 绑定）。
作者（用户）背景与定位：最初是用户为“没事回忆一下编程乐趣”写的项目，现定位为**完全面向 AI 易用的 GUI 框架**。
用户意图：12.31 联欢会现场除了预渲 MP4，也可以**用窗口实现 MV**（现场选歌/窗口实时演出）。用户明确要求：**探索过程中不要出声**——探索、测试时不往扬声器播放任何音频（不放 `ffplay` 有声播放、`paplay` 等），也尽量不往用户活跃桌面弹窗抢焦点；需要测窗口画面时优先 `xvfb-run` 离屏 X server 跑，并静音/不播放声音。

## 1. fxtk 是什么、与现有 Web 流水线的关系

- 轻量 C99 控件框架：属性宏构造（`fx_button_new(pixel("...","..."), title("..."), call(cb))`），默认 480×272 设计坐标，用 `fx_set_design_pixel(1920,1080)` 或 `(1280,720)` 设定大屏设计画布后等比拉伸到窗口。
- 后端是 sokol(OpenGL) 的轻量窗口壳 `drivers/fxtk_app_sokol.c`，产物是单文件小 exe（~253KiB，只依赖 X11/GL 系统库，无 SDL2 动态库依赖）。
- **它不是视频播放器，也不是通用 WebGL shader 宿主**：没有内置音频/音乐播放 API（音频要靠外部进程播放）；内置 `fx_draw_raymarch(time,x,y,w,h)` 用的是固定光线步进片元着色器 `drivers/raymarch_fs330.h`（由 `tools/gen_raymarch_glsl330.py` 生成），不能直接传我们自己的 GLSL（除非改驱动重编）。
- **两条可行接法**：
  1. **窗口实时矢量/图形 MV（纯 fxtk 画布原生画）**：在 `fx_canvas_new(..., anim(1), call(on_draw))` 里用 `fx_*` 图元实时画。优点：轻量、单文件 exe、不需要浏览器；限制：复杂像素着色器（如我们水墨 Beer–Lambert 宣纸吸收后期）在 fxtk 画布上没有直接对应物，要么预生成纹理贴图模拟，要么走第 2 条。
  2. **fxtk 做“现场选歌与控制台窗口壳” + 画布贴帧**：用按钮/列表做候选歌单点选、进度条、切歌/暂停快捷键；画面通过 ffmpeg 管道解码 MP4/实时渲染帧到内存 RGB 缓冲，填进 `fx_image_t` 后用 `fx_draw_image` 全窗口贴出（或直接 `ffplay`/mpv 独立窗口播放成片、fxtk 只做遥控面板）。适合“现场选歌 → 立即播放/演出”的稳健路线。

## 2. 已核对过的关键 API（来自 SKILL.md 与头文件，非臆造）

- **入口与生命周期**：包含 `fxtk.h`、`fxtk_app.h`、`fxtk_desktop.h`、`fxtk_image.h`；实现 `void fxtk_app_init(void)`（不要写自己的 `main()`，不要写 `app_init()`），可选实现 `void fxtk_app_frame(void)`（每帧 `fx_poll()` 后被调用）与 `const char *fxtk_app_title(void)`、`void fxtk_app_size(int *w, int *h)`。
- **实时画布**：`fx_canvas_new(pixel("0,0","1920,1080"), name("mv"), anim(1), call(on_draw))`；`anim(1)` 每帧重绘回调。回调内 `fx_canvas_size(w,&cw,&ch)` 取画布尺寸，先 `fx_canvas_clear(w, FX_RGB(...))` 清底。
- **绘制原语**：`fx_set_color(c)`、`fx_draw_line`、`fx_draw_rect`/`fx_fill_rect`、`fx_fill_rect_gradient(x1,y1,x2,y2,c1,c2,vertical)`、`fx_fill_rect_round`、`fx_draw_circle`/`fx_fill_circle`、`fx_draw_ellipse`/`fx_fill_ellipse`、`fx_draw_arc`/`fx_fill_arc`、`fx_draw_polygon(pts,n)`/`fx_fill_polygon`（`pts` 为 `int16_t` 的 `x,y` 交错数组，`n` 为点数）、`fx_draw_text_c(x,y,s,fg,FX_TEXT_NOBG)`（`FX_TEXT_NOBG` 表示透明文字底，否则画实色底块）。
- **变换与透明度**：2D 仿射栈 `fx_canvas_push_affine(a,b,c,d,e,f)` / `fx_canvas_pop_affine()`（帧内必须成对平衡）；`FX_RGBA(r,g,b,a)` 真半透明色（`FX_RGB` 的 alpha=0 视为不透明；`FX_RGB(0,0,0)` 对 label 背景是透明哨兵，纯黑填充要写 `FX_RGB(0,0,0)` 用在 fill_rect/canvas_clear 上，label 前景用 `fx_set_color`/`fgcolor` 注意文档说明）。
- **抗锯齿与缓冲**：`fx_set_aa(1)` 开 CPU 画布抗锯齿（开销变大）；`fx_canvas_enable_buf(cv)` 给画布分配离屏像素缓冲。
- **图片/纹理**：`fx_image_create(w,h)` 创建内存图、`fx_image_set_px(im,x,y,color)` 写像素；`fx_image_load(path)` 读图片文件（内置解码器）；`fx_draw_image(im,x,y,dw,dh)` 贴图、`fx_draw_image_rot(im,cx,cy,angle_deg,scale_pct)` 旋转缩放、`fx_draw_image_quad(im,xy8)` 透视贴图、`fx_fill_quad(xy8)` 透视四边形；`fx_svg_load`/`fx_svg_draw` 画 SVG 子集。`fx_image_t` 不随控件自动释放，用完要 `fx_image_free`。
- **时间与输入**：单调时钟 `fx_time_ms()` / `fx_time_us()`（动画计时用它，不用墙钟）；按键 `fx_keyev_t fx_last_key(void)`，结构体 `{char utf8[64]; int key; int down; int mod;}`，`FX_KEY_ESCAPE=27, FX_KEY_RETURN=13, FX_KEY_LEFT=1...`（`mod` bit0=Ctrl, bit1=Shift）。现场可绑：空格暂停/继续、`1–9` 切预选歌、方向键调进度、Esc 退全屏/退出。
- **窗口操作**：`fx_win_set_borderless(1)`、`fx_win_set_always_on_top(1)`、`fx_win_center()`、`fx_win_move(x,y)`、`fx_win_drag_begin()`。**坑：GNOME/Mutter 下 `fx_win_set_borderless` 的 motif hints 常无效**，需用 `fx_win_get_decorated()` 回查；联欢会投屏全屏建议优先测窗口管理器全屏快捷键（如 `xdotool key F11` 或 `wmctrl -r :ACTIVE: -b add,fullscreen`）是否在该机器生效，不要只依赖 borderless。

## 3. 构建方式（已核对 `skills/fxtk-gui/SKILL.md`，本次尚未实际编译/开窗测试）

- 独立单文件脚本编译（推荐，自动找全核心 `.c`，排除旧 SDL 字体 `fxtk_font.c`）：
  `bash /media/user/Data/fxtk-pc-main/skills/fxtk-gui/build_standalone.sh my_mv_app.c`
  等价手工命令：编译参数 `-Icomponents/fxtk -Idrivers -Ithird_party/sokol` 在仓库根目录下展开，链接 `-lX11 -lXi -lXcursor -lGL -ldl -lpthread -lm`。
- Lua 免重编译 runner：`make -C /media/user/Data/fxtk-pc-main/demo-main lua` 后 `./demo-main/fxtk_lua_runner my.lua`（适合快速调界面，现场高频像素绘制还是 C 更快）。

## 4. 现场音频同步建议（探索时严禁开扬声器试音）

- fxtk 自身不出声，配乐用外部播放器子进程：例如 `ffplay -nodisp -autoexit -ss <offset> <wav_or_mp3>` 或 `mpv --no-video --really-quiet ...`；画面时钟用 `fx_time_ms()` 记录起播时刻并定期对齐播放进度（若需精确对时用支持 IPC 的 `mpv --input-ipc-server=/tmp/mv_sock` 查询 `playback-time`）。测试音视频同步时把输出音量设 0 或用 `ffplay -nodisp -f null` 不行，可用 PulseAudio/PipeWire 空 sink（`pactl load-module module-null-sink`）做无声负载测试，验证完卸载模块，绝不打扰用户。

## 5. 多真实窗口（FXTK_MW）实测补充（2026-12-27 已在 projects/miku_fxtk 实测跑通 6 窗渲染与抓屏）

已在 `projects/miku_fxtk` 中实测编译、运行 `FXTK_MW`（`build/miku_fxtk_mw`），并在 `xvfb-run` 无 WM 虚拟屏中通过 `XGetImage` 根窗口抓到了多窗正确叠加的画面。以下是源码/实测确认的要点，后续做多窗口 MV 直接照用：

1. **编译与链接**：全局加 `-DFXTK_MW`（所有核心 `components/fxtk/fxtk*.c` 除 `fxtk_font.c` 外都加），驱动用 `drivers/fxtk_sokol_mw.c` + `drivers/fxtk_sokol_driver.c` + `drivers/fxtk_font_stb.c` + `drivers/fxtk_win.c`，链接 `-lX11 -lXi -lXcursor -lGL -ldl -lpthread -lm`（不需要 `main_sokol.c`/`fxtk_app_sokol.c`，应用自己写 `main`）。`fxtk_win_init()` 内部已完成 `fxtk_font_init` 和 `fx_init`，并关掉了 vsync（文档建议必须关，否则 N 窗串行 Swap 掉到 60/N）。
2. **无边框窗口行为**：`fxtk_win_create_ex(..., FXTK_WIN_BORDERLESS)` 在 Linux 下设置 `override_redirect=True`，**创建时不自动 map**，必须调用 `fxtk_win_show(id, 1)` 才会显示；好处是不受窗口管理器位置摆布，`fxtk_win_move` 的 `(x,y)` 就是精确根桌面坐标，且窗口管理器不会重排层序。
3. **`fxtk_win_show(id,1)` 内部自带 `XRaiseWindow`**：因此只要窗口有显隐切换，就可能打乱 z 序；应用若重排层级，必须在显隐变化后按目标顺序重新 `raise`。所有 `show/move/raise/resize/title` 内部都立即 `XFlush`，无需手动 flush。窗口关闭后 id 槽位可被后续 `create` 复用（`fxtk_win_alive` 判断）。
4. **控件树与画布**：每窗 `fx_root_new()`，建控件前 `fx_root_select(r); fx_parent(r);`；每帧渲染用验证过的 `fxtk_win_begin(id) → fx_root_select(r) → fx_repaint() → fx_poll() → fxtk_win_end(id)`。文字纹理缓存与字号槽是全局共享的（所有窗口共用一个 `fxtk_font_stb` 层）——多窗字色/字号更要遵守固定档位 + 裁剪字效规则。
5. **尺寸不要每帧变**：文档明确每帧 `resize` 会走 24 槽 LRU 画布纹理淘汰浪费带宽；要窗口“舞动”优先用 `move` + `show` + `raise`（本项目 6 个窗口全程固定尺寸，仅按关键帧平滑移动和按拍跳动）。
6. **无截图管道出片**：在应用自己的 `main` 里用 `XOpenDisplay` 打开同一 X server，根背景先 `XSetWindowBackground(root,0)` + `XClearWindow`，每帧渲染完所有可见窗口后 `XSync(cdpy, False)` 再 `XGetImage(root)` 即可抓到所有可见顶层子窗合成后的桌面像素（Xvfb 下实测正确，被遮挡区域为根背景黑色）。转成 BGRA 字节流直接 `fwrite` 进 `ffmpeg -f rawvideo -pix_fmt bgra ... -i pipe:0` 管道编码 MP4，不生成任何中间图片文件，且用固定 `t = t0 + n/fps` 步长保证帧时完全确定、不受软件 GL 渲染快慢影响。
7. **文字坐标注意**：`fx_draw_text_c` 在 sokol 路径按物理像素 1:1 blit 字形纹理（`fx_draw_text_c` 内部不乘设计稿缩放比），所以自绘窗口布局在缩放画布上要统一把位置乘 `s_kx`、字号经固定档位表映射，文字测宽 `fx_text_width` 返回的也是物理像素宽，画进度条下划线时别重复乘缩放。

8. **驱动把顶点 alpha 强制为不透明（重要坑）**：`fxtk_sokol_driver.c` 的 `drv_fill_rect` / `drv_fill_tri` / `drv_draw_line` 内部都写死 `0xFF000000u | (c & 0xFFFFFFu)`，传入 `FX_RGBA(...,a)` 会画成**不透明实色块**（不要用半透明叠层做暗场调光，会盖成实心暗板）。柔光/残影/暗化请在应用内先与背景预混成纯 `FX_RGB` 颜色再下发（文字贴图路径不经过这几个函数，不受此限制，但字色含 alpha 会命中新缓存纹理）。
9. **X11 根抓帧验证可读视频直出**：`main()` 内 `XGetPixel` / `XDestroyImage` 记得包含 `<X11/Xutil.h>`（宏内联，否则每帧 200 万像素走函数调用很慢）；批量模式把整个桌面直接以 BGRA 管道喂给 ffmpeg 编码，无中间 PNG/JPG 落盘，全曲 290s 1080p30 在本机 `LIBGL_ALWAYS_SOFTWARE=1` 下实测约 6–7 分钟渲染完成。
