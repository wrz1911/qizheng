# ADR-0245：西洋含七赫尔墨斯点的扩展中点表

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `ExtendedMidpointAnchor`、
  `kExtendedMidpointAnchorCount`、`ExtendedMidpointPosition`、
  `ExtendedMidpointSet`、`chart_midpoints_extended` 与
  `extended_midpoint_anchor_name`；位于 `qizheng::western` 核心库；
  不修改 `chart_midpoints`、`MidpointAnchor`/`ChartPoint`、
  `hermetic_lots`、`Chart`、星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0160](0160-western-chart-midpoints.md) 的后续说明；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0160](0160-western-chart-midpoints.md) 的独立中点表与
  [ADR-0159](0159-western-hermetic-lots.md) 的七赫尔墨斯点
- 决定：沿用相同较短弧中点规则与宫位判定，在 12 个基础锚点之外加入
  七个赫尔墨斯点，形成 19 个锚点的 171 对扩展中点表；不改既有中点表

## 背景

[ADR-0160](0160-western-chart-midpoints.md) 的中点表覆盖十曜、上升与
中天共 12 个锚点的 66 对，并明确只含这些锚点。缺口对照第 21 域记录
“尚无更多锚点等变体”。项目另有
[ADR-0159](0159-western-hermetic-lots.md) 的 `hermetic_lots`，可给出
福点、精神点、爱欲点、必然点、勇气点、胜利点与复仇点七个赫尔墨斯点的
黄经与落宫。

本轮把这七个点接入中点表：既不改变既有 `chart_midpoints` 的 66 对与
`MidpointAnchor`/`ChartPoint` 的 12 项枚举，也不改变 `hermetic_lots`
的公式，而是增加一个显式的扩展入口。

## 决定

1. 新增 `ExtendedMidpointAnchor`（19 项）：前 12 项顺序与
   `MidpointAnchor` 相同（十曜、上升、中天），随后为福、精神、爱欲、
   必然、勇气、胜利、复仇七个赫尔墨斯点；新增
   `kExtendedMidpointAnchorCount = kBodyCount + 2 + 7`。
2. 新增 `ExtendedMidpointPosition`（与 `MidpointPosition` 同字段：
   `first`/`second`、`direct_longitude_deg`、`opposite_longitude_deg`、
   `direct_zodiac`、`opposite_zodiac`、`direct_house`、`opposite_house`）
   与 `ExtendedMidpointSet`（`positions`）。
3. 新增 `chart_midpoints_extended(chart)`：
   - 取十曜、上升、中天与 `hermetic_lots(chart)` 的七点黄经（19 个）；
   - 要求十曜齐全且本命黄经有限、上升/中天有限、宫头有限；并沿用
     `hermetic_lots` 的全部输入要求（七古典行星、宫头、地球定向、真
     黄赤交角与地点有效）；`hermetic_lots` 的错误原样传播，七点黄经
     非有限时另返回
     `extended midpoints require finite hermetic lot longitudes`；
   - 对每对 `first < second` 按 `ExtendedMidpointAnchor` 枚举序应用与
     `chart_midpoints` 相同的较短弧中点规则（归一化后取平均，差值
     超过 180° 时减 180°，恰为 180° 保留该根；`opposite = direct +
     180°`），返回 19×18/2 = 171 对，并给出两极点黄经、星座/度数与
     按本命宫头判定的落宫；
   - 前 12 个锚点之间的 66 对与 `chart_midpoints` 的对应结果一致，
     其后是与七个赫尔墨斯点的 105 对组合（按 `first` 优先嵌套序与
     基础对交错）。
4. 新增 `extended_midpoint_anchor_name`：前 12 项复用
   `midpoint_anchor_name`，后 7 项复用 `lot_name`；未知枚举值为空。
5. 不写入 `Chart`、不计算中点相位、不修改组合中点盘、既有
   `chart_midpoints`、`MidpointAnchor`/`ChartPoint`、`hermetic_lots`、
   盘种、界面或 LAP；不包含其他阿拉伯点、交点、虚点或中点相位搜索。

## 验证

- 桩测试（太阳 0°、月亮 90°、水星 10°、金星 20°、火星 30°、木星 40°、
  土星 50°、天王/海王/冥王 60/70/80°；真黄赤交角 23.4392911°、视线经时
  0°、赤道地点、上升 100°、中天 10°、宫头从 100° 每 30°）：
  - 19 个锚点名称逐一核对，未知枚举值名称为空；
  - `chart_midpoints_extended` 返回 171 对，首对为升/月对应位置
    （Sun/Moon），末对为 Victory/Nemesis，索引 11 为 Sun/Fortune；
  - 过滤扩展表中两锚点都小于 12 的项，共 66 对，与
    `chart_midpoints` 顺序、极黄经、星座/度数与落宫一致；
  - 具体核对 Sun/Fortune 275°/95°、Asc/Spirit 55°/235°、
    Moon/Eros 100°/280°、Fortune/Spirit 100°/280°；
  - 速度与月亮黄纬非有限不影响结果；
  - 错误路径覆盖缺十曜、十曜黄经非有限、上升/中天非有限、宫头非
    有限、太阳黄纬非有限、地球定向非有限、非法地点与宫头不覆盖。
- 真实 DE440s：
  - 用 `hermetic_lots` 与 `chart_midpoints` 独立取得七点与 66 对基础
    中点，核对扩展表 171 对与首末/索引 11 的顺序；
  - 对全部 171 对独立重算较短弧中点、对点、星座/度数与落宫，逐字段
    比较；并核对基础 66 对与 `chart_midpoints` 一致。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；本轮未改动应用代码，界面与截图未改动；本地 Markdown 链接
  无缺失。

## 来源

- 中点定义与较短弧规则沿用
  [ADR-0160](0160-western-chart-midpoints.md)；七赫尔墨斯点的公式与
  昼夜口径沿用 [ADR-0159](0159-western-hermetic-lots.md)；
- 本仓库按既有公开规则与自身 `Chart` 独立计算，不复制任何软件代码、
  数据表、字符串表或资源；不包含其他阿拉伯点、交点、虚点或中点
  相位搜索。

## 后续

- 扩展中点相位由
  [ADR-0246](0246-western-extended-midpoint-aspects.md) 的
  `midpoint_aspects_extended` 提供；本 ADR 的 19 锚点 171 对位置表与
  名称函数不变。
- 扩展 90°盘与中点树由
  [ADR-0247](0247-western-extended-dial90-midpoint-tree.md) 的
  `dial90_extended` 提供；本 ADR 的 19 锚点 171 对位置表不变。
- 扩展 45°/22.5° 折叠盘由
  [ADR-0248](0248-western-extended-folded-midpoint-dials.md) 的
  `midpoint_dial_extended` 提供；本 ADR 的 19 锚点 171 对位置表不变。
