# ADR-0029：西洋太阳/太阴返照时刻与 TDB→UT1 换算

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：领域已实现 `western::find_return` 与
  `ut1_jd_from_tdb`；桩 provider、真实 DE440s 与时间尺度测试通过。
  当时应用尚未接入返照盘、目标时刻输入或新盘种菜单；后续
  [ADR-0030](0030-app-western-return-charts.md) 已完成太阳/太阴返照盘的
  应用接入。
- 范围：西洋返照时刻查找与时间尺度换算；不改本命盘、宫位、相位、
  应用布局或盘种菜单
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0018](0018-in-app-time-location-input.md)
- 说明：这是西洋进阶盘种的第一步（领域基础），不增加应用显示模式；
  未来接入应用时仍须遵守每个盘种单一整页、现成菜单切换的约束。

## 背景

用户确认的推进顺序在七政四余之后是“按 Java 版类型扩展西洋返照、流年、
推运、合盘等”。返照盘需要两个前提：

1. 求出返照体回到本命黄经的**精确时刻**；
2. 该时刻要能换算为 UT1/TT，才能计算上升、中天与宫位。

现有 `western::build_chart` 已能接收显式 TDB/UT1/TT 并计算本命盘，但
没有返照时刻查找；时间层只有 TDB→TT，没有 TDB→UT1。太阳/太阴在黄道上
持续向前，适合用黄经零点求根；其他星体可能逆行或多次回归，本轮不定义。

## 决定

1. 领域新增返照类型与结果：

   ```cpp
   enum class ReturnBody : std::uint8_t { Sun, Moon };
   struct ReturnMoment {
       ReturnBody body;
       double jd_tdb;
       double longitude_deg;
       double delta_days;
   };
   std::expected<ReturnMoment, std::string>
   find_return(const EphemerisProvider& provider, ReturnBody body,
               double natal_longitude_deg, double target_jd_tdb,
               double search_span_days);
   ```

   - 只支持太阳/太阴；其余值或非法枚举返回错误。
   - `target_jd_tdb ± search_span_days` 内查找返照；搜索跨度必须为正且
     不超过 30 天，以限制采样量并避免“最近”含义不清。
   - 以 0.25 天步长采样，对
     `remainder(视黄经 − 本命黄经, 360)` 捕捉向前过零；用二分细化到
     1e-9 度量级。区间内有多个返照（常见于太阴）时取离目标最近的
     一次，等距取较早者。
   - 返回 TDB 时刻、返照体在返照时刻的视黄经与相对目标的天数；不返回
     UT1/TT，也不直接建盘。
2. 时间尺度新增：

   ```cpp
   std::expected<double, std::string> ut1_jd_from_tdb(double jd_tdb);
   ```

   先按既有 `tt_jd_from_tdb` 求 TT，再在 UT1 历日年份处用 GoodStar
   ΔT 年表迭代求 `TT − ΔT`（三次）；年份须在 1..3000，非有限或越界
   返回错误。它是离线 ΔT 模型，不是 IERS EOP/DUT1。
3. 返照时刻只依赖 provider 的视地心黄经，不依赖本命盘的其他星体；
   与本命黄经使用同一 provider。用户后续可从返回的 `jd_tdb` 用
   `tt_jd_from_tdb`/`ut1_jd_from_tdb` 求得 TT/UT1，再以地点、宫制构造
   `western::ChartRequest`。
4. 本轮不新增应用盘种、菜单项、输入字段或 CLI；不实现返照盘页面、
   流年/推运/合盘/关系/组合/比较，也不实现返照盘与七政四余盘的任何
   关联比较。
5. 不使用 Swiss Ephemeris、Moira 代码或新的数据源；只使用现有
   provider、时间层和 GoodStar ΔT 年表。

## 后果

- 领域可由本命黄经和目标时刻求出太阳/太阴返照的准确 TDB 时刻；
- 返照时刻可完整换算到 TT/UT1，具备计算上升、中天与宫位的数据条件；
- 当时应用仍只显示七政四余本命盘与西洋本命盘，尚无返照页面（后续
  [ADR-0030](0030-app-western-return-charts.md) 已接入太阳/太阴返照盘）；
  目标日期输入与盘种菜单位于后续里程碑；
- 返照求解的偏差只来自 provider 视黄经与二分精度；真实 DE440s 测试
  会再次取返照时刻的太阳/太阴黄经并核对回到本命黄经（阈值 1e-6°）；
- 流年（行运）、推运、合盘等仍待实现。

## 参考

- [WESTERN.md](../WESTERN.md)、[ASTRONOMY.md](../ASTRONOMY.md)；
- [western.hpp](../../include/qizheng/western.hpp)、
  [western.cpp](../../src/western.cpp)、
  [time.hpp](../../include/qizheng/time.hpp)、
  [time.cpp](../../src/ephemeris/time.cpp)、
  [western_test.cpp](../../tests/western_test.cpp)、
  [chart_jpl_test.cpp](../../tests/chart_jpl_test.cpp)、
  [time_test.cpp](../../tests/time_test.cpp)；
- [ADR-0016](0016-western-astrology-and-chart-menu.md)。
