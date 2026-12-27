# ADR-0174：西洋星体升落与中天（Rise, Set, and Transits）

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `RiseSetEventKind`、`RiseSetEvent`、
  `RiseSetOptions`、`RiseSetWindowState`、`RiseSetResult` 与
  `rise_set_events`；实现太阳、月球与水星至冥王星的升起、落下、上中天
  与下中天；不修改 `Chart`、既有盘种、界面或 LAP
- 后续扩展：[ADR-0206](0206-western-fixed-star-rise-set.md) 增加固定恒星
  每日升落/中天；共享内部升落核心，星体升落公开语义不变
- 范围：`include/qizheng/planetary_hours.hpp`、
  `src/ephemeris/planetary_hours.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不引入星历数据、依赖、数据文件或 UI 选择器
- 承接：[ADR-0172](0172-western-planetary-hours.md)（太阳出没与行星时）、
  [ADR-0173](0173-western-lunar-phase-times.md)（月相时刻）、
  [ADR-0013](0013-utc-ut1-delta-t-and-civil-time-input.md)（时间尺度）与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“行星时/升落”条目
- 决定：在既有星历模块新增通用星体升落与中天搜索；默认升落阈值按星体
  区分公开约定，窗口内状态显式报告；不把时区/民用日划分、恒星或界面
  逻辑混入

## 背景

公开天文定义中，升起与落下是星体中心视位置穿过地平线（考虑大气折射与
天体视半径等项目约定）的上下穿越；上中天与下中天是星体中心时角为
0° 与 ±180° 的时刻，即穿过观测者子午圈的最高与最低位置。`Rise, Set,
and Twilight Definitions`（USNO）也把 transit 定义为天体中心穿过子午圈，
并提醒高纬处中天不必位于升落中点。公开实现的升落阈值通常写作：太阳
-0.8333°；月球 `0.7275 × 地平视差 − 0.5667°`；恒星与行星 -0.5667°。
其中月球式中的 0.7275 来自“1 − 月球视半径/地球视差角比例”的上缘与
视差合并，0.5667° 是标准折射；月球地平视差由地心距离与地球赤道半径
求得。以上是公开约定，不是对逐时折射、实际太阳/月球视半径、地形海拔
或大气状态的精确模拟。

[ADR-0172](0172-western-planetary-hours.md) 已实现太阳日出、日落、
下一次日出与太阳上中天；[ADR-0173](0173-western-lunar-phase-times.md)
实现月相时刻。本轮补“月升落与其他星体升落/中天”：这些时刻需要 UT1 求
地方视恒星时、TT/TDB 与地球定向，因此与太阳出没一样放入
`qizheng_ephemeris`，而不是仅链接 Core 可用的核心库。

## 决定

1. 在 `include/qizheng/planetary_hours.hpp` 新增：
   - `RiseSetEventKind`（`Rise`、`Set`、`UpperTransit`、
     `LowerTransit`）与 `RiseSetEvent { kind, jd_tdb }`；
   - `RiseSetOptions { std::optional<double> rise_altitude_deg }`；
   - `RiseSetWindowState`（`HasRiseOrSet`、`AboveThresholdThroughout`、
     `BelowThresholdThroughout`）与
     `RiseSetResult { body, start_jd_tdb, end_jd_tdb, window_state, events }`；
   - `rise_set_events(provider, body, start_jd_tdb, end_jd_tdb, location,
     options)`，实现放在 `src/ephemeris/planetary_hours.cpp`，属于
     `qizheng_ephemeris`。
2. 支持 `Body::Sun`、`Body::Moon` 与水星至冥王星（`Body::Pluto`），
   拒绝 `Body::Earth` 与越界枚举。星体位置取
   `provider.apparent_geocentric_ecliptic` 的视黄经、视黄纬与距离，
   用真黄赤交角转赤道坐标，再以地方视恒星时求时角与高度；复用太阳
   出没已经使用的 UTC/UT1/TT/TDB 与地球定向路径。太阳出没、行星时与
   本函数共享同一套赤道坐标、时角和高度内部辅助，原有函数语义不变。
3. 默认升落阈值按公开约定：太阳 -0.8333°（与 `solar_day_times` 默认
   一致）；月球 `0.7275 × π − 0.5667°`，`π = asin(6378.14 /
   distance_km)` 为地心距离求得的水平视差（度）；其他星体 -0.5667°
   （仅标准折射，不计行星视半径与视差）。`RiseSetOptions` 赋值后统一
   使用调用方阈值，且不再需要月球距离；阈值须有限且位于 (-90, 90)。
4. 搜索窗口为 `[start, end]`，须为正且不超过 32 天；按 0.01 天采样，
   对升落与上下中天的符号变化用 60 次二分细化。事件按时间、再按枚举
   顺序排序；同种事件在 1e-9 天内合并；起点恰好命中按 1e-9° 容差记录。
   上下中天另做一次极值补查：若中天处高度与两侧采样异号而采样步长没有
   解析出穿越，则在中天与两侧之间补求升落根，覆盖高纬短于采样步长的
   掠地升落。
5. `window_state` 仅描述搜索窗口的采样与中天补查结果：出现升/落为
   `HasRiseOrSet`；无升落且高度均不低于/不高于阈值为
   `AboveThresholdThroughout` / `BelowThresholdThroughout`。若两侧采样
   异号却未解析出升落，则返回错误，不静默归类为“始终高于/低于”。窗口
   状态不声称窗口外永久极昼或极夜。
6. 时间非有限、窗口倒置/为零/超过 32 天、地点无效、阈值非法、星体
   无效、provider 失败、未覆盖阈值时月球距离非有限或不大于地球半径，
   返回错误；上中天/下中天与升落相互独立，极昼极夜窗口仍返回中天事件。
7. 不实现恒星（当前 provider 与 `Body` 无恒星目录）、时区/DST/民用日
   划分、地形/海拔、逐时折射、其他星体的视半径/视差修正、解释文本、
   应用盘面或 LAP 接入；不修改 `Chart`、既有相位表或盘种。调用方要按
   当地民用日显示月升落，须在上层把民用日边界转换为 UT1/TDB 后传入
   本函数。
8. 不改应用界面；截图不变。三套构建零警告、CTest（18/18、19/19、19/19）
   与全部 29 条 LAP 通过；Markdown 链接与 `git diff --check` 通过。

## 来源

- 升落、中天的公开定义参考
  [Rise, Set, and Twilight Definitions](https://aa.usno.navy.mil/faq/RST_defs)
  与 [AstroRiseSet](https://reference.wolfram.com/language/ref/AstroRiseSet.html)；
- 太阳 -0.8333°、月球 `0.7275π − 0.5667°`、其他星体 -0.5667° 的公开
  阈值说明参考
  [CAARiseTransitSet_Calculate（skycalc，AA+ 文档）](https://rdrr.io/github/helixcn/skycalc/man/CAARiseTransitSet_Calculate.html)
  与 Meeus, *Astronomical Algorithms*（第 15 章）；
- 时间尺度与地球定向沿用 [ADR-0013](0013-utc-ut1-delta-t-and-civil-time-input.md)，
  太阳出没与行星时沿用 [ADR-0172](0172-western-planetary-hours.md)，
  月相时刻沿用 [ADR-0173](0173-western-lunar-phase-times.md)。

实现是本仓库按公开定义自行编写的采样、二分与中天补查，不复制上述资料
或任何第三方代码、数据表、字符串表或资源。

## 后果

- “行星时/升落”域在领域层补齐太阳出没、行星时、月相、月升落与其他
  星体升落/中天；本轮把缺口表该域记为“有（领域实现）”。应用界面与
  LAP 仍未接入，因此“有”不表示界面已提供入口。
- 月升落使用地心视位置加月球 `h0` 约定，不直接求站心坐标；行星升落
  采用 Meeus 的 -0.5667° 约定而忽略行星视半径/视差。需要更高精度或
  几何地平线的调用方可用 `rise_altitude_deg` 覆盖，或等待后续站心
  坐标实现。
- 新函数的桩与真实 DE440s 测试放在既有 `chart_jpl_test`，保持 CTest
  目标数不变；无 `data/de440s.bsp` 时该测试整体跳过。界面与 LAP 不改，
  截图不变。
- 恒星升落（需要恒星目录与自行）、月升落的站心/地形精化、显示层时区
  换算仍是后续工作。
