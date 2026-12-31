# BGA 光学材质层与光学镜头模块（live_mv 扩展件）

- `optics.js`：WebGL2 物理启发光学着色器（斯涅尔棱镜色散、薄膜干涉泡泡、连续光谱扇、双折射干涉、Voronoi 焦散、3D 二向色晶片）。
- `archetypes_c.js`：4 套 BGA 镜头模板（`optic_hero` / `optic_mask` / `optic_plate` / `chapter_card`）。
- `plan_bga.py`：180 BPM 拍网格十六分切镜规划器（`--grid-step` 配合 `tools/check_storyboard.py` 校验）。

接入 `tools/live_mv`（v1.0 自带版本）的方法：
1. 将 `optics.js` 与 `archetypes_c.js` 拷入 `web/`，在 `main.js` 中 `import { ARCH_C } from './archetypes_c.js'; import { Optics } from './optics.js';`，合并 `const ARCHETYPES = { ...ARCH_A, ...ARCH_B, ...ARCH_C };`，并在 `env` 中加入 `optics: new Optics(1920, 1080)`。
2. `archetypes_c.js` 依赖 `textOf(env, lineIdx, span, override)` 的第四个可选参数（无 `override` 时传 `p.textOverride` 也可直接由 `bgaText` 处理，无需改动 `textOf`）。
