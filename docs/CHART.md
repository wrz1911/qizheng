# 最小排盘对象

本文记录 `qizheng_core` 当前的最小排盘对象：十一曜位置、十二人事宫、
命宫/命度、身宫/身度、庙旺与大限起岁。它还不是完整应用层，也不包含大限
时间轴或完整盘面。

## 公共 API

- `ChartBody`：七政四余的十一曜，顺序为日、月、水、金、火、木、土、
  罗睺、计都、月孛、紫气（炁）。
- `chart_body_name(body)`：单字简称。
- `branch_ruler(branch)`：十二宫支主星（宫主）查表，返回土、土、木、
  火、金、水、日、月、水、金、火、木；无效宫支返回空值。映射与来源见
  [ADR-0058](adr/0058-branch-rulers-and-ring-labels.md)。
- `mansion_ruler(mansion)`：二十八宿的宿度主（木、金、土、日、月、火、
  水）查表，如角木、亢金、房日、心月；无效宿返回空值。应用把宿名与
  度主连写显示，映射见
  [ADR-0067](adr/0067-qizheng-mansion-ruler-labels.md)。
- `life_self_summary(chart)` / `PalaceDegree` / `LifeSelfSummary`：
  独立汇总命宫/身宫的宫支、宫支阴阳、宫主（命主/身主）、命度/身度与
  度主；只读 `Chart`，不重新排盘。字段与坐标口径见
  [LIFE.md](LIFE.md) 与 [ADR-0195](adr/0195-qizheng-life-self-summary.md)。
- `JiduModel::TrueNode`（默认）/ `MeanNode` / `MeanApogee`：计都口径；
  前两者详见 [ADR-0002](adr/0002-four-remainders.md)，`MeanApogee` 取月
  平均远地点（与月孛同度，罗睺为其对宫）见
  [ADR-0290](adr/0290-qizheng-jidu-mean-apogee-model.md)；另有
  `ChartOptions::swap_luohou_jidu`（默认 `false`，为真时交换罗睺/计都）
  与 `YuebeiModel::MeanApogee`（默认）/ `TrueApogee`（月孛真/平远地点）
  两个显式流派开关，见
  [ADR-0291](adr/0291-qizheng-swap-luohou-jidu-and-yuebei-models.md)。
- `SelfPalaceModel::Moon`（默认太阴为身）/ `HourToYou`（生时逆数至酉）：
  身宫取法，详见 [SELF.md](SELF.md) 与
  [ADR-0005](adr/0005-self-palace-and-degree.md)。
- `ChartOptions`：宿制、计都口径与身宫取法。
- `ChartRequest`：要求**分别**给出 TDB 儒略日、UT1 儒略日和时支；
  不使用同一个时间值替代。时支由应用或输入层决定。
- `LimitStart` / `limit_start` / `limit_years` / `kLimitHouseOrder`：
  大限起岁与命宫以后十一段年数，口径见 [LIMITS.md](LIMITS.md)。
- `build_chart(provider, request)`：由 `EphemerisProvider` 计算星曜，
  返回 `Chart`；`Chart` 保存请求、11 个星曜位置、命宫/命度、身宫/身度与
  大限起岁。

`ChartBodyPosition` 包含：

- `body`；
- `ecliptic_longitude_deg`：非紫气星曜的视黄经或月球交点/远地点黄经；
  紫气没有实测黄经，此字段为空；
- `mansion`：授时历黄道宿度上的位置；
- `palace`：十二宫宫支。
- `house`：所在的人事宫；由 `palace` 与命宫按 `house_of` 求得，
  见 [HOUSES.md](HOUSES.md)。
- `dignities`：庙旺六状态集合；由 `body` 与 `palace` 查
  [DIGNITY.md](DIGNITY.md) 表求得，多个状态全部保留；不包含按宿度判定
  的“殿”，需要时调用带 `Mansion` 的 `dignity_set` 重载。

## 计算顺序

1. 日、月、水、金、火、木、土：调用 provider 的
   `apparent_geocentric_ecliptic`（TDB）。
