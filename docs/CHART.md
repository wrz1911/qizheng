# 最小排盘对象

本文记录 `qizheng_core` 当前的最小排盘对象：十一曜位置、十二人事宫与
命宫/命度。它还不是完整应用层，也不包含身宫、大限或盘面。

## 公共 API

- `ChartBody`：七政四余的十一曜，顺序为日、月、水、金、火、木、土、
  罗睺、计都、月孛、紫气（炁）。
- `chart_body_name(body)`：单字简称。
- `JiduModel::TrueNode`（默认）/ `MeanNode`：计都口径，详见
  [ADR-0002](adr/0002-four-remainders.md)。
- `ChartOptions`：宿制与计都口径。
- `ChartRequest`：要求**分别**给出 TDB 儒略日、UT1 儒略日和时支；
  不使用同一个时间值替代。时支由应用或输入层决定。
- `build_chart(provider, request)`：由 `EphemerisProvider` 计算星曜，
  返回 `Chart`。

`ChartBodyPosition` 包含：

- `body`；
- `ecliptic_longitude_deg`：非紫气星曜的视黄经或月球交点/远地点黄经；
  紫气没有实测黄经，此字段为空；
- `mansion`：授时历黄道宿度上的位置；
- `palace`：十二宫宫支。
- `house`：所在的人事宫；由 `palace` 与命宫按 `house_of` 求得，
  见 [HOUSES.md](HOUSES.md)。

## 计算顺序

1. 日、月、水、金、火、木、土：调用 provider 的
   `apparent_geocentric_ecliptic`（TDB）。
2. 月球交点与远地点：调用 provider 的 `lunar_points`（TDB）。
   - 计都取 `true_node_deg` 或 `mean_node_deg`；
   - 罗睺为计都对宫（加 180 度）；
   - 月孛取 `mean_apogee_deg`。
3. 紫气：按 UT1 儒略日调用 `ziqi_position`。
4. 所有非紫气星曜的宿度与宫支，按 `MansionOptions` 在授时历宿度尺上定位；
   紫气直接使用 `ziqi_position` 返回的宿度与宫支。
5. 命宫/命度：以太阳的宿度、太阳宫支和请求中的时支调用
   `life_degree`。
6. 人事宫：以每个星曜的宫支和命宫调用 `house_of`，填入
   `ChartBodyPosition::house`。

## 输入与边界

- 星历位置使用 TDB；紫气公式使用 UT1。当前库不把 UTC 自动转换为
  UT1，也不处理时区/夏令时。
- 排盘不计算身宫/身度、大限、庙旺、神煞、化曜、星格。
- 紫气没有实测黄经；因此 `ChartBodyPosition` 对紫气使用
  `std::optional<double>` 的空值。它的宿度和宫支仍由授时历宿度尺计算。
- `Chart` 保存请求（含 TDB/UT1、时支、宿制、计都口径）和 11 个位置，
  便于追溯。

## 验证

- `qizheng.chart` 使用测试用 provider，核对十一曜顺序、日/月/五星位置、
  真/平均计都口径、罗睺对宫、月孛平均远地点、紫气、命宫命度、人事宫和
  错误传播。
- `qizheng.chart_jpl` 使用本机 `de440s.bsp`，在 JD 2461000.5 构建排盘，
  与 provider 的视位置、交点/远地点和 2025 年太阳/命宫结果核对；没有
  数据时该测试按 77 跳过。

## 尚未完成

- 身宫/身度与完整盘面；
- 四余其他历史变体（例如计都取月远地点）；
- IERS EOP/DUT1 与 UTC→UT1；
- libliui 盘面与交互。
