# ADR-0172：太阳出没与行星时（Planetary Hours）

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `Weekday`、`SolarTimesOptions`、
  `SolarDayTimes`、`PlanetaryHour`、`PlanetaryHoursSet`、`weekday_name`、
  `solar_day_times` 与 `planetary_hours`；实现太阳日出/日落/下一次日出/
  上中天与 24 行星时；不修改 `Chart`、既有相位表、盘种、界面或 LAP
- 范围：`include/qizheng/planetary_hours.hpp`、
  `src/ephemeris/planetary_hours.cpp`、`CMakeLists.txt`、
  `tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、
  `README.md`、`AGENTS.md`；不引入新星历数据、依赖或 UI 选择器
- 后续扩展：[ADR-0173](0173-western-lunar-phase-times.md) 增加月相时刻
  （位于 `qizheng_core`）、[ADR-0174](0174-western-rise-set-transits.md)
  增加星体升落与中天；太阳出没/行星时函数语义不变
- 承接：[ADR-0013](0013-utc-ut1-delta-t-and-civil-time-input.md)（UT1/TT/
  TDB 离线时间尺度）、[ADR-0016](0016-western-astrology-and-chart-menu.md)
  与 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“行星时/升落”条目
- 决定：先实现太阳出没、太阳上中天与日出起算的 24 行星时；因需要 UT1/
  TT/TDB 换算，函数放入 `qizheng_ephemeris` 目标并通过独立公共头暴露，
  不把星历实现拖入 `qizheng_core`

## 背景

行星时（planetary hours，又称不等时）把从日出到日落的白昼等分为 12
个昼时，把从日落至下一次日出的黑夜等分为 12 个夜时；每个时段由七曜
之一主领。圣日/太阳日的日主星按民用星期确定：星期日太阳、星期一月亮、
星期二火星、星期三水星、星期四木星、星期五金星、星期六土星；第一昼时
属于日主星，之后 24 时按迦勒底顺序连续循环，日落到午夜的换段不重置
顺序。因此行星日从一次日出到下一次日出，而不是从午夜开始；民用午夜后、
日出前仍属于前一天的行星日。

公开天文惯例把太阳上缘、标准折射约 0.57° 与太阳半径约 0.27° 合为约
-0.8333° 的太阳中心高度阈值作为日出/日落判定；实际折射随高度与气象
变化，太阳视半径也随距离变化。本项目采用该常数作为显式入口约定并允许
覆盖，不声称精确模拟逐时折射、地形或海拔。

计算行星时需要知道目标时刻所在太阳日的日出、日落、下一次日出与太阳
上中天，并需要 UT1 求地方视恒星时、TT/TDB 做时间尺度换算。`tt_jd_from_tdb`
与 `ut1_jd_from_tdb` 在当前工程中属于 `qizheng_ephemeris` 目标；而
`qizheng_core` 按架构约定不链接星历实现与数据。此前西方领域函数虽然
接受抽象 `EphemerisProvider`，但没有调用这些时间换算函数。本轮若把
新函数放进 `src/western.cpp` 会导致仅链接 Core 的测试与调用方出现未定义
符号，因此需要显式划分目标边界。

## 决定

1. 新建公共头 `qizheng/planetary_hours.hpp`（命名空间
   `qizheng::western`），声明：
   - `Weekday`（星期日为 0）；`weekday_name` 返回中文星期名；
   - `SolarTimesOptions { sunrise_altitude_deg = -0.8333; }`；
   - `SolarDayTimes`：目标、日出、日落、下一次日出与太阳上中天 TDB；
   - `PlanetaryHour`：0..23 序号、昼/夜标志、主星与起止 TDB；
   - `PlanetaryHoursSet`：太阳日边界、上中天、`weekday`、`day_ruler`、
     `active_index` 与 24 个 `hours`；
   - `solar_day_times` 与 `planetary_hours`。实现放入
     `src/ephemeris/planetary_hours.cpp`，加入 `qizheng_ephemeris` 目标；
     只链接 `Qizheng::Core` 的调用方不获得这些函数，应链接
     `Qizheng::Ephemeris` 或 `Qizheng::Full`。
2. 太阳高度：在每一候选 TDB 时刻调用
   `provider.apparent_geocentric_ecliptic(Body::Sun, jd_tdb)`，用
   `tt_jd_from_tdb`、`ut1_jd_from_tdb`、`earth_orientation(gast/真黄赤交角)`
   与地方视恒星时求太阳的时角与高度；不调用 provider 之外的星历数据，
   不修改 `Chart`。太阳黄经、黄纬非有限、时间/定向失败时返回错误。
3. 日出/日落：在目标前 2.0 天至目标后 2.5 天的窗口内以 0.25 天步长采样
   `高度 − sunrise_altitude_deg`，捕捉向下/向上穿越并用 60 次二分细化。
   取目标之前最近一次日出（目标恰在日出取该次）、其后第一次日落、
   再下一次日出；返回区间按左闭右开 `[sunrise, next_sunrise)`。太阳上中天
   在日出与日落之间对太阳时角跨零二分求得。缺少完整日出-日落-日出序列
   时返回错误；极昼/极夜、高纬极短日照无法被采样解析或其他边界异常都
   表现为显式错误，不静默改用等时、暮光或最近纬度。
4. `planetary_hours` 必须显式传入 `day_weekday`；它是太阳日起始日出所在
   当地民用日期的星期，本领域层不做时区/DST/日期线换算。日主星按
   “星期日太阳、星期一月亮、星期二火星、星期三水星、星期四木星、
   星期五金星、星期六土星”映射。第 0..23 时按迦勒底顺序
   “太阳、金星、水星、月亮、土星、木星、火星”从日主星起循环；昼时
   0..11 从日出到日落等分，夜时 12..23 从日落至下一次日出等分；第 0 时
   起点为日出，第 11 时终点为日落，第 12 时起点为日落，第 23 时终点为
   下一次日出。目标恰在时界时归入后一时（左闭右开）。
5. 校验：目标 TDB、地点经度、选项有限；纬度在 (-90, 90)；日出高度阈值
   在 (-90, 90)；星期、day/night 长度、边界有限为正，否则返回错误；
   provider 错误带上下文返回。`weekday_name` 未知枚举返回空。
6. 不实现月相时刻（见 ADR-0173）、月升落与其他星体的升落/中天
   （见 ADR-0174）、极区替代约定
   （等时、暮光、最近纬度或上中天锚定）、逐时折射/太阳视半径/海拔地形/视差、
   本地时区/DST/日期线换算、解释文本、盘面或 LAP 接入。
7. 不改应用界面；截图不变。三套构建零警告、CTest（18/18、19/19、19/19）
   与全部 29 条 LAP 通过；Markdown 链接与 `git diff --check` 通过。

## 来源

- 行星时的日主、迦勒底顺序、日出起算行星日、24 时不等时与极区处理
  的公开说明参考
  [Planetary Hours: Chaldean Order, Calculation for a Date and Place, and Electional Use](https://astrobot.chat/en/library/knowledge/reference/techniques/planetary_hours)；
  本项目按这些公开规则自行实现，不复制其代码、数据表、字符串表或资源。
- 日出/日落太阳高度 -0.8333° 的标准折射＋上缘约定参考
  [Approximating the upper limb elevation](https://docs.api.met.no/doc/assets/UpperLimbElevation.pdf)
  及相关公开说明；本项目仅使用固定阈值，不将其宣称为完整大气模型。
- UT1/TT/TDB 时间尺度与地球定向沿用
  [ADR-0013](0013-utc-ut1-delta-t-and-civil-time-input.md) 与本仓库既有
  `qizheng::earth_orientation`；行星时不需要宫位、相位或本命盘，也不
  使用任何第三方软件的表或资源。

## 后果

- `qizheng_ephemeris` 新增一个可直接求太阳日与行星时的领域模块；构建
  边界比之前更明确：Core 保持不依赖时间换算实现，Ephemeris 提供
  UT1/TT/TDB 相关能力；现有 `western` 领域 API 与核心测试不受影响。
- 因函数在 `qizheng_ephemeris`，本轮新增测试放在已链接该目标的
  `tests/chart_jpl_test.cpp`；没有该文件的数据环境会按既定约定跳过整个
  JPL 测试程序，因此桩 provider 的太阳时测试也随该测试一起跳过。这是
  为了不改变既有 CTest 数量与目标依赖所做的取舍。
- 行星时结果只有 24 行与一个活动下标，不持久化；调用方若需要民用时间、
  时区、DST 或日期线显示，仍须在上层处理。月相时刻由 ADR-0173、星体
  升落与中天由 ADR-0174 单独提供；它们复用本模块的赤道/时角/高度辅助
  与时间尺度管线。
