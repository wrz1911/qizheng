# ADR-0173：西洋月相时刻（Lunar Phase Times）

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `LunarPhaseKind`、`LunarPhaseEvent`、
  `lunar_phase_times` 与 `lunar_phase_name`；实现日月视黄经差
  0°/90°/180°/270° 的月相时刻搜索；不修改 `Chart`、既有相位表、
  盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不引入星历数据、依赖、数据文件或 UI 选择器
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0172](0172-western-planetary-hours.md)（太阳出没与行星时）与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“行星时/升落”条目
- 后续扩展：[ADR-0174](0174-western-rise-set-transits.md) 增加星体升落
  与中天；月相函数语义不变
- 决定：在核心库实现纯 provider 的月相时刻搜索；使用视黄经差定义与
  固定采样/二分，不把时区、月升落或解释层混入本函数

## 背景

公开天文定义把主要月相定义为：以地心为基准，月球视黄道/天球黄经减去
太阳视黄经的差为 0°、90°、180°、270° 的时刻，依次对应新月、上弦、
满月、下弦。USNO、Sky & Telescope 与公开天文问答都给出了这一等价
定义；有些资料写作把日月黄经差归一到 `[0, 360)` 或等价角。

月相时刻只依赖两颗天体的地心视黄经，不需要观测地、宫头、黄纬、恒星时
或 UT1/TT 换算。按本工程既有目标边界，这类仅用抽象 `EphemerisProvider`
的函数可以放在 `qizheng_core`（如 `find_return`），不必像太阳出没与
行星时那样依赖 `qizheng_ephemeris` 中的时间尺度实现。月相搜索的输出
是 TDB 时刻，调用方要显示民用时仍须自行处理时区与日历。

## 决定

1. 新增 `LunarPhaseKind`（`NewMoon`、`FirstQuarter`、`FullMoon`、
   `LastQuarter`）、`LunarPhaseEvent { kind, jd_tdb }`、
   `lunar_phase_times(provider, start_jd_tdb, end_jd_tdb)` 与
   `lunar_phase_name`（新月、上弦、满月、下弦，未知枚举为空）。实现
   放在 `src/western.cpp`，属于 `qizheng_core`。
2. 相位角定义为 `normalize_degrees(moon.longitude_deg -
   sun.longitude_deg)`，其中两者来自
   `provider.apparent_geocentric_ecliptic(Body::Moon/Sun, jd_tdb)`；
   不读取黄纬、距离、宫头、地点、地球定向或 `Chart::aspects`。
3. 在 `[start_jd_tdb, end_jd_tdb]` 内按 0.25 天采样，对每个相位目标
   用 `remainder(相位角 - 目标, 360)` 捕捉从负到非负的前向穿越，并以
   60 次二分细化到 1e-9 天量级；起点若恰好命中相位则按容差记入，
   终点恰在采样/穿越处也返回。事件按时间、再按相位枚举顺序排列；
   同一种相位在 1e-9 天内的重复边界事件合并。
4. 时间、窗口有限且结束严格晚于起点；窗口长度不超过 400 天（约
   13.5 个朔望月），超过即返回错误，避免无界搜索。provider 失败、
   日月黄经非有限也返回错误。
5. 区间两端均包含；返回仅含新月/上弦/满月/下弦四个主相位，不按容许度
   截断，也不输出照明百分比、月相图形或解释文本。不修改 `Chart`、
   既有相位表、盘种、界面或 LAP。
6. 不实现月升落、其他星体升落/中天（见 ADR-0174）、太阳出没（见 ADR-0172）、时区/
   DST/民用历换算、地点视差、月食/日食、月相搜索步长或事件上限选项、
   界面显示。调用方若需要民用日期或显示，使用已有的 UT1/TT 转换顶层。
7. 不改应用界面；截图不变。三套构建零警告、CTest（18/18、19/19、19/19）
   与全部 29 条 LAP 通过；Markdown 链接与 `git diff --check` 通过。

## 来源

- 主要月相的黄经差定义参考
  [USNO: Phases of the Moon and Percent of the Moon Illuminated](https://aa.usno.navy.mil/faq/moon_phases)
  与 [Sky & Telescope: How is the time of new (or full) Moon defined?](https://skyandtelescope.org/astronomy-resources/astronomy-questions-answers/how-is-the-time-of-new-or-full-moon-defined/)；
  两者都按地心视角的月球视黄经减太阳视黄经给出 0°/90°/180°/270°
  定义。本仓库只按公开定义自行实现搜索与二分，不复制其代码、数据表、
  字符串表或资源。
- 时间与相位差的数值计算沿用本仓库既有
  `EphemerisProvider::apparent_geocentric_ecliptic` 与角度归一化；
  结果 TDB 与民用时/时区的分离遵循项目既有时间边界，见
  [ADR-0013](0013-utc-ut1-delta-t-and-civil-time-input.md)。

## 后果

- 因只依赖 provider 的日月视黄经，函数在核心库可用；无星历数据的
  `qizheng_western_test` 可复用桩 provider 覆盖其线性模型与错误路径，
  真实 DE440s 测试仍在 `chart_jpl_test`。
- 月相事件是 TDB 时刻，不携带时区/民用日期、照度或月相图；上层显示
  仍属后续工作。月升落与其他星体升落/中天由 ADR-0174 另行提供。
- 缺口表中“月相时刻”已补上；月升落与其他星体升落/中天由 ADR-0174
  补齐后，“行星时/升落”域在领域层记为有（尚未接入盘面或 LAP）。
