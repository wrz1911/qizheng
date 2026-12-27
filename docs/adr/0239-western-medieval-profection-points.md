# ADR-0239：西洋中世纪小限整盘旋转点列表

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `MedievalProfectionPoint` 与
  `medieval_profection_points`；位于 `qizheng::western` 核心库；不修改
  `medieval_profection_at`、`medieval_profection_aspects`、`profection_at`、
  `Chart`、星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、相关 ADR 的后续说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0198](0198-western-medieval-profections.md) 的中世纪连续
  度数小限与 [ADR-0238](0238-western-medieval-profection-aspects.md) 的
  精确相位搜索
- 决定：复用 `medieval_profection_at` 的 `shift_deg`，把本命十曜、上升点
  与中天统一按同一连续度数位移旋转，返回按 `ChartPoint` 枚举序排列的
  12 个锚点；不引入新几何、容许度或搜索

## 背景

[ADR-0198](0198-western-medieval-profections.md) 实现了中世纪连续度数
小限的推进位置与年主，并明确不实现“整盘旋转点列表”；该 ADR 只返回
起点（默认上升）推进后的单一黄经，调用方若要把整盘星曜同时旋转需要
自行逐一计算。该类整盘旋转列表是该法在盘面上的常见读法：把本命十曜、
上升与中天的黄经统一加上同一连续度数位移，得到该时刻的推进整盘。

[ADR-0238](0238-western-medieval-profection-aspects.md) 进一步补了推进点
与本命七古典行星的精确相位搜索，但同样没有返回旋转后的整盘点列表。
本轮在二者之上补齐旋转点列表，只做“同一位移逐点相加并归一”，不新增
相位判定、容许度或时间键。

## 决定

1. 新增 `MedievalProfectionPoint`：
   - `point`：本命锚点（`ChartPoint`，即 `MidpointAnchor`），前 10 项
     顺序与 `kBodyOrder` 一致，随后是上升与中天；
   - `natal_longitude_deg`：本命黄经，归一到 `[0, 360)`；
   - `progressed_longitude_deg`：按小限推进后的黄经，即
     `normalize(natal_longitude_deg + shift_deg)`。
2. 新增 `medieval_profection_points(chart, target_jd_tdb, options)`：
   - 先调用 `medieval_profection_at(chart, target_jd_tdb, options)` 求该
     时刻的 `shift_deg`，失败时原样返回其错误（含早于本命、非有限时间/
     选项、非法方向/起点、年龄过大与缺少有限上升等）；
   - 遍历 `kBodyOrder` 的十曜（含天王、海王、冥王），要求十曜齐全且本命
     黄经有限，否则返回 `medieval profection points requires finite
     longitudes for all ten bodies`；
   - 追加本命上升点与中天（`ChartPoint` 的第 10、11 项），两者黄经须
     有限，否则返回 `medieval profection points requires finite ascendant
     and midheaven`；
   - 每个锚点统一加同一 `shift_deg` 并归一到 `[0, 360)`；
   - 结果按 `ChartPoint` 枚举序排列，恰为 12 项（`kChartPointCount`）；
   - 只读取 `chart.request.jd_tdb`、十曜黄经、上升/中天与选项；不读取
     宫头、速度、黄纬、相位、地点或地球定向，不调用星历、不修改 `Chart`。
3. 不旋转十二宫头，也不旋转福点、交点、莉莉丝、近地点、宿命点、中点
   或其他虚点；不含整宫小限年/月/日序号、其他起点体系、其他时间键、
   容许度或解释文本。见
   [ADR-0198](0198-western-medieval-profections.md) 与
   [ADR-0238](0238-western-medieval-profection-aspects.md)。

## 验证

- 桩测试（J2000 盘，十曜黄经 `{60,0,90,150,180,210,240,270,300,330}`、
  上升 350°、中天 10°）：
  - 出生时 12 项、`point` 顺序与 `ChartPoint` 一致，所有点
    `progressed == natal`；
  - 一周年（`target = natal + 365.2422`，位移 +30°）逐点核对
    `progressed = normalize( natal + 30 )`，含 Pluto 330→0、上升
    350→20、中天 10→40；
  - 逆向下 Sun 60→30、上升 350→320；
  - 缺十曜、十曜黄经非有限、上升或中天非有限（含给出显式起点但上升
    非有限）均报错；早于本命、目标非有限、`year_days=0` 沿用
    `medieval_profection_at` 错误；
  - 速度、黄纬、宫头非有限不影响结果。
- 真实 DE440s 测试：
  - 以 `target = natal + 5 × 365.2422` 调用 `medieval_profection_points`，
    核对 12 项、`point` 顺序与 `kChartPointCount`；
  - 用 `medieval_profection_at` 的 `shift_deg` 与 `natal->bodies` /
    上升 / 中天黄经独立重算每点 `natal_longitude_deg` 与
    `progressed_longitude_deg` 并逐字段比较；
  - `Converse` 结果同样为 12 项且 Sun 项推进黄经与顺行不同。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 来源

- 沿用 [ADR-0198](0198-western-medieval-profections.md) 与
  [ADR-0238](0238-western-medieval-profection-aspects.md) 所列中世纪
  连续度数小限公开来源
  （[从星座小限到度数小限](https://sectastrology.com/degree_profections/)、
  [Profections API](https://astrology-api.io/p/profections)、
  [Persian Degree-Based Profections](https://sevenstarsastrology.com/astrological-predictive-techniques-5-persian-degree-based-style-profections/)）；
- 本仓库按既有推进位移与自身 `Chart` 黄经独立实现同一位移的逐点旋转，
  不复制其代码、数据表、字符串表或资源；不包含宫头旋转、其他锚点、
  其他起点体系、其他时间键或盘面/LAP 接入。
