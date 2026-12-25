# ADR-0047：西洋太阳弧角方向领域

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：`western::build_solar_arc_chart` 与
  `SolarArcOptions`/`SolarArcBodyPosition`/`SolarArcAspect`/`SolarArcChart`
  已实现；桩 provider、真实 DE440s 与错误路径测试通过；应用页面随后由
  [ADR-0048](0048-app-western-solar-arc-chart.md) 接入。
- 范围：太阳弧方向的压缩时间映射、太阳弧、方向十曜与方向→本命相位；
  不改次限推运、流年/返照/关系/组合盘、应用视图或输入面板，不新增盘种菜单
- 承接：[ADR-0033](0033-western-secondary-progression.md)、
  [ADR-0034](0034-app-western-progression-chart.md)、
  [ADR-0031](0031-western-transit-domain.md)
- 说明：这是太阳弧角领域先行的里程碑，应用侧“太阳弧角”盘种与界面留待
  后续 ADR；公式按公开太阳弧定义独立实现，Java 版仅作模式与双轮语义参考。

## 背景

Java 版 `ChartMode` 的西洋模式包括主限、次限推运、太阳弧角与比较盘；其中
次限推运是单轮模式，太阳弧角与流年一样属于双轮模式。项目已实现次限推运
时间键及其应用单轮页，并把“太阳弧角”列在后续进阶盘种中。太阳弧角与次限
推运共用“1 天 = 1 回归年”的压缩率；区别在于方向盘的十曜由本命黄经统一
前进太阳弧，而不是重算推进时刻的各自星历位置。先实现领域函数可为后续
应用盘种提供唯一数值来源，避免把公式散落在视图层。

## 决定

1. 新增 `SolarArcOptions`：`days_per_year` 默认 `1.0`、`year_days` 默认
   `365.2422`，`aspect_orbs` 默认沿用本命盘五项主要相位容许度。时间压缩
   复用 `secondary_progression_moment` 的同一公式与错误语义；目标早于本命
   按次限默认规则拒绝，本轮不提供逆向太阳弧。
2. 新增 `build_solar_arc_chart(provider, natal, target_jd_tdb, options)`：
   先用次限压缩把目标 TDB 映射为推进 TDB，再由同一 provider 在推进 TDB
   求太阳视黄经；太阳弧为
   `arc_deg = normalize(推进太阳 − 本命太阳)`（[0, 360)）。返回的
   `SolarArcChart::moment` 保留本命/目标/推进 TDB 与年龄。
3. 方向十曜：`SolarArcBodyPosition` 按 `kBodyOrder` 排列，黄经统一为
   `normalize(本命黄经 + arc_deg)`，星座/度数由方向黄经求，宫位按本命
   十二宫宫头求；不保留或重算本命星体速度/逆行，也不生成方向自身
   上升/中天、宫头或方向星体之间的相位。
4. 相位：`SolarArcAspect` 按方向十曜（外层）× 本命十曜（内层）的 10×10
   组合计算，记录 `directed_body`/`natal_body`、相位类型、精确相位角、
   实际角距与容许度误差；沿用最小误差规则，包含方向同曜对本命同曜在
   容许度内的组合。相位容许度非法、目标/本命输入非法、星历失败或本命
   宫头不覆盖时返回错误。
5. 测试：
   - `qizheng.western` 桩 provider 以 30 年目标核对推进日期、年龄
     `30.0`、太阳弧 `28.5°`、方向十曜黄经/星座/宫位（共 23 条方向→本命
     相位）、方向太阴→本命太阳冲相（角距 179.5°、容许度 0.5°）、零岁
     （弧 0、星体与本命一致、太阳同曜合相）与自定义推进率/回归年长度；
     另覆盖非法容许度、目标早于本命、非有限目标/本命黄经、本命宫头无
     覆盖与 provider 失败；
   - `qizheng.chart_jpl` 真实 DE440s 在示例盘后 30 年核对年龄、推进 TDB、
     太阳弧与 provider 推进太阳−本命太阳一致、全部方向十曜黄经/星座/
     本命宫位与相位非空（阈值按既有 `near` 约定）。

## 后果

- 领域层可独立计算太阳弧角；应用太阳弧角盘种可直接使用该结构构建视图与
  双轮圆盘（内圈本命、外圈方向十曜，按本命宫头），无需再调用星历。
- 本轮不新增 `ChartKind`、盘种菜单项、输入面板字段、LAP 对象或截图；
  应用“太阳弧角”页面与相关交互仍为后续工作。
- 次限推运、流年、返照、关系、组合盘及既有应用页面不变；README、
  WESTERN、APP 与 AGENTS 的边界同步更新。

## 参考

- [WESTERN.md](../WESTERN.md)、[APP.md](../APP.md)、
  [README.md](../../README.md)、[AGENTS.md](../../AGENTS.md)；
- [western.hpp](../../include/qizheng/western.hpp)、
  [western.cpp](../../src/western.cpp)、
  [western_test.cpp](../../tests/western_test.cpp)、
  [chart_jpl_test.cpp](../../tests/chart_jpl_test.cpp)；
- [ADR-0031](0031-western-transit-domain.md)、
  [ADR-0033](0033-western-secondary-progression.md)；
- Java 版语义参考（仅查阅，不复制代码）：
  [ChartMode.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/ChartMode.java)、
  [ChartData.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/ChartData.java)。
