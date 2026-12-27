# ADR-0276：西洋宫头赤纬与宫头赤纬平行/反平行

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `HouseCuspDeclination`、
  `HouseCuspDeclinationSet`、`house_cusp_declinations(chart)`、
  `HouseCuspDeclinationAspectOptions`、`HouseCuspDeclinationAspect`、
  `HouseCuspDeclinationAspectSet` 与
  `house_cusp_declination_aspects(chart, options)`；不修改 `Chart`、
  既有映点/赤纬 API、应用选择器、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0164](0164-western-antiscia-declination.md) 的宫头赤纬
  口径与赤纬平行/反平行判定、[ADR-0271](0271-western-house-cusp-antiscia.md)
  的宫头前置惯例，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  映点与赤纬领域仍缺的宫头赤纬项
- 决定：新增 `house_cusp_declinations(chart)` 按黄纬 0° 求十二宫头赤纬；
  新增 `house_cusp_declination_aspects(chart, options)` 求十二宫头与
  十二锚点（十曜、上升、中天）的赤纬平行/反平行，默认容许度 1.2°，
  同号（含任一为 0）判平行取 `|cusp − point|`，严格异号判反平行取
  `|cusp + point|`，每 (house, point) 至多一条

## 背景

映点与赤纬领域已有：

- `antiscion_positions(chart)`、`antiscion_contacts(chart, options)`：
  十二锚点的映点/对映点位置与直接接触；
- `house_cusp_antiscia(chart)`：十二宫头映点/对映点（ADR-0271）；
- `antiscion_aspects(chart, options)`：十二锚点对彼此映点/对映点的
  相位（ADR-0272）；
- `house_cusp_antiscion_aspects(chart, options)`：十二锚点对宫头映点/
  对映点的相位（ADR-0275）；
- `declination_positions(chart)`、`declination_aspects(chart, options)`：
  十二锚点的赤纬位置与彼此平行/反平行（ADR-0164）。

赤纬一侧的宫头位置与“宫头对锚点”的平行/反平行仍缺：宫头只有黄经，
调用方若想比较宫头赤纬与行星赤纬必须自行换算。本决定补齐这两个
领域入口，口径与既有赤纬/宫头接口保持一致：宫头黄纬取 0°，同号
（含任一为 0）判平行、严格异号判反平行，默认容许度沿用 1.2°。

## 决定

1. 在 `qizheng/western.hpp` 新增：
   - `HouseCuspDeclination { house; longitude_deg; declination_deg; }`；
   - `HouseCuspDeclinationSet { positions[12]; }`；
   - `house_cusp_declinations(const Chart& chart)`：宫头黄经归一到
     `[0, 360)`，黄纬按 0° 代入 `declination_deg`，使用
     `Chart::orientation.true_obliquity_deg`；
   - `HouseCuspDeclinationAspectOptions { double orb_deg = 1.2; }`；
   - `HouseCuspDeclinationAspect { house; point; kind;
     cusp_declination_deg; point_declination_deg; orb_deg; }`；
   - `HouseCuspDeclinationAspectSet { allowed_orb_deg; aspects; }`；
   - `house_cusp_declination_aspects(chart, options)`：对每个宫头 × 每个
     锚点按赤纬同号/异号判定平行/反平行并算偏差，保留不超过 `orb_deg`
     的项，按 house、point 枚举序。
2. 校验：
   - `house_cusp_declinations` 要求十二宫头黄经有限、真黄赤交角有限且在
     `(0, 90)` 度；
   - `house_cusp_declination_aspects` 另要求 `orb_deg` 有限且非负，并复用
     `declination_positions` 校验十二锚点坐标与真黄赤交角。
3. 边界：不调用星历、不修改 `Chart`、既有映点/赤纬 API、应用界面或
   LAP；不包含宫头之间赤纬平行/反平行、宫头黄纬非零、升落或页面。
4. 测试：桩盘（等宫十二宫头与十二锚点）独立重算十二宫头赤纬，并按
   同样口径枚举默认 1.2°、0.25°、3.0° 三组的宫头赤纬相位，比较数量、
   排序、house、point、kind 与三个赤纬/偏差字段；覆盖宫头 1 与太阳
   平行（偏差 0）和宫头 4 与上升平行；错误路径覆盖负/非有限 `orb_deg`、
   非有限宫头黄经、非法真黄赤交角与非有限锚点黄经。
5. 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档链接
   扫描无缺失，`git diff --check` 通过。

## 后果

- 宫头赤纬位置与宫头对十二锚点的赤纬平行/反平行进入领域层，与既有
  锚点赤纬、宫头映点接口配套；宫头之间的赤纬关系仍未实现。
- 尚未接入 `Chart`、相位表、盘面或 LAP；不引入新的容许度默认值或
  宫头黄纬口径。

## 来源与边界

赤纬公式沿用既有 `declination_deg`（公开球面天文关系
`sin δ = sin β cos ε + cos β sin ε sin λ`）；平行/反平行判定与默认
1.2° 容许度沿用 ADR-0164；宫头黄经来源沿用既有 `HouseCusps`；
不复制第三方代码、表格或数据。
