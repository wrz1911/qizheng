# ADR-0031：西洋流年叠盘领域

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：`qizheng::western::build_transit_chart` 已实现，
  提供流年十曜、本命落宫和流年→本命主要相位；桩 provider 与真实 DE440s
  测试通过。应用流年双轮页与流年时刻输入由
  [ADR-0032](0032-app-western-transit-chart.md) 接入。
- 范围：西洋流年叠盘领域；不改本命盘、返照、应用盘种菜单、输入面板或
  页面布局
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0029](0029-western-return-moments.md)、
  [ADR-0030](0030-app-western-return-charts.md)
- 说明：流年叠盘是新的后续盘种类型，不是盘内显示模式；应用接入时仍须
  遵守每个盘种单一整页、浅色与信息常显的约束。

## 背景

ADR-0030 已完成太阳/太阴返照的应用接入。按推进顺序，下一步是流年
（transit）。Java 版的盘种列表与交互语义已经核对：

- `ChartMode` 的本命之后依次定义 `SOLAR_RETURN_MODE`、
  `LUNAR_RETURN_MODE`、`RELATIONSHIP_MODE`、`COMPOSITE_MODE`、
  `TRANSIT_MODE`（注释为 dual ring mode 的起点）、主限、次限、太阳弧角
  与比较模式；流年作为独立盘种，而不是本命盘的一个显示开关；
- `TransitDialog` 为流年模式提供流年日期，并可在起始日期、跨度和容许度
  范围内搜索流年相位；`Transit` 数据对象保存流年时刻、黄经、来源星体、
  目标星体与相位索引，用于搜索表；
- 本次只查阅类型名称和交互语义，不复制 Java 实现、数据、界面或其他
  GPL 资源；本项目的星体位置、速度、宫位与相位均由本仓库代码和现有
  JPL 星历计算。

在应用双轮页之前，领域层需要先明确“本命盘 + 流年十曜 + 流年对本命的
相位”这一数据模型。现有 `Chart` 已提供本命十曜与本命宫头，
`AspectOrbs` 与相位匹配规则也已在本命盘中实现；若在界面层临时拼算
流年落宫或相位，会违反 ADR-0016 的分层要求。

## 决定

1. 新增流年领域 API：

   `build_transit_chart(provider, natal, transit_jd_tdb, options)` 返回
   `TransitChart`。`TransitChart` 保存流年 TDB 时刻、按 `kBodyOrder`
   排列的 `TransitBodyPosition` 数组与 `TransitAspect` 列表；不把本命
   `Chart` 重复拷贝进结果。输入的本命盘已经由 `build_chart` 建立。
2. 流年十曜按同一 provider 在 `transit_jd_tdb` 计算视地心黄经；
   位置、星座、速度与逆行的口径与本命盘一致（速度仍为 ±0.5 天中心
   差分，仅用于判断逆行与显示）。`TransitBodyPosition::natal_house`
   由流年黄经套入本命宫头得到，1..12；它不是流年时刻自身的宫位。
3. `TransitAspect` 只记录流年十曜→本命十曜的主要相位，双方字段分别
   为 `transit_body` 与 `natal_body`。对流年十曜 10 个、本命十曜 10 个
   的全部 100 对逐一按现有五项相位与容许度规则匹配；同一对仍有多个
   候选时取误差最小者，误差相同按合、六合、刑、拱、冲的顺序保留先者。
   相位列表按流年星体外层、本命星体内层固定顺序输出。
4. `TransitOptions` 显式保存 `AspectOrbs`，默认值沿用本命盘默认值；
   调用方可覆盖。容许度为负或非有限时在调用 provider 前返回错误。
5. 本轮不计算流年时刻自身的上升/中天与宫头，不计算流年星体之间的
   相位，不做流年范围搜索，也不增加命令行参数、输入面板字段或应用
   菜单项。流年星体对本命上升/中天/宫头的相位留待后续明确扩展。
6. 领域输入只要求流年 TDB，因为流年星体位置不需要 UT1/TT；流年时刻的
   UT1/TT 换算由应用层在显示时间时显式调用现有时间 API，不由本函数
   隐式决定。本命黄经或宫头不完整、流年 TDB 非有限、容许度非法或
   provider 失败时返回错误。
7. 测试同时覆盖桩 provider 与真实 DE440s：桩盘核对流年位置、速度、
   本命落宫、27 条相位、边界容许度、自定义/全零容许度与错误路径；
   真实盘核对 40 条相位、流年太阳→本命海王刑相、木星逆行/速度和本命
   落宫，并核对流年黄经与 provider 一致。

## 后果

- 应用下一步可以直接在本命盘内圈之外绘制流年十曜，并用
  `TransitChart::aspects` 生成流年→本命相位表；界面层不需要重新计算
  流年位置或相位。
- 领域结果不包含流年角度/宫位，因此应用不能用它显示流年上升、中天或
  流年宫头；若需要，应在后续 ADR 中新增明确的请求/结果类型，不能把
  本命宫头误当成流年宫头。
- 当前流年相位表是某一时刻的静态列表，不是 Java 版 `Transit` 搜索表；
  日期范围扫描、事件日期与前后照相位判断仍待后续里程碑。
- 新增 API 仍只依赖现有 provider 接口、本命盘与公开相位定义；未引入
  Swiss Ephemeris、`.se1`、Moira 代码或资源。

## 参考

- [WESTERN.md](../WESTERN.md)、[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0029](0029-western-return-moments.md)、
  [ADR-0030](0030-app-western-return-charts.md)；
- [western.hpp](../../include/qizheng/western.hpp)、
  [western.cpp](../../src/western.cpp)、
  [western_test.cpp](../../tests/western_test.cpp)、
  [chart_jpl_test.cpp](../../tests/chart_jpl_test.cpp)；
- Java 版盘种与流年语义参考（仅查阅，不复制）：
  [ChartMode.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/ChartMode.java)、
  [Transit.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/Transit.java)、
  [TransitDialog.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/moira/TransitDialog.java)。
