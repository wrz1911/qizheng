# ADR-0252：西洋扩展中点与中点相位

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `ExtendedMidpointToMidpointAspect`、
  `ExtendedMidpointToMidpointAspectSet` 与
  `midpoint_to_midpoint_aspects_extended(chart, options)`；复用
  `MidpointToMidpointAspectOptions`；位于 `qizheng::western` 核心库；
  不修改 `midpoint_to_midpoint_aspects`、`chart_midpoints_extended`、
  `midpoint_aspects_extended`、`Chart`、星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0246](0246-western-extended-midpoint-aspects.md) 与
  [ADR-0250](0250-western-midpoint-to-midpoint-aspects.md) 的后续说明；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0245](0245-western-extended-midpoints-with-hermetic-lots.md)
  的 19 锚点扩展中点表、[ADR-0250](0250-western-midpoint-to-midpoint-aspects.md)
  的 12 锚点中点与中点相位，以及 [ADR-0165](0165-western-midpoint-aspects.md)
  与 [ADR-0246](0246-western-extended-midpoint-aspects.md) 的中点相位
- 决定：把 ADR-0250 的中点对中点结构扩展到 19 个扩展锚点（十曜、上升、
  中天与七赫尔墨斯点），比较 171 个扩展中点两两之间的五主相位；共享
  组成锚点默认保留，可显式排除

## 背景

[ADR-0250](0250-western-midpoint-to-midpoint-aspects.md) 补齐了 12 锚点
66 个中点的两两五主相位，但缺口与文档仍记录 19 锚点扩展中点之间的
相位未实现；[ADR-0245](0245-western-extended-midpoints-with-hermetic-lots.md)
已将七赫尔墨斯点引入扩展中点表与扩展中点相位、90°盘和折叠盘。扩展
锚点中点对中点相位使用与 12 锚点相同的较短弧中点与统一五主相位匹配
规则，仅把锚点集合与数量从 12/66 扩到 19/171。

## 决定

1. 复用 `MidpointToMidpointAspectOptions`（`orb_deg` 默认 1.5°，
   `exclude_shared_anchors` 默认 false），不新增选项类型。
2. 新增 `ExtendedMidpointToMidpointAspect`：`first`/`second` 为第一中点
   对锚点、`third`/`fourth` 为第二中点对锚点（各按
   `ExtendedMidpointAnchor` 枚举序，`first < second`、`third < fourth`）；
   保存 `kind`、两 direct 中点黄经、`exact_angle_deg`、
   `separation_deg` 与 `orb_deg`；只比较 direct 极点，不另列 opposite
   极点。
3. 新增 `ExtendedMidpointToMidpointAspectSet`（`allowed_orb_deg`、
   `exclude_shared_anchors`、`aspects`）：`aspects` 按
   `chart_midpoints_extended` 的 171 个中点对顺序两两排列，再按第二
   中点对顺序；每对中点至多一条结果。
4. 新增 `midpoint_to_midpoint_aspects_extended(chart, options)`：
   - 锚点为十曜、上升、中天（各取 `Chart` 当前黄经）与
     `hermetic_lots` 的七个点黄经；较短弧中点规则与
     `chart_midpoints_extended` 相同；
   - 需要十曜、上升/中天黄经有限，并满足 `hermetic_lots` 的全部输入
     要求（七古典行星、宫头、地球定向、真黄赤交角与地点，太阳黄纬
     有限）；`hermetic_lots` 的错误原样传播；
   - 不要求速度、相位表或宫头覆盖全部 171 个中点；不调用星历、不写入
     `Chart`、不修改既有 12 锚点中点间相位、中点表、中点相位或扩展
     中点 API；
   - 不包含 opposite 极点独立行、次相位、宫头/虚点/交点锚点，也不接入
     盘面、界面或 LAP。

## 测试

- 桩测试（`tests/western_test.cpp`）：盘为十曜 0°/90.4°/10°/20°/30°/
  40°/50°/60°/70°/80°、上升 100°、中天 10°、每宫 30° 从 100° 起、
  赤道地点 GAST 0；先核对 `hermetic_lots` 七点为
  190.4°/9.6°/110.4°/280.4°/260.4°/130.4°/240.4°；默认 1544 条、
  首条 Sun/Moon 对 Moon/Nemesis 的 45.2°/165.4° 拱相（精确 120°、
  间隔 120.2°、偏差 0.2°），末条 Eros/Courage 对 Victory/Nemesis 的
  185.4°/185.4° 合相；排除共享 1272 条、首条 Sun/Moon 对
  Mercury/Pluto 的 45.2°/45.0° 合相（偏差 0.2°），逐条核对四个锚点
  互异；`orb_deg=0.5` 1520 条、0.2 为 920/773 条、0.1 为 451/434 条，
  并核对 0.2 边界首条 Sun/Moon 对 Mercury/Courage 的 45.2°/315.2° 刑相
  与 0.1 时 0.2 条目的排除；宫头整体偏移与速度/非太阳黄纬不影响结果；
  错误路径覆盖非法/非有限容许度、缺曜、非有限黄经/上升/中天、非有限
  太阳黄纬与宫头不覆盖七点（`hermetic_lots` 错误传播）。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：以本命 `Chart` 与
  `hermetic_lots` 重建 19 锚点与 171 中点，对默认、排除共享与
  `orb_deg=0.5` 三种选项独立重算全部五主相位并逐字段比较；核对非法
  容许度返回错误。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；本轮未改动应用代码，界面与截图未改动；本地 Markdown 链接
  无缺失。

## 来源与边界

- 沿用 [ADR-0159](0159-western-hermetic-lots.md)（七赫尔墨斯点）、
  [ADR-0245](0245-western-extended-midpoints-with-hermetic-lots.md)、
  [ADR-0165](0165-western-midpoint-aspects.md) 与
  [ADR-0250](0250-western-midpoint-to-midpoint-aspects.md) 的中点与相位
  来源；公开中点概念与中点图像讨论参考
  [Midpoints: Calculation, Dials and Planetary Pictures](https://astrobot.chat/en/library/knowledge/techniques/modern/midpoint_techniques)
  与 [Astrological Association Journal](https://www.astrologicalassociation.com/wp-content/uploads/2021/05/c20203202-1.pdf)；
- 本仓库按自身较短弧中点与统一五主相位规则独立实现，不复制任何软件
  代码、数据表、字符串表或资源。

## 后续

- 扩展中点对中点的 opposite 极点选项由
  [ADR-0254](0254-western-midpoint-to-midpoint-opposite-pole.md) 的
  `include_opposite` 与 `MidpointPole pole` 提供；默认关闭，本 ADR 的
  direct 对 direct 口径不变。
