# ADR-0040：组合盘参考地点宫头法（领域）

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：`CompositeReferencePlace` 与
  `CompositeOptions::reference_place` 已实现；默认中点宫头法行为不变，
  `qizheng.western` 与 `qizheng.chart_jpl` 测试通过。应用输入随后由
  [ADR-0041](0041-app-composite-reference-place.md) 接入。
- 范围：组合盘领域层的宫头法与角度计算；不改动星体合成、内部相位、
  应用页面、LAP 对象或本命/返照/流年/推运/关系盘
- 承接：[ADR-0036](0036-western-composite-domain.md)、
  [ADR-0037](0037-app-western-composite-chart.md)、
  [ADR-0038](0038-app-partner-input-panel.md)
- 说明：本 ADR 只补 Java 版 `COMPOSITE` 的第二种宫头方法（参考地点法），
  不是新的盘种、显示模式或输入面板。

> 后续：[ADR-0041](0041-app-composite-reference-place.md) 已把参考地点宫头法
> 接入应用：顶部“参考地点”面板提供中点/参考地点分段与参考地点经纬度，
> 组合盘页按所选方法重建；本 ADR 的领域 API 与默认中点法不变。

## 背景

ADR-0036 已实现组合中点盘的中点宫头法：两盘十二宫头分别解缠后逐宫取
平均，并按合成中天对齐 180°。Java 版的 `composite_method` 有两个选项：
`Midpoint`（默认）与 `Reference place`。查阅 Java 版（仅查阅语义，不复制
GPL 源码）确认第二种方法为：

- 以两张盘第十宫宫头的较短弧中点为合成中天；
- 在第一盘/第二盘之外的参考地点上，反复调整地方恒星时，使该地点的
  第十宫宫头等于合成中天，再按该地点的纬度与所选宫制重新计算宫头
  （`ChartData` 的 COMPOSITE 分支与 `Calculate.computeHousesFromMidHeaven`）；
- 其真黄赤交角使用第二盘（`now`）时刻的地球定向。

组合盘没有真实时刻与地点，因此参考地点需要由调用方显式给出，不能从
两盘输入中暗中选择。

## 决定

1. 新增 `CompositeReferencePlace { GeoLocation location; HouseSystem
   house_system = HouseSystem::Placidus; }`，并在 `CompositeOptions` 增加
   `std::optional<CompositeReferencePlace> reference_place`。空值保持默认
   中点宫头法（与既有调用和测试完全兼容）；有值则使用参考地点宫头法。
2. 参考地点宫头法：
   - 合成中天取两盘第十宫宫头（归一化后）的较短弧中点，与 Java 版一致；
     中点宫头法的 `angles.midheaven_deg` 取对齐 180° 后的合成第十宫宫头，
     与这个中天最多相差 1°（Java 版两种方法也存在同样差别）；
   - 真黄赤交角取 `partner.orientation.true_obliquity_deg`（第二盘）；
     参考地点的经度必须为有限值，但宫头只由纬度、恒星时、黄赤交角与
     宫制决定，不随参考地点经度改变；
   - 由合成中天 `λ` 与真黄赤交角 `ε` 反推地方恒星时
     `θ = atan2(sin λ · cos ε, cos λ)`（等价于
     `tan θ = tan λ · cos ε`），再调用共享的 `angles(θ, ε, φ)` 与
     `house_cusps(house_system, θ, ε, φ)`；
   - 星体黄经、星座与合成盘内部相位不受宫头法影响；星体宫位按最终合成
     宫头重新判定；
   - 参考地点宫的 `angles` 为参考地点上的实际上升与合成中天：Placidus 时
     上升/中天分别等于第一/第十宫宫头；整宫制时第一宫宫头仍取上升所在
     星座起点，`angles.ascendant_deg` 保留实际上升，`angles.midheaven_deg`
     保留合成中天（因此不一定等于第十宫宫头）。
3. 校验：参考地点纬度必须在 `(-90, 90)`，经度必须有限，第二盘真黄赤交角
   必须在 `(0, 90)`，宫制必须是已知宫制；参考地点上 Placidus 不可用时
   （例如极区）直接返回错误，不静默退化为中点法或整宫制。错误信息带
   `composite reference place` 前缀；星历不被调用，双方 `Chart` 不被修改。
4. 应用层不改动：`make_western_composite_view_model` 仍传默认
   `CompositeOptions`，因此组合盘页、`state.composite`、LAP 对象与截图
   均保持中点宫头法。参考地点与方法选择需要新的应用输入设计，留待后续
   ADR；本 ADR 不增加面板字段或菜单项。
5. 测试：
   - `qizheng.western` 桩 provider：示例盘与十曜/宫头前移 30° 的伙伴盘，
     传入参考地点（赤道）核对合成中天、反推恒星时后由公开
     `angles`/`house_cusps` 得到的上升/宫头与结果一致、星体黄经和相位与
     中点法一致、宫头与中点法不同；整宫制核对宫头按上升所在星座起点
     排列且实际上升不等于第一宫宫头；同盘自合成在参考地点取本命地点与
     本命宫制时恢复本命上升/中天/宫头；非法纬度、非有限经度、极区
     Placidus、未知宫制与无效真黄赤交角均报错。
   - `qizheng.chart_jpl` 真实 DE440s：示例盘与 10 年后同地点本命盘，
     参考地点取香港（22.3193°N / 114.1694°E），核对合成中天与两盘第十
     宫宫头较短弧中点一致、Placidus 第一/第十宫宫头等于参考地点上升/
     中天、宫头按宫序完整覆盖、星体宫位按新宫头判定且黄经/相位与中点法
     一致、宫头与中点法不同；整宫制宫头为上升星座起点起每宫 30°。

## 后果

- 组合盘领域现在支持 Java 版两种宫头方法；默认行为、`CompositeChart`
  的既有字段与所有调用方保持兼容。
- 应用要在组合盘页提供参考地点，需要新增参考地点输入与方法选择；在此之前
  界面仍只呈现中点宫头法，文档不得把参考地点法写成已接入应用。
- 参考地点法需要显式参考地点与第二盘地球定向；参考地点经度不参与计算，
  但保留在结构中以保持地点语义完整。
- 本轮不实现比较盘、主限、太阳弧角、第二盘 JD 覆盖直接清除或其他宫制；
  README、WESTERN、APP 与 AGENTS 的边界同步更新。

## 参考

- [WESTERN.md](../WESTERN.md)、[APP.md](../APP.md)、[README.md](../../README.md)、
  [AGENTS.md](../../AGENTS.md)；
- [western.hpp](../../include/qizheng/western.hpp)、
  [western.cpp](../../src/western.cpp)、
  [western_test.cpp](../../tests/western_test.cpp)、
  [chart_jpl_test.cpp](../../tests/chart_jpl_test.cpp)；
- Java 版组合盘与参考地点宫头语义（仅查阅，不复制源码/资源）：
  [ChartData.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/ChartData.java)、
  [Calculate.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/Calculate.java)。
