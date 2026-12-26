# ADR-0147：七政中心提示补充 UT1 日期与农历日期

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增农历日期领域函数；`ChartViewModel` 保存
  星盘 UT1 民用日期时间与农历日期；点击七政中心时在提示末尾追加
  “UT1 日期时间 · 农历日期”；领域测试、应用测试、真实 LAP 与三套构建
  零警告通过；重拍中心提示与流年 5 岁童限提示两张截图
- 范围：`include/qizheng/lunar.hpp`、`src/lunar.cpp`、`CMakeLists.txt`、
  `app/src/view_model.*`、`app/src/wheel.cpp`、`tests/four_pillars_test.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/SIZHU.md`、`docs/LAP.md`、
  `docs/JAVA-RENDERING.md`、`README.md`、`AGENTS.md`；不改环层几何、
  `state.wheel_tip` 命中规则或输入面板
- 承接：`time.hpp` 的 UT1 民用时换算、tyme4cpp 的农历接口，以及
  [ADR-0134](0134-qizheng-center-tip.md) 的中心提示
- 决定：复用现有中心提示与浮层，不新增常驻面板、命令、输入对象或
  LAP 状态；不复制 Moira GPL 代码、`.prop` 表或截图资源

## 背景

Java 的盘面资料和中心提示会给出日期与农历日期；本应用此前只在页脚
显示 TDB/UT1 儒略日，在时间/地点面板显示民用时间，中心提示只有
命宫、身宫、起限与流年限宫信息，没有民用日期和农历日期。领域层虽然
已经依赖 tyme4cpp 计算四柱，但 `/src` 没有独立的农历日期入口。

## 决定

1. 新增 `qizheng::lunar_day_text(const CivilDateTime&)`：
   - 位于 `include/qizheng/lunar.hpp` 与 `src/lunar.cpp`，由
     `qizheng_core` 编译；
   - 只使用 `CivilDateTime` 的年、月、日，以 tyme4cpp 的
     `SolarTime` → `LunarDay` 转换为“农历乙巳年十月初二”文本；
   - 支持 2..3000 年；非法日期、越界年份或其他日历异常返回空值，
     不抛异常；
   - 本函数不做时区、夏令时、真太阳时或 UTC/UT1 换算，日界由调用方
     给出的民用日期决定。
2. `ChartViewModel` 在 `make_chart_view_model` 中由 `request.jd_ut1` 经
   `civil_from_ut1_jd` 取得 UT1 民用日期时间，保存为
   `birth_civil_text`（`YYYY-MM-DD HH:MM:SS`），再用同一民用日期调用
   `lunar_day_text` 保存 `birth_lunar_text`。无法换算时对应字段为空，
   提示不追加该段。
3. 七政中心提示在既有命宫、身宫、起限、流年童限/小限/飞限/大限/
   流年信息之后追加：
   ` · UT1 日期时间 · 农历日期`。
   默认盘提示为
   “中心 · 命宫 申 · 身宫 卯 · 起限 15 岁 · UT1 2025-11-21 00:00:00 · 农历乙巳年十月初二”。
   提示仍按 `0.14R` 中心小圆命中，清空规则不变。
4. 农历日期取星盘时刻的 **UT1 民用日期**，不取四柱用时的北京地方时，
   也不取地点经度推算的地方时；因此跨午夜或跨时区时可能与 Java 的
   本地农历日期不同。窗口内的“星盘时刻”与页脚 UT1 保持同一时间依据。
5. 本轮不显示当前农历日期、不实现月限、不按系统当前日期改变中心提示；
   童限、小限、飞限与年格的既有行为不变。

## 依据

- tyme4cpp 的农历年/月/日名称与转换已由本仓库四柱实现使用，属于
  现有 MIT 依赖；未修改该库或引入新依赖；
- `civil_from_ut1_jd` 是仓库已有确定性 UT1 民用时换算；只取其民用日期
  与 tyme 的农历转换组合；
- Java 参照：`ChartData` 中心提示的 `lunar_calendar` 与
  `lunar_date` 文本位置（仅查阅），本应用只对齐“日期 + 农历日期”
  这两项可见信息，不复制其资源文本；
- [ADR-0013](0013-utc-ut1-delta-t-and-civil-time-input.md)（时间尺度与 ΔT 口径）与
  [ADR-0019](0019-four-pillars-and-solar-month.md)（四柱历法）保持
  各自的时间输入口径，本 ADR 不合并星盘时刻与四柱用时。

## 验证

- `qizheng.four_pillars`（既有测试目标）新增农历日期断言：
  2025-11-21 00:00:00 与 23:59:59 均为“农历乙巳年十月初二”；
  2025-01-28 为“农历甲辰年十二月廿九”、2025-01-29 为
  “农历乙巳年正月初一”、2024-02-10 为“农历甲辰年正月初一”、
  2023-03-22 为“农历癸卯年闰二月初一”；
  1 年、13 月、2 月 30 日、0 日返回空值；2 年与 3000 年边界可转换；
- `qizheng.app` 核对默认视图 `birth_civil_text` 为
  “2025-11-21 00:00:00”、`birth_lunar_text` 为
  “农历乙巳年十月初二”，中心提示含该 UT1 日期与农历文本；
- 真实 LAP：默认中心提示、流年 15 岁中心提示与流年 5 岁中心提示均在
  末尾带“UT1 2025-11-21 00:00:00 · 农历乙巳年十月初二”，原有限宫
  文本不变；
- 仅重拍 `qizheng-center-tip-2025.png` 与
  `qizheng-child-limit-tip-2025.png`；其余七政、西洋和比较盘截图不变。

## 参考

- [APP.md](../APP.md)、[SIZHU.md](../SIZHU.md)、[LAP.md](../LAP.md)、
  [JAVA-RENDERING.md](../JAVA-RENDERING.md)；
- [lunar.hpp](../../include/qizheng/lunar.hpp)、
  [lunar.cpp](../../src/lunar.cpp)、
  [view_model.hpp](../../app/src/view_model.hpp)、
  [view_model.cpp](../../app/src/view_model.cpp)、
  [wheel.cpp](../../app/src/wheel.cpp)、
  [four_pillars_test.cpp](../../tests/four_pillars_test.cpp)、
  [app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0019](0019-four-pillars-and-solar-month.md)、
  [ADR-0134](0134-qizheng-center-tip.md)。
