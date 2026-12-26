# ADR-0033：西洋次限推运时间键

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：`qizheng::western::secondary_progression_moment`
  已实现；桩盘的算术边界与真实 DE440s 的推运盘重建测试通过。应用推运
  单轮页由 [ADR-0034](0034-app-western-progression-chart.md) 接入。
- 范围：西洋次限推运的时间键映射；不生成星盘、角度、宫位或相位对象
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0029](0029-western-return-moments.md)、
  [ADR-0031](0031-western-transit-domain.md)、
  [ADR-0032](0032-app-western-transit-chart.md)
- 后续：[ADR-0044](0044-western-converse-progression.md) 增加
  `allow_converse` 显式开关，支持目标早于本命的逆向次限推运（默认仍拒绝）。
- 后续扩展：[ADR-0175](0175-western-tertiary-progression-time-key.md) 增加
  三限推运 T I 时间键；次限时间键语义不变。
- 说明：次限推运是新的后续盘种类型，不是流年或返照页的显示开关；应用
  接入时仍须遵守每盘单一整页、浅色、信息常显的约束。
- 后续：[ADR-0034](0034-app-western-progression-chart.md) 已把次限推运
  接入应用单轮页（共享目标时刻）；本 ADR 的领域时间键接口保持不变。
- 后续扩展：[ADR-0193](0193-western-progression-charts.md) 增加次限
  推运盘领域构建；本 ADR 的时间键语义不变。

## 背景

太阳/太阴返照与流年应用接入后，推进顺序中的下一类西洋进阶盘种是
次限推运（secondary progression）。核对到的类型与语义：

- Java 版 `ChartMode` 定义 `SECONDARY_PROGRESSION_MODE`；其
  `hasSingleWheelMode()` 只对次限推运返回真，说明次限推运在 Java 版中是
  独立的单轮模式。`TransitDialog` 为次限推运提供目标日期与推进压缩率
  （`secondary_advance`），并支持日期范围搜索。
- 公开的 `freeastroapi` 次限推运请求文档说明：推运瞬间遵循
  “one ephemeris day after birth per tropical year of life elapsed at
  progression_date” 的经典规则；推运宫位/角度使用推运地点（缺省为本命
  地点），并可把本命盘与推运盘作为双轮显示。其文档也把推运日期解释为
  “真实世界日期”，日级目标与本地时刻由输入层处理。
- 本项目据此采用可验证的核心规则：把目标民用时先解析为 TDB，再用
  “1 个星历日 = 1 个回归年（365.2422 天）”把目标日期映射为推运 TDB。
  是否以单轮或双轮呈现、是否同时显示本命与推运相位，留到应用接入 ADR
  中决定；本 ADR 不复制任何 Java/Python 源码或星历数据。

现有 `western::build_chart` 已能由显式 `ChartRequest` 生成完整星盘
（含角度、宫位、十曜、速度与相位），`tt_jd_from_tdb`/`ut1_jd_from_tdb`
也能由 TDB 换算 TT/UT1。因此领域层本轮只需要新增一个纯时间键，不重复
实现星体位置或相位。

## 决定

1. 新增 `SecondaryProgressionOptions`、`SecondaryProgressionMoment` 与
   `secondary_progression_moment(natal_jd_tdb, target_jd_tdb, options)`：
   - `age_years = (target_jd_tdb - natal_jd_tdb) / year_days`；
   - `progressed_jd_tdb = natal_jd_tdb + age_years * days_per_year`；
   - 默认 `days_per_year = 1.0`（每个回归年推进 1 个星历日）、
     `year_days = 365.2422`（与返照用的平均太阳年相同）；
   - 结果同时保留 `natal_jd_tdb`、`target_jd_tdb` 与 `age_years`，便于
     调用方显示和核对。
2. 所有权衡都显式：`days_per_year` 与 `year_days` 必须为正且有限；目标
   早于本命、输入非有限或结果非有限时返回错误。本轮只处理顺行；
   逆向推运、主限与太阳弧不在此 API 内。
3. 本函数只做时间键映射，不生成 `Chart`，也不计算角度或宫位。应用接入时
   需把 `progressed_jd_tdb` 显式换算为 UT1/TT，并以本命地点（或调用方
   显式提供的推运地点）和现有宫制构造 `ChartRequest`，再调用
   `build_chart`。领域库仍不依赖星历时间实现以外的模块。
4. 应用本轮不增加盘种、菜单项、输入面板字段或 LAP 节点。推运页的目标
   日期输入、单轮/双轮布局、推运角度的显示以及是否列出本命/推运相位，
   留到下一步 ADR 决定。
5. 测试分两层：
   - 桩测试核对默认 30 年映射为推进 30 天、目标等于本命时零岁、自定义
     推进率/回归年长度、半岁映射，以及目标早于本命、非有限输入、零推进
     与非有限选项的错误；
   - 真实 DE440s 测试以 30 年目标构造推进 TDB，显式换算 UT1/TT，在
     本命地点重建完整的 `Chart`，核对请求 TDB、推运十曜与 provider
     一致，以及推运太阳相对本命太阳前进约 30°（容差 5°）。

## 后果

- 应用下一轮可以直接用该时间键构造推运 `ChartRequest`，无需在界面层
  自行实现“一天一年”的日期换算；
- 推运盘的角度、宫位和相位沿用现有 `build_chart` 的口径，因此仍受
  Placidus 极区错误、相位容许度、±0.5 天速度差分等既有边界约束；
- 当前 API 明确拒绝目标早于本命，尚不支持逆向推运；应用若要允许输入
  早于本命的日期，需在后续 ADR 中明确逆向规则或拒绝策略；
- 本轮不增加应用页面，因此输入面板仍为 540×610、七个字段；推运目标
  日期如何与流年目标日期共享或独立，由后续应用 ADR 决定；
- 本领域 API 只依赖本仓库的算术与既有星历/时间接口，未引入 Swiss
  Ephemeris、`.se1`、Moira GPL 代码或资源。

## 依据

- Java 版 `ChartMode` 的次限推运模式与 `TransitDialog` 的日期/推进
  语义，仅用于核对类型和输入口径；
- 公开 `freeastroapi` 次限推运请求文档对“一星历日 = 一回归年”和推运
  地点/角度的说明；
- 本仓库 `western::build_chart`、`ChartRequest`、`tt_jd_from_tdb` 与
  `ut1_jd_from_tdb` 的既有能力。

## 参考

- [WESTERN.md](../WESTERN.md)、[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0029](0029-western-return-moments.md)、
  [ADR-0031](0031-western-transit-domain.md)、
  [ADR-0032](0032-app-western-transit-chart.md)；
- [western.hpp](../../include/qizheng/western.hpp)、
  [western.cpp](../../src/western.cpp)、
  [western_test.cpp](../../tests/western_test.cpp)、
  [chart_jpl_test.cpp](../../tests/chart_jpl_test.cpp)；
- [ChartMode.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/ChartMode.java)、
  [TransitDialog.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/moira/TransitDialog.java)
  （仅查阅类型与交互语义）；
- [ExperimentalSecondaryProgressionsChartRequest](https://pub.dev/documentation/freeastroapi/latest/freeastroapi/ExperimentalSecondaryProgressionsChartRequest-class.html)
  （公开 API 文档，用于核对一星历日/一回归年与推运地点口径）。
