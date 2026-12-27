# ADR-0206：西洋固定恒星每日升落与中天

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `FixedStarRiseSetResult` 与
  `fixed_star_rise_set_events`；新增内部共享升落搜索
  `src/ephemeris/rise_set_core.hpp`，并将现有 `rise_set_events` 改为复用
  同一核心；不修改 `Chart`、既有星体升落公开语义、相位、盘种、应用界面、
  LAP 或截图
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`src/ephemeris/rise_set_core.hpp`、
  `src/ephemeris/planetary_hours.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0192](0192-western-fixed-stars.md) 的固定恒星目录与视位置、
  [ADR-0174](0174-western-rise-set-transits.md) 的星体升落与中天，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 20 域“恒星”和第 22 域
  “行星时/升落”的恒星升落缺口
- 决定：为现有 60 颗固定恒星增加每日升起、落下、上中天与下中天；复用
  既有升落事件类型、阈值选项与连续窗口搜索语义，不引入偕日升落

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 20 域已有固定恒星目录、
日期视位置与黄经合相接触，但明确不含恒星升落；第 22 域的星体升落 API
也只支持太阳、月球与水星至冥王星。公开的恒星升落就是恒星地方高度穿越
升落阈值、时角穿越 0° 或 ±180° 的每日事件；它与偕日升落/偕日合
（heliacal rising/setting）不是同一概念。

本仓库已有 `fixed_star_position`，输出含周年光行差、岁差/章动的日期真
赤道 RA/Dec。已有 `rise_set_events` 则负责按地方视恒星时求高度/时角、
在 32 天内以 0.01 天采样并二分、在上下中天补查、排序去重并报告
`RiseSetWindowState`。为了避免星体与恒星各写一套搜索，本轮把通用搜索
抽成内部 `rise_set_core.hpp`，让两条入口共用同一算法。

## 决定

1. 新增 `FixedStarRiseSetResult`：
   - `star`、`start_jd_tdb`、`end_jd_tdb`；
   - `window_state` 复用 `RiseSetWindowState`；
   - `events` 复用 `RiseSetEvent`（`Rise`、`Set`、`UpperTransit`、
     `LowerTransit`）与 `RiseSetEventKind`。
2. 新增 `fixed_star_rise_set_events(provider, star, start, end, location,
   options)`：
   - 在每个采样时刻调用 `fixed_star_position` 取日期真赤道 RA/Dec；
     `fixed_star_position` 已包含周年光行差、岁差/章动，恒星视为无穷远；
   - 由 UT1/TT 求地球定向、地方视恒星时、时角与高度；上中天为时角 0°，
     下中天为时角 ±180°；
   - 默认升落阈值 -0.5667°（仅标准折射，与太阳/月球之外的其他星体一致）；
     `RiseSetOptions::rise_altitude_deg` 可覆盖，赋值后不需要月球距离；
   - 窗口须为正且不超过 32 天；采样 0.01 天、穿越二分 60 次、上下中天
     补查、起点命中、排序去重和 window state 完全沿用既有 `rise_set_events`
     语义；
   - 不修改 `Chart`；不包含偕日升落/偕日合、恒星环、页面、LAP、时区/
     民用日划分、地形/海拔、逐时折射、视差/光行时/视半径或太阳引力偏折。
3. 新增内部 `qizheng::western::rise_set_core` 命名空间与
   `search_rise_set_events` 模板；`rise_set_events` 与
   `fixed_star_rise_set_events` 各提供采样回调，共用搜索核心。星体升落的
   公开类型、阈值选择、验证与错误语义不变；本轮不把该内部核心公开成
   新 API。
4. 非法恒星枚举、时间非有限、窗口非正/倒置/超过 32 天、地点非法、阈值
   非有限或不在 (-90, 90)、provider 失败，以及两侧升降与中天高度异号
   却无法解析出升落时返回错误。错误带 `fixed star rise/set` 上下文。
5. 只实现固定恒星的每日升落与中天；不以恒星替代星体、不改变
   `rise_set_events`、`solar_day_times`、行星时或既有固定恒星位置/接触
   结果。其他恒星、非合相相位、恒星间相位、偕日升落、恒星环与界面
   仍属后续工作。

## 依据

- 固定恒星的 J2000 坐标、自行、周年光行差与岁差/章动换算沿用
  [ADR-0192](0192-western-fixed-stars.md)；数据仍来自公开 BSC5 子集，
  不新增数据；
- 升落与中天的几何、地方视恒星时、高度/时角定义、32 天窗口、0.01 天
  采样与二分/中天补查沿用
  [ADR-0174](0174-western-rise-set-transits.md)；其公开定义参考
  [Rise, Set, and Twilight Definitions](https://aa.usno.navy.mil/faq/RST_defs)、
  [AstroRiseSet](https://reference.wolfram.com/language/ref/AstroRiseSet.html)
  与 Meeus《Astronomical Algorithms》第 15 章；
- 恒星默认 -0.5667° 阈值与太阳/月球之外星体一致，沿用
  [ADR-0174](0174-western-rise-set-transits.md) 的公开折射约定；本仓库
  按公开公式自行实现搜索与二分，不复制代码或数据表。

## 验证

- 共享核心重构回归：现有 `qizheng.chart_jpl` 的月球/木星/太阳升落、
  月球默认阈值、太阳与 `solar_day_times` 一致性、极区状态、掠地补查、
  阈值覆盖与错误路径全部保持通过。
- 新增真实 DE440s 固定恒星测试：
  - 北京 3 天窗口核对 Sirius 默认 -0.5667° 与自定义 10° 阈值；每次升落
    事件高度在 1e-5° 内等于阈值，事件前后高度方向相反；上/下中天时角
    残差在 1e-5° 内；四类事件均至少两次、严格按时间升序、同种事件不
    在 1e-9 天内重复；
  - Polaris 在北京为 `AboveThresholdThroughout`，Achernar 为
    `BelowThresholdThroughout`；两者无升落事件且仍有中天事件；
  - 错误路径覆盖非法恒星、非有限起止、倒置/空/33 天窗口、非法纬度、
    非有限经度、非有限/±90° 阈值与 provider 失败。
- 三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
  本地 Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- 第 20 域“恒星”增加每日升落/中天；仍为“部分”，因为更多恒星、非合相
  相位、恒星间相位、偕日升落、恒星环和页面仍未实现；第 22 域“行星时/
  升落”的星体升落之外也覆盖恒星每日升落，但仍不含偕日升落、时区/民用
  日、地形/逐时折射与视半径/视差修正；
- 25 域总体计数保持**完整 8、部分 17、缺 0**，25/25 有入口；不改变
  `rise_set_events` 的星体升落结果与错误语义；
- 后续若加入偕日升落/偕日合，应另行定义太阳距角、可见阈值与站点条件，
  不得把本函数结果称为偕日升落。

## 来源与边界

本 ADR 只使用公开 BSC5 恒星表、既有球面天文归约与公开升落几何。没有
引入新的星历、数据表、表格、示例或运行时依赖；不声称与任何商业软件的
恒星升落、偕日升落或民用日显示一致。
