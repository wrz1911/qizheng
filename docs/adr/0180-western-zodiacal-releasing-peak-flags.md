# ADR-0180：西洋黄道释放峰值/角宫标记

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：在 `ZodiacalReleasingPeriod` 末尾新增
  `is_angular` 与 `is_peak`；`zodiacal_releasing_from_chart` 以本命福点为
  锚点，对 L1..L4 每个周期递归标记；显式 `zodiacal_releasing` 不标记；
  不修改周期长度、LB、起运点、同宫前移、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0169](0169-western-zodiacal-releasing.md)、
  [ADR-0178](0178-western-zodiacal-releasing-deeper-levels.md)、
  [ADR-0179](0179-western-zodiacal-releasing-lot-start.md)；不引入星历、
  依赖、数据文件、盘种结构或 UI 选择器
- 承接：[ADR-0169](0169-western-zodiacal-releasing.md)（黄道释放基础）、
  [ADR-0178](0178-western-zodiacal-releasing-deeper-levels.md)（L3/L4）、
  [ADR-0179](0179-western-zodiacal-releasing-lot-start.md)（福点/精神点
  自动起运）与 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 14 域
  “黄道释放”
- 决定：把公开资料中的“角宫”与“峰值”拆成两个字段；角为福点起的
  1/4/7/10 四个星座，峰值为其中第十宫；只由具有本命福点的自动起运
  路径标记

> 后续扩展：[ADR-0188](0188-western-zodiacal-releasing-grades-and-explicit-start.md)
> 增加 major/moderate/minor 分级与按盘显式黄经起运；本 ADR 的
> `is_angular`/`is_peak` 语义不变。

## 背景

黄道释放的公开说明通常把福点起的四角星座（1st、4th、7th、10th，
含头计数）称为角宫/峰值期，但具体软件与文献对“峰值”一词的用法有
分歧：

- 部分资料把四个角宫统称为峰值（peak/angular）；
- 部分资料把四角都列为角宫，而把第十宫单独称为峰值（peak），
  并进一步把 1st/10th 称为 major、7th 称为 moderate、4th 称为 minor；
- 福点是这些标记的锚点，即使从精神点或其他点起运，角宫/峰值仍相对
  福点判断。

本仓库已有显式起运接口与福点/精神点自动起运接口。显式接口只接收
时间与黄经，并不知道福点，因此不能安全地猜测锚点；自动起运接口已由
ADR-0179 从 `Chart` 求出福点，适合作为峰值/角宫标记的唯一入口。

## 决定

1. 在 `ZodiacalReleasingPeriod` 末尾（`children` 之后）新增两个字段，
   默认均为 false，保持既有字段顺序与聚合初始化兼容：
   - `is_angular`：该周期星座位于福点起的 1st/4th/7th/10th 之一；
   - `is_peak`：该周期星座位于福点起的第十宫。
2. 映射固定为含头计数：
   `offset = (period_sign − fortune_sign + 12) mod 12`；
   `angular = offset ∈ {0, 3, 6, 9}`，`peak = offset == 9`。
   四角中第十宫同时为 `is_angular=true` 与 `is_peak=true`；其余三角为
   `is_angular=true`、`is_peak=false`；非角宫两者均为 false。
3. 标记只由 `zodiacal_releasing_from_chart` 执行，锚点为该函数求得的
   本命福点；福点不随起运 lot 改变。精神点与福点同宫前移时，标记仍
   相对原始福点判断。所有层级（L1..L4）的每个周期都标记，调用方自行
   按层筛选。
4. 标记是元数据，不改变周期长度、LB、截断、起运点、同宫前移、年长或
   层级；显式 `zodiacal_releasing` 不接收福点，周期字段保持 false，
   以免把起运 longitude 误当福点。
5. 不实现 major/moderate/minor 细分、其他峰值约定、显式黄经起运时的
   峰值标记、任意点自动起运、解释文本、盘面显示或 LAP。
6. 测试：
   - 桩盘在自动起运的全部八组（昼/夜 × 福点/精神点 × 异宫/同宫）
     上递归核对所有周期的两个字段；精神点与福点同宫时仍以原始福点为
     锚点；另以 `max_level=4` 核对 L1..L4 均被标记；
   - 显式 `zodiacal_releasing` 的周期字段保持 false；
   - 真实 DE440s 对福点/精神点自动起运树递归核对字段与福点锚点一致；
   - 错误路径沿用 ADR-0179 的 lot/日月/上升点/定向/地点/时间/跨度/
     层级检查，不因标记而改变。
7. 不改应用界面；截图不变。三套构建零警告、CTest（18/18、19/19、19/19）
   与全部 29 条 LAP 通过；Markdown 链接与 `git diff --check` 通过。

## 来源与边界

- 角宫（1st/4th/7th/10th）与“福点是标记锚点”的用法参考
  [Zodiacal Releasing (Aphesis) 文档](https://github.com/g-battaglia/kerykeion/blob/b81527d689991f806f8ea991364b7c3fed4c4c41/site/docs/zodiacal_releasing_factory.md)
  与 [ZR: Sources, Reconstruction, and Contested Points](https://github.com/katelouie/stellium/blob/4df853d127b85f9689e0c384ac9c68448f9684f4/docs/methodology/research/zodiacal-releasing.md)。
- 把四角统称 angular 而把第十宫单列 peak 的用例参考
  [stellium CHANGELOG](https://github.com/katelouie/stellium/blob/main/CHANGELOG.md)
  的 “Peak and Angular Detection”；1st/10th major、7th moderate、
  4th minor 的层级用法参考
  [Major Peak Period](https://www.augurine.com/tools/major-peak-period)。
- 本仓库只按公开规则自行实现字段与判断，不复制上述项目的代码、数据表、
  字符串表或资源；本 ADR 不声称统一各流派的“峰值”命名。
