# ADR-0179：西洋黄道释放福点/精神点自动起运与同宫前移

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增
  `zodiacal_releasing_from_chart(chart, lot, span_years, options)`；起运
  时刻取本命 `chart.request.jd_tdb`，福点由 `part_of_fortune` 求，精神点
  取福点关于上升点的镜像；福点与精神点同星座且从精神点起运时，精神点
  生效经度前移 30°；不修改 `Chart`、既有相位/盘种、应用界面、LAP 或
  截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0169](0169-western-zodiacal-releasing.md)、
  [ADR-0178](0178-western-zodiacal-releasing-deeper-levels.md)；不引入
  星历、依赖、数据文件、盘种结构或 UI 选择器
- 承接：[ADR-0064](0064-western-part-of-fortune.md)（福点领域）、
  [ADR-0159](0159-western-hermetic-lots.md)（七赫尔墨斯点）、
  [ADR-0169](0169-western-zodiacal-releasing.md)（黄道释放基础）与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 14 域“黄道释放”
- 决定：只做福点/精神点的自动起运与精神点同宫前移；峰值/角宫、任意点
  自动起运与其他同宫变体仍由后续决定

> 后续扩展：[ADR-0180](0180-western-zodiacal-releasing-peak-flags.md)
> 在本函数结果中标记 `is_angular`/`is_peak`（以福点为锚点）；显式
> `zodiacal_releasing` 仍不标记。

## 背景

黄道释放的核心周期已有显式起运接口（ADR-0169）与 L1..L4 递归扩展
（ADR-0178）。公开传统把这套时间主术用于福点与精神点：常规从福点
查看身体与物质事务，从精神点查看行动与事业；起运时刻通常是本命时刻，
起运黄经取该点的黄经。项目已有 `part_of_fortune` 与 `hermetic_lots`，
但 `zodiacal_releasing` 只接受显式黄经，调用方需要自行决定起运点、
起运时刻以及福点与精神点同宫时的处理。

福点与精神点互为关于上升点的镜像：

- 昼生：福点 = 上升 + 月 − 日，精神点 = 上升 + 日 − 月；
- 夜生：福点 = 上升 + 日 − 月，精神点 = 上升 + 月 − 日。

因此两者恒有 `福点 + 精神点 ≡ 2 × 上升 (mod 360°)`，即
`精神点 = 2 × 上升 − 福点`。公开传统还有同宫规则：若福点与精神点落在
同一星座，从精神点起运时把精神点向前移一个星座，福点不动。该规则在
现代公开研究中也被明确记录（Valens 的特殊规则）。

## 决定

1. 在 `western.hpp`/`western.cpp` 新增
   `zodiacal_releasing_from_chart(const Chart& chart, LotKind lot,
   double span_years, const ZodiacalReleasingOptions& options)`，属于
   `qizheng_core`。
2. 输入与起运点：
   - 起运时刻固定取 `chart.request.jd_tdb`；
   - `lot` 只接受 `LotKind::Fortune` 与 `LotKind::Spirit`，其他值
     （包括其他赫尔墨斯点与未知枚举）返回错误；
   - 福点复用 `part_of_fortune(chart)` 的既有校验与公式；
   - 精神点按 `normalize(2 × 上升点 − 福点)` 求，不重新计算或校验
     其他行星；该镜像与 `hermetic_lots` 的精神点公式等价；
   - 年长、跨度、`max_level` 与周期结构完全复用
     `zodiacal_releasing`，默认仍为 360 天古典年、`max_level=2`。
3. 同宫前移：
   - 当且仅当 `lot == LotKind::Spirit` 且福点与精神点处于同一星座时，
     生效起运黄经前移 30°（进入下一星座，保留度数）；福点起运永不前移；
   - 结果中的 `start_zodiac`、`start_jd_tdb` 与周期树均按生效起点；
     函数不额外返回原始 lot 黄经或“是否前移”标志，调用方可由
     `part_of_fortune` 与镜像公式自行核对；
   - 同宫判断只用黄经所在星座，不用庙旺、宫位或其他条件。
4. 错误边界：
   - `lot` 非法、本命缺太阳/月亮/上升点、地球定向或地点非法、起运
     TDB 非有限、跨度/年长/层级非法或终点溢出时返回错误；
   - 福点、时间与基础周期错误带 `zodiacal releasing from chart` 上下文；
   - 不静默改用其他 lot、其他时刻、其他年长或在同宫时跳过前移。
5. 本 ADR 不实现：峰值/角宫标记（公开说明对“四角均为峰值”还是
   “仅第十宫为峰值”有不同用法）、任意点的自动起运、其他同宫规则、
   起运前/后的宫位/相位/尊贵判断、解释文本、盘面显示、搜索或 LAP。
6. 测试：
   - 桩盘以昼生/夜生、异宫/同宫四组核对：福点 190° 与精神点 10°、
     福点 110° 与精神点 90°（同宫，精神点前移到 120°）、夜生福点 90° 与
     精神点 110°（同宫，前移到 140°）、夜生福点 10° 与精神点 190°；
     每个起点与直接 `zodiacal_releasing` 的起止、首周期与周期数一致；
   - 错误路径覆盖非 Fortune/Spirit 与未知枚举、缺太阳/月亮、非有限
     上升点、非法黄赤交角/地点/本命时间、零跨度与非法层级；
   - 真实 DE440s 以本命福点与精神点自动起运，核对起运时刻、生效起点
     星座/度数、首周期、终点以及精神点同宫时的前移结果与直接调用一致。
7. 不改应用界面；截图不变。三套构建零警告、CTest（18/18、19/19、19/19）
   与全部 29 条 LAP 通过；Markdown 链接与 `git diff --check` 通过。

## 来源与边界

- 福点与精神点的昼夜公式、镜像关系与 `hermetic_lots` 的既有口径，沿用
  ADR-0064 与 ADR-0159；公开论文参考
  [The Lots of Fortune and Spirit in Vettius Valens](https://works.hcommons.org/records/qz3w6-4kr29/files/paper.pdf?download=1)。
- 同宫精神点前移参考
  [Zodiacal Releasing (ZR): Sources, Reconstruction, and Contested Points](https://github.com/katelouie/stellium/blob/4df853d127b85f9689e0c384ac9c68448f9684f4/docs/methodology/research/zodiacal-releasing.md)
  所引 Valens 规则；原始文本参考
  [Vettius Valens, Anthology Book IV](https://ia803105.us.archive.org/24/items/livingsignsii/Vettius%20Valens%20Book%20IV_text.pdf)。
- 本仓库按公开规则自行实现，不复制上述项目的代码、数据表、字符串表或
  资源；结果仍是周期树，不是完整的黄道释放判断或解释。