2. 月球交点与远地点：调用 provider 的 `lunar_points`（TDB）。
   - `jidu_model` 决定基础点：`true_node_deg`、`mean_node_deg`（ADR-0002）
     或 `MeanApogee` 模型的 `mean_apogee_deg`（ADR-0290）；
   - 默认计都取基础点、罗睺为其对宫；`swap_luohou_jidu = true` 时罗睺取
     基础点、计都为其对宫（ADR-0291）；
   - 月孛由 `yuebei_model` 决定：`MeanApogee`（默认）取
     `mean_apogee_deg`，`TrueApogee` 取 `true_apogee_deg`；独立于计都
     模型与互换开关（`MeanApogee` 计都默认下二者同度）。
3. 紫气：按 UT1 儒略日调用 `ziqi_position`。
4. 所有非紫气星曜的宿度与宫支，按 `MansionOptions` 在授时历宿度尺上定位；
   紫气直接使用 `ziqi_position` 返回的宿度与宫支。
5. 命宫/命度：以太阳的宿度、太阳宫支和请求中的时支调用
   `life_degree`。
6. 大限：以命宫/命度调用 `limit_start`，填入 `Chart::limit`。
7. 身宫/身度：以太阴的宿度、太阴宫支、请求中的时支与
   `ChartOptions::self_palace_model` 调用 `self_point`；身度始终取太阴
   宿度，身宫按显式取法。
8. 人事宫：以每个星曜的宫支和命宫调用 `house_of`，填入
   `ChartBodyPosition::house`。
9. 庙旺：以每个星曜的宫支调用两参数 `dignity_set`，填入
   `ChartBodyPosition::dignities`。

## 输入与边界

- 星历位置使用 TDB；紫气公式使用 UT1。`Chart` 本身只接受显式 TDB/UT1；
  调用方可用 `time.hpp` 的 `ut1_jd_from_civil` 从 UTC 按 ΔT 年表模型求
  UT1。`Chart` 不处理时区/夏令时。
- 排盘不计算大限时间轴、行限、星格；身宫只实现太阴为身与生时
  逆酉两法，日没/月出法未实现。
- 化曜不进入 `Chart`；它需要显式年柱、节气月支与命宫支，由独立的
  [HUAYAO.md](HUAYAO.md) API 计算。
- 宫支主星提供查表；命主/身主由 `life_self_summary` 汇总宫主得到，
  命度主/身度主取宿度主；财主/官主等其他宫主关系、宫位强弱、五行
  生克与庙旺加权尚未实现。
- 神煞不进入 `Chart`；它需要显式年干/年支、节气月支与时支，由独立的
  [SHENSHA.md](SHENSHA.md) API 计算。
- 大限起岁只用命宫与命度；命度越出命宫界时的取模口径见
  [LIMITS.md](LIMITS.md)。
- 庙旺是直接查表；不设状态优先级，不根据庙旺数量或五行加权，也不参与
  大限、恩难等后续推导。
- 紫气没有实测黄经；因此 `ChartBodyPosition` 对紫气使用
  `std::optional<double>` 的空值。它的宿度和宫支仍由授时历宿度尺计算。
- `Chart` 保存请求（含 TDB/UT1、时支、宿制、计都口径与身宫取法）、11 个位置、
  命宫命度、身宫身度与大限起岁，
  便于追溯。

## 验证

- `qizheng.chart` 使用测试用 provider，核对十一曜顺序、日/月/五星位置、
  真/平均交点与月远地点计都口径、罗睺对宫及互换开关、月孛平/真远地点、
  紫气、命宫命度、身宫身度、
  大限起岁、庙旺、人事宫、十二宫支主星与二十八宿度主映射、命身宫度
  摘要（含宫支阴阳、命主/身主/度主与生时逆酉身宫）、无效输入与错误传播。
- `qizheng.chart_jpl` 使用本机 `de440s.bsp`，在 JD 2461000.5 构建排盘，
  与 provider 的视位置、交点/远地点和 2025 年太阳/命宫/身宫结果核对，
  并核对真实盘上的命身宫度摘要；没有数据时该测试按 77 跳过。

## 尚未完成

- 完整盘面与规则；
- 日落/月出等依赖地点的身宫法；
- 四余其他历史变体（月孛以外的远地点/交点变体等）；
- IERS EOP/DUT1（UTC→UT1 的 ΔT 模型见 ASTRONOMY.md）；
- 应用内输入与盘面交互。
