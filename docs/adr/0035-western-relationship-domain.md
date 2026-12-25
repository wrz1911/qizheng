# ADR-0035：西洋关系盘（合盘）领域

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：`qizheng::western::build_relationship_chart`
  已实现；桩 provider 与真实 DE440s 测试通过。应用关系盘页与第二盘输入
  尚未接入。
- 范围：两张已建西洋本命盘之间的互落宫位与跨盘主要相位；不生成新的
  本命盘、组合中点盘或比较并排盘
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0031](0031-western-transit-domain.md)、
  [ADR-0032](0032-app-western-transit-chart.md)、
  [ADR-0033](0033-western-secondary-progression.md)、
  [ADR-0034](0034-app-western-progression-chart.md)
- 说明：关系盘是双盘类型，不是本命页的显示模式；应用仍是六盘种，接入
  关系盘时需要另行设计第二盘（第二人）输入，不能挤进现有固定七字段面板。

> 后续：[ADR-0036](0036-western-composite-domain.md) 已实现组合中点盘
> 领域；[ADR-0037](0037-app-western-composite-chart.md) 已接入组合盘
> 单轮页（第二盘由启动参数输入）；
> [ADR-0038](0038-app-partner-input-panel.md) 已接入第二盘输入面板；
> [ADR-0039](0039-app-western-relationship-chart.md) 已接入双轮关系盘
> 应用页。

## 背景

Java 版 `ChartMode` 的西洋占星子盘种顺序为：本命（NATAL）、替代本命
（ALT_NATAL）、太阳返照、太阴返照、关系（RELATIONSHIP）、组合
（COMPOSITE）、流年（TRANSIT）、主限（PRIMARY_DIRECTION）、次限推运
（SECONDARY_PROGRESSION）、太阳弧角（SOLAR_ARC）、比较（COMPARISON）。
其中 `RELATIONSHIP_MODE`、`COMPOSITE_MODE` 与 `COMPARISON_MODE` 都被
`isMultipleMode` 视为多盘类型；`hasSingleWheelMode()` 只对次限推运返回
真。关系盘排在流年与推运之前，但此前本项目先完成了单盘类技术，因此
本轮补上关系盘领域。

核对到的 Java 语义（仅查阅，不复制 GPL 源码或资源）：

- `RelationshipDialog` 只负责在 `composite_method` 列表中选择组合盘
  方法（`dialog_composite_selection`），并不配置关系相位或落宫。
- `ChartData` 中关系盘与比较盘都使用 birth 与 now 两组数据；组合盘把
  双方星体黄经取两盘之间较短弧的中点，宫头同样取中点，或由组合中天按
  `composite_method_index` 重算宫头。
- 比较盘（COMPARISON）在双轮布局中分别标注两盘名称与各自相位；关系盘
  （RELATIONSHIP）则是两盘之间的关系显示。两者与组合盘（合成出一张
  中点盘）是三种不同的双盘技术。

本项目的占星领域只使用本仓库代码、公开标准与现有 JPL 星历。两张本命盘
已经包含十曜黄经、速度/逆行、宫头等全部所需输入，因此关系盘领域不需要
重新调用星历：给定两张已建盘即可派生互落宫位与跨盘相位。组合盘需要
新增中点盘类型并决定宫头方法，比较盘需要新增并排布局，均留后续 ADR。

## 决定

1. 新增 `RelationshipOptions`（仅含 `AspectOrbs aspect_orbs`，默认沿用
   本命盘五项主要相位容许度）、`RelationshipBodyPosition`、
   `RelationshipAspect`、`RelationshipChart` 与
   `build_relationship_chart(const Chart& base, const Chart& partner,
   const RelationshipOptions& options = {})`。
2. `RelationshipChart::base_bodies` 与 `partner_bodies` 均按
   `kBodyOrder`（日、月、水、金、火、木、土、天、海、冥）排列。每行保留
   该方本命盘对应的 `ecliptic`、`zodiac`、`longitude_speed_deg_per_day`
   与 `retrograde`，并新增 `other_house`：该星曜落入对方本命宫头的宫位
   （1..12）。base 行按 partner 宫头求宫位，partner 行按 base 宫头求宫位。
3. 跨盘相位统一按 base 十曜（外层）→ partner 十曜（内层）的
   `kBodyOrder` 顺序遍历 10×10 组合；每条记录双方星体、相位类型、
   精确相位角、实际角距与容许度误差。相位匹配复用本命盘/流年的
   `AspectOrbs` 规则：多类相位同时命中时取误差最小者，边界 `orb ==
   容许度` 仍保留。不重复列出 partner→base 的反向副本。
4. 函数不调用 provider、不重建或修改任何一方 `Chart`，也不含双方各自
   的本命盘内相位、组合中点盘（星体/宫头中点）、比较盘并排显示、跨盘
   星体对上升/中天/宫头的相位、入相/出相或日期范围搜索。
5. 输入校验：`RelationshipOptions::aspect_orbs` 每项必须有限且非负；双方
   十曜黄经必须有限；双方十二宫头必须有限；宫头不完整时由
   `house_of_longitude` 返回覆盖错误；错误信息带 `base`/`partner` 前缀。
   双方可以是同一张盘（年龄 0 的自比较），这不算输入错误。
6. 测试：
   - 桩 provider：以示例本命盘为 base，伙伴盘的十曜与全部宫头整体前移
     30°，核对 25 条跨盘相位、顺序（首条太阳→太阴冲相，末条冥王→天王
     刑相）、太阳→木星合相 2°、太阳→天王合相 8° 边界、双向互落宫位与
     源盘字段复制；全零容许度保留 4 条精确相位；负容许度、非有限黄经、
     非有限宫头与宫头无覆盖均返回错误。
   - 真实 DE440s：以示例盘与 10 年后同地点本命盘构建关系盘，核对双方
     互落宫位与源盘一致、跨盘相位按 base→partner 顺序单调排列且不超出
     默认容许度。
7. 本轮不修改应用盘种菜单、输入面板或 LAP 对象；应用关系盘页需要第二
   盘的时间/地点输入，留待后续 ADR。组合盘、比较盘与主限/太阳弧角同样
   留待后续。

## 后果

- 领域层现在可对任意两张本命盘给出互落宫位与跨盘主要相位，应用可据此
  绘制关系盘页；应用仍保持六盘种与单一整页约束。
- 关系盘结果不持有两张 `Chart` 的引用，调用方负责保留双方盘面与标签；
  后续应用视图模型可自行组合标题、双方信息与相位表。
- 与流年类似，关系盘相位只比较星体黄经，不含上升/中天/宫头；若后续
  需要跨盘相位对象包含角度点，应新增显式选项而非改变默认输出。
- 尚未实现应用关系盘页、第二盘输入、组合中点盘、比较盘、主限与太阳弧
  角；README、WESTERN、AGENTS 与 APP 的“尚未完成”将同步更新。

## 参考

- [WESTERN.md](../WESTERN.md)、[APP.md](../APP.md)、[README.md](../../README.md)、
  [AGENTS.md](../../AGENTS.md)；
- [western.hpp](../../include/qizheng/western.hpp)、
  [western.cpp](../../src/western.cpp)、
  [western_test.cpp](../../tests/western_test.cpp)、
  [chart_jpl_test.cpp](../../tests/chart_jpl_test.cpp)；
- Java 版盘种与双盘语义（仅查阅，不复制源码/资源）：
  [ChartMode.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/ChartMode.java)、
  [ChartData.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/ChartData.java)、
  [RelationshipDialog.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/moira/RelationshipDialog.java)。
