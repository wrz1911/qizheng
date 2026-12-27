# ADR-0275：西洋宫头映点/对映点相位

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `HouseCuspAntiscionAspectOptions`、
  `HouseCuspAntiscionAspect`、`HouseCuspAntiscionAspectSet` 与
  `house_cusp_antiscion_aspects(chart, options)`；对十二宫头与十二锚点
  （十曜、上升、中天）及两种映点类别求最佳已启用相位；不修改 `Chart`、
  既有映点/赤纬 API、应用选择器、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0164](0164-western-antiscia-declination.md) 的映点/
  对映点定义、[ADR-0271](0271-western-house-cusp-antiscia.md) 的宫头
  映点位置、[ADR-0272](0272-western-antiscion-aspects.md) 的锚点映点
  相位，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “映点与赤纬”
  缺口中的“宫头映点相位”
- 决定：新增 `house_cusp_antiscion_aspects(chart, options)`：对每个
  宫头（1..12）、每个本命锚点（十曜、上升、中天）与两种映点类别，用
  `AspectOrbs`（默认五项主相位、次相位可显式启用）求锚点与宫头映点/
  对映点的最佳相位；每 (house, point, kind) 至多一条，按 house、point、
  `AntiscionKind` 枚举序排列

## 背景

映点与赤纬领域逐步补齐：

- `antiscion_positions(chart)`：十曜、上升、中天的映点/对映点位置；
- `antiscion_contacts(chart, options)`：十二锚点之间的直接接触；
- `house_cusp_antiscia(chart)`：十二宫头的映点/对映点位置（ADR-0271）；
- `antiscion_aspects(chart, options)`：十二锚点对彼此映点/对映点的
  最佳已启用相位（ADR-0272）。

缺口清单仍记录“不含宫头映点相位”。本决定把“锚点与宫头映点/对映点之间的
相位”补齐：宫头为反射点的所有者，十曜、上升、中天为成相锚点；沿用
`AspectOrbs` 的默认主相位、次相位可选、取最小偏差与同差按 `AspectKind`
顺序的规则；不改变既有宫头映点位置、锚点相位或直接接触语义。

## 决定

1. 在 `qizheng/western.hpp` 新增：
   - `HouseCuspAntiscionAspectOptions { AspectOrbs aspect_orbs{}; }`；
   - `HouseCuspAntiscionAspect`：`house`（1..12）、`point`
     （`ChartPoint`）、`kind`（`AntiscionKind`）、`aspect`
     （`AspectKind`）、`reflected_longitude_deg`、`exact_angle_deg`、
     `separation_deg`、`orb_deg`；
   - `HouseCuspAntiscionAspectSet`：`aspect_orbs` 与 `aspects`；
   - `house_cusp_antiscion_aspects(const Chart& chart,
     const HouseCuspAntiscionAspectOptions& options = {})`。
2. 计算规则：
   - 对每个宫头（`Chart::houses.cusp_longitudes_deg[0..11]`，第 1..12 宫）
     × 每个锚点（十曜、上升、中天）× `AntiscionKind::Antiscion`/
     `ContraAntiscion`：
     - `reflected` 为宫头黄经的映点 `(180° − λ) mod 360°` 或对映点
       `(360° − λ) mod 360°`；
     - 用 `AspectOrbs` 中已启用的相位匹配锚点与 `reflected`，取
       `|实际角距 − 精确相位角|` 最小者；同差按 `AspectKind` 顺序取
       前者；
     - 仅当偏差不超过对应容许度时加入结果；每 (house, point, kind)
       至多一条；
   - 结果按 house、point、`AntiscionKind` 枚举序排列。
3. 选项非法、宫头非有限、缺锚点或锚点黄经非有限时返回错误；需要十二
   宫头与十二锚点黄经；不调用星历、不修改 `Chart`、不写入相位/盘种或
   界面；不判断宫头映点之间的相位、宫头与锚点的直接相位、其他宫头
   相位或入相/出相。

## 验证

- `tests/western_test.cpp`：以等宫十二宫头与桩盘 12 锚点，用独立相位表
  重算 12×12×2 组最佳相位，比较默认选项与启用半六合/半刑/补八分相
  （各 1°）后的数量、排序（house、point、kind）、类型、精确角、实际
  角距与 `orb_deg`；
- 错误路径：负次相位容许度、非有限容许度、非有限宫头与非有限锚点黄经；
- 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档链接
  扫描无缺失，`git diff --check` 通过。

## 后果

- 宫头映点/对映点从“位置”（ADR-0271）扩展到“与本命锚点的相位”；
  既有宫头映点、锚点映点相位、赤纬与恒星赤纬 API 不变。
- 尚未接入 `Chart`、相位表、盘面或 LAP；不包含宫头映点彼此相位、宫头
  与锚点直接相位、其他占星点或页面。

## 来源与边界

映点/对映点的至点轴镜像定义来自
[ADR-0164](0164-western-antiscia-declination.md)；宫头映点位置来自
[ADR-0271](0271-western-house-cusp-antiscia.md)；相位种类、容许度默认
与“取最小偏差、同差按 `AspectKind` 顺序”的匹配规则沿用
[ADR-0272](0272-western-antiscion-aspects.md) 及既有 `AspectOrbs`
语义；不引入新的容许度默认值或相位角度。
