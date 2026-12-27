# ADR-0248：西洋扩展 45°/22.5° 折叠中点盘

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `ExtendedMidpointDialPosition`、
  `ExtendedMidpointDialContact`、`ExtendedMidpointDialPicture`、
  `ExtendedMidpointDialTreeEntry`、`ExtendedMidpointDialSet` 与
  `midpoint_dial_extended`；复用 `MidpointDialKind` 与
  `MidpointDialOptions`；位于 `qizheng::western` 核心库；不修改
  `midpoint_dial`、`dial90_extended`、`chart_midpoints_extended`、
  `midpoint_aspects_extended`、`hermetic_lots`、`Chart`、星历、盘种、
  应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0210](0210-western-midpoint-dials-45-225.md)、
  [ADR-0245](0245-western-extended-midpoints-with-hermetic-lots.md) 与
  [ADR-0247](0247-western-extended-dial90-midpoint-tree.md) 的后续说明；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0210](0210-western-midpoint-dials-45-225.md) 的 12 锚点
  折叠中点盘、[ADR-0159](0159-western-hermetic-lots.md) 的七赫尔墨斯点、
  [ADR-0245](0245-western-extended-midpoints-with-hermetic-lots.md) 的
  19 锚点扩展锚点与
  [ADR-0247](0247-western-extended-dial90-midpoint-tree.md) 的扩展
  90°盘思路
- 决定：把 45°/22.5° 折叠盘的位置、盘面倍数接触与中点树扩展到 19 个
  扩展锚点，盘面规则、数值精确角表达与排序保持不变

## 背景

[ADR-0210](0210-western-midpoint-dials-45-225.md) 的 `midpoint_dial`
只覆盖十曜、上升与中天共 12 个锚点。项目随后通过 ADR-0245 建立了 19 个
扩展锚点（加入七赫尔墨斯点），ADR-0246 与 ADR-0247 已把扩展锚点接入
中点相位与 90°盘；分量在 45°/22.5° 上的折叠盘仍是 12 锚点。缺口对照
第 21 域仍记录“尚无其他更多锚点等变体”。

本轮新增独立入口：不改变既有 `midpoint_dial`，把同一折叠规则应用到
19 个扩展锚点。

## 决定

1. 新增 `ExtendedMidpointDialPosition`（`point`、`longitude_deg`、
   `dial_position_deg`）、`ExtendedMidpointDialContact`（`first`、
   `second`、`exact_angle_deg`、`separation_deg`、`orb_deg`）、
   `ExtendedMidpointDialPicture`（`focus`、`first`、`second`、
   `exact_angle_deg`、`midpoint_longitude_deg`、
   `midpoint_dial_position_deg`、`separation_deg`、`orb_deg`）、
   `ExtendedMidpointDialTreeEntry`（`focus`、`pictures`）与
   `ExtendedMidpointDialSet`（`dial`、`modulus_deg`、
   `allowed_orb_deg`、`points`、`contacts`、`midpoint_tree`）；`points`
   与 `midpoint_tree` 固定为 19 项。
2. 新增 `midpoint_dial_extended(chart, dial, options)`；盘种复用
   `MidpointDialKind`（`FortyFive`/`TwentyTwoPointFive`），选项复用
   `MidpointDialOptions`（`orb_deg` 默认 1.0°）。
3. 锚点取十曜、上升、中天与 `hermetic_lots(chart)` 的七个赫尔墨斯点；
   要求十曜齐全且本命黄经有限、上升/中天有限，并满足 `hermetic_lots`
   的全部输入要求（七古典行星、上升、宫头覆盖七点、地球定向、真黄赤
   交角与地点；太阳黄纬有限）；`hermetic_lots` 的错误原样传播；七点
   黄经非有限时另返回
   `extended midpoint dial require finite hermetic lot longitudes`；不要求
   速度、其他星体黄纬、相位表或宫头覆盖全部扩展中点。
4. 盘面与接触：
   - 每个锚点的归一化黄经对 45° 或 22.5° 取模得到盘面位置；距模数不足
     1e-9° 时按 0° 处理（与 `midpoint_dial` 相同）；
   - `contacts` 对 `first < second` 的 19 个锚点枚举，黄道间隔（0..180）
     取最近的盘面倍数；同差偏好较小的精确角；偏差不超过 `orb_deg` 时
     记录，`exact_angle_deg` 是数值精确角，不携带 `AspectKind`；
   - `contacts` 按 `first < second` 排列。
