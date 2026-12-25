# ADR-0036：西洋组合中点盘领域

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：`qizheng::western::build_composite_chart`
  已实现；桩 provider 与真实 DE440s 测试通过。应用组合盘页、第二盘输入
  与由合成中天重算宫头的方法尚未接入。
- 范围：两张已建西洋本命盘合成一张组合中点盘的星曜、宫头与盘内主要相位
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0035](0035-western-relationship-domain.md)
- 说明：组合盘是 Java 版多盘类型（COMPOSITE）中的中点合成技术；不是
  关系盘（两盘互落宫位/跨盘相位），也不是比较盘（并排展示两张盘）。

> 后续：[ADR-0037](0037-app-western-composite-chart.md) 已把组合中点盘
> 接入应用单轮页（第二盘由 `--partner-*` 启动参数输入）；
> [ADR-0038](0038-app-partner-input-panel.md) 已接入第二盘输入面板；
> 由合成中天重算宫头（参考地点法）已由
> [ADR-0040](0040-western-composite-reference-place.md) 在领域实现，
> 并由 [ADR-0041](0041-app-composite-reference-place.md) 接入应用面板。

## 背景

ADR-0035 已核对 Java 版 `ChartMode` 的西洋子盘顺序与多盘类型：
`RELATIONSHIP`、`COMPOSITE`、`COMPARISON` 均为多盘类型。关系盘领域已
实现两盘互落宫位与 base→partner 跨盘相位；组合盘（composite）则把
两张盘合成一张新的中点盘，是比较盘与关系盘之外的第三类多盘技术。

Java 版 `ChartData` 的 COMPOSITE 分支（仅查阅语义，不复制 GPL 源码）：

- 每颗星体取两张盘黄经的平均值；若两黄经角距大于 180°，减去 180°，
  即取较短弧的中点；合成星体状态置为 `SPEED_NORMAL`；
- 组合中天由两张盘中天取较短弧中点；
- 默认宫头方法（`composite_method_index == 0`）先把两盘宫头各自按宫序
  解缠为递增序列，再逐宫取平均；若平均后的第十宫与组合中天不在同一
  方向（差超过 1°），把整个宫头序列减 180°；
- 另一种宫头方法是由组合中天按当时地点重新计算宫头，需要额外的地点/
  观测者信息。

本项目只使用本仓库代码与公开标准。两张已建本命盘已经包含计算组合中点
盘所需的星体黄经与宫头，因此领域层可以在不调用星历的条件下派生合成盘。
第一种宫头方法（中点宫头）不需要第二盘之外的输入，适合本轮先实现；
由组合中天重算宫头需要另行定义合成地点/宫制等输入，留待后续。

## 决定

1. 新增 `CompositeOptions`（仅含 `AspectOrbs aspect_orbs`，默认沿用本命盘
   五项主要相位容许度）、`CompositeBodyPosition`、`CompositeChart` 与
   `build_composite_chart(const Chart& base, const Chart& partner,
   const CompositeOptions& options = {})`。
2. `CompositeBodyPosition` 包含 `body`、合成黄经 `longitude_deg`（[0,360)）、
   `zodiac` 与 `house`（1..12）。合成盘不计算速度与逆行：星体速度不参与
   合成，位置来自两盘黄经的中点，因此不保留任一方的速度/逆行。
3. 星曜合成：双方对应星体（按 `kBodyOrder`）的黄经取较短弧中点：
   先归一化双方黄经 `a`、`b`，`pos = (a + b) / 2`；当 `|a − b| > 180°`
   时 `pos -= 180°`，再归一化。两黄经角距恰为 180° 时取归一化算术平均
   （不移动 180°），与 Java 版的平分约定一致。
4. 宫头合成（中点宫头法）：先分别校验并解缠两张盘的十二宫头为按宫序
   递增的序列（相邻宫头不再下降时加 360°）；合成中天为两张盘第十宫宫头
   的较短弧中点；逐宫取双方解缠后宫头的平均，若平均后的第十宫与合成
   中天相差超过 1° 则把整个序列减 180°，再归一到 [0,360)。该处理与
   Java 版默认 `composite_method_index == 0` 的语义一致。`angles` 的
   `ascendant_deg` 取合成第一宫宫头、`midheaven_deg` 取合成第十宫宫头。
   本轮不实现“由组合中天重算宫头”的第二种方法。
5. 合成星体的宫位由 `house_of_longitude` 按合成宫头判定；合成盘内部相位
   按与本命盘相同的 10×10 两两组合（`first < second`，即 `kBodyOrder`
   顺序）与 `AspectOrbs` 规则计算，多类相位同时命中取误差最小者。
6. 输入校验：容许度每项有限且非负；双方十曜黄经有限；双方十二宫头必须
   各自构成按宫序排列、完整覆盖黄道的十二宫（用 `house_of_longitude`
   逐个核对宫头落在自己的宫位）；错误信息带 `base`/`partner` 前缀。
   本函数不调用 provider、不修改任何一方 `Chart`，不含双方各自盘内相位、
   跨盘相位、关系盘互落宫位、合成星体速度/逆行、比较盘并排显示或日期
   范围搜索。
7. 测试：
   - 桩 provider：示例本命盘与其十曜/宫头整体前移 30° 的伙伴盘合成后，
     核对十曜与全部宫头为 base + 15°、`ascendant`/`midheaven` 与合成
     宫头一致、星体宫位/星座与合成黄经一致、6 条内部相位及首尾顺序；
     全零容许度仅保留 1 条精确刑相；同盘自合成恢复原星体与宫头；
     跨 0° 的太阳中点（42°/350° → 16°）与 180° 平分（42°/222° → 132°）；
     负容许度、非有限黄经、宫头无覆盖与重复宫头返回错误。
   - 真实 DE440s：示例盘与 10 年后同地点本命盘合成，核对星体宫位/星座/
     顺序、合成宫头按宫序完整覆盖、上升/中天与第一/第十宫宫头一致，以及
     合成相位非空且不超默认容许度、`first < second`。
8. 本轮不修改应用盘种菜单、输入面板或 LAP 对象；组合盘应用页需要与
   关系盘共用的第二盘输入设计，留待后续 ADR。

## 后果

- 领域层现在可实现组合中点盘：不调用星历的两盘合成、合成宫头与内部
  相位；应用可在未来以独立盘种或与关系盘共用的双盘输入界面呈现。
- 合成盘没有真实时刻、地点与星体速度，因此不提供 `ChartRequest`、速度
  与逆行字段；若界面需要显示时间/地点，应由应用层明确标注合成数据来源。
- 本轮没有实现组合中天重算宫头、比较盘、主限、太阳弧角或应用双盘输入；
  README、WESTERN、APP 与 AGENTS 的边界同步更新。
- 组合盘与关系盘共用“两张已建本命盘”的输入形态；后续应用接入时应一
  并设计第二盘的输入交互，并继续保持每盘一种单一整页浅色界面。

## 参考

- [WESTERN.md](../WESTERN.md)、[APP.md](../APP.md)、[README.md](../../README.md)、
  [AGENTS.md](../../AGENTS.md)；
- [western.hpp](../../include/qizheng/western.hpp)、
  [western.cpp](../../src/western.cpp)、
  [western_test.cpp](../../tests/western_test.cpp)、
  [chart_jpl_test.cpp](../../tests/chart_jpl_test.cpp)；
- Java 版组合盘与多盘语义（仅查阅，不复制源码/资源）：
  [ChartMode.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/ChartMode.java)、
  [ChartData.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/ChartData.java)、
  [RelationshipDialog.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/moira/RelationshipDialog.java)。