5. 中点树：
   - 对每个焦点（19 个锚点）检查不含该焦点的两两锚点对，以较短弧中点
     为被合相点，焦点与中点的间隔按第 4 条的盘面倍数规则匹配；命中时
     生成一条 `ExtendedMidpointDialPicture`，保存焦点、组成锚点、精确角、
     中点黄经与盘面位置、间隔与偏差；
   - `midpoint_tree` 按 `ExtendedMidpointAnchor` 顺序固定 19 个条目；
     每条目的 `pictures` 按 `first < second` 排列，焦点不会出现在生成
     中点的两个锚点中；
   - 同一焦点/锚点对至多一条图像。
6. 不调用星历、不写入 `Chart`、不修改既有 `midpoint_dial`、
   `dial90_extended`、`chart_midpoints_extended`、
   `midpoint_aspects_extended`、`hermetic_lots`、组合中点盘、盘种、界面
   或 LAP；不包含 360°/其他模数、对点独立相位、中点与中点之间的相位、
   宫头触发或解释文本。

## 验证

- 桩测试（太阳 0°、月亮 90°、水星 10°、金星 20°、火星 30°、木星 40°、
  土星 50°、天王/海王/冥王 60/70/80°；真黄赤交角 23.4392911°、视线经时
  0°、赤道地点、上升 100°、中天 10°、宫头从 100° 每 30°）：
  - 45° 与 22.5° 盘均返回 19 个位置、20 个接触与 345 条中点树图像；
    Sun/Moon 接触为 90° 精确角，末接触为 Spirit/Necessity 90°；首图像为
    Sun 焦点对 Mercury/Pluto 的 45° 中点，末图像为 Nemesis 焦点对
    Courage/Victory 的 45° 中点；
  - 海王星 70° 在 45°盘为 25°、在 22.5°盘为 2.5°；冥王星 80° 为
    35°/12.5°；Victory 130° 为 40°/17.5°；
  - 两盘的盘面位置、接触与按焦点过滤的基础 12 锚点树与 `midpoint_dial`
    逐字段一致；
  - 把天王/海王/冥王改为 22.5°/67.5°/112.5° 后，45°盘返回 21 个接触
    与 205 条图像，22.5°盘返回 27 个接触与 239 条图像，且三颗外行星的
    盘面位置在 45°盘为 22.5°、在 22.5°盘为 0°；
  - 将月亮改为 90.4° 后，`orb_deg=0.5` 在两盘均返回 18 个接触与 321 条
    图像：Sun/Moon 接触为 90.4° 精确角（偏差 0.4°），Fortune/Spirit 的
    0.8° 接触被排除，Sun 焦点对 Mercury/Courage 的图像为 44.8° 间隔
    （精确角 45°、偏差 0.2°、中点 315.2°）；`orb_deg=0.1` 返回 4 个接触
    与 86 条图像并排除上述项；
  - 隔离速度与除太阳外黄纬；错误路径覆盖非法盘种、非法容许度、缺
    十曜、十曜黄经非有限、上升/中天非有限、太阳黄纬非有限、地球定向
    非有限、非法地点、宫头非有限与宫头不覆盖七点。
- 真实 DE440s：
  - 以 `hermetic_lots` 与 `Chart` 的十曜、上升/中天重建 19 个锚点；
  - 对 45° 与 22.5° 两盘分别独立重算 19 个盘面位置、全部接触与 19 个
    焦点 × 153 个锚点对的中点树图像，逐字段比较；两盘默认结果非空。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；本轮未改动应用代码，界面与截图未改动；本地 Markdown 链接
  无缺失。

## 来源

- 45°/22.5° 折叠盘位置、盘面倍数接触与中点树规则沿用
  [ADR-0210](0210-western-midpoint-dials-45-225.md)；七赫尔墨斯点沿用
  [ADR-0159](0159-western-hermetic-lots.md)；19 个扩展锚点沿用
  [ADR-0245](0245-western-extended-midpoints-with-hermetic-lots.md)；
  扩展盘思路沿用 [ADR-0247](0247-western-extended-dial90-midpoint-tree.md)；
- 本仓库按既有公开规则与自身 `Chart` 独立计算，不复制任何软件代码、
  数据表、字符串表或资源；不包含其他阿拉伯点、交点、虚点、其他中点
  锚点或 360° 盘变体。
