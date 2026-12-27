# ADR-0170：西洋希腊十年（Decennials）基础

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `DecennialsOptions`、`DecennialsPeriod`、
  `DecennialsSet` 与 `decennials`；实现由本命七曜黄经与昼夜判定的 L1/L2
  周期、129 个月主周期、七主周期循环与末段截断；不修改 `Chart`、既有
  相位表、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不引入星历、依赖、数据文件、盘种结构或 UI 选择器
- 后续扩展：[ADR-0256](0256-western-decennials-l3-l4.md) 追加按小年比例
  递归的 L3/L4；[ADR-0259](0259-western-decennials-explicit-start-ruler.md)
  追加显式起算主星 `first_ruler`；[ADR-0262](0262-western-decennials-start-rules.md)
  追加起算规则自动推导（`start_rule`）；本 ADR 的默认宗派光体起算与
  L1/L2 不变
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0161](0161-western-firdaria.md)（时间主领域与太阳高度昼夜判定）、
  [ADR-0169](0169-western-zodiacal-releasing.md)（相邻希腊化时间主）
  与 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“希腊十年”条目
- 决定：先交付 L1/L2 核心；使用本命盘七曜黄经与太阳高度判定昼夜，
  起算光体固定为昼生太阳/夜生月亮；主周期固定 129 个月；不实现 L3/L4、
  其他起始约定或解释层

## 背景

希腊十年（Decennials）是希腊化时间主术。公开传统把它记为七段等长的
主周期：每段 129 个月，即 10 年 9 个月；七段共 903 个月，即 75 年
3 个月。129 是七曜“小年”之和：太阳 19、月亮 25、水星 20、金星 8、
火星 15、木星 12、土星 30。每一主周期内部再按这七个数（以月为单位）
分成七个 L2 子周期，合计仍是 129 个月。

起算规则因宗派而异：昼生盘从太阳开始，夜生盘从月亮开始；随后其余
行星按它们在本命盘中的黄经，从起算光体所在黄经起沿黄道顺行方向
（跨越双鱼/白羊后继续）依次排列。这个次序是本命盘相关的，不是固定
的迦勒底顺序。子周期则从该主周期的主星起，按同一序列循环，长度取
各曜小年月数。

公开资料在细节上并不完全统一：存在从其他光体或上升主星起算的
简化/变体说法，也有把主周期长度写成各曜小年的另一种排法；另有
360 天分配年与回归年、30 天月与民用历月之间的差异。本 ADR 只实现
可明确核对的经典核心模型，并在选项中显式固定年长口径。

## 决定

1. 新增 `DecennialsOptions { year_days = 360.0; max_level = 2; }`、
   `DecennialsPeriod`（层号、主星、起止 TDB、`children`）与
   `DecennialsSet`（本命与起止 TDB、年长、层数、`day_chart`、
   `first_ruler`、七项 `sequence` 与 L1 `periods`）。函数为
   `decennials(chart, span_years, options)`；只读取 `Chart`，不调用星历。
2. 输入校验：`span_years` 正有限；`year_days` 正有限；`max_level` 只接受
   1 或 2；本命 TDB、地点与地球定向/真黄赤交角有效；日、月、水、金、火、
   木、土七曜齐全且黄经有限，太阳黄纬有限。错误显式返回。
3. 昼夜沿用 `part_of_fortune` 与法达的太阳几何高度判定（高度 `> 0°` 为
   昼生）。起算光体为昼生太阳、夜生月亮；其余六曜按
   `(黄经 - 光体黄经) mod 360` 升序排列，光体始终第一。两颗不同行星的
   顺行弧完全相等（含与光体完全同黄经）时返回错误，不私设并列规则。
4. 一月为 `year_days / 12`，默认 30 天；L1 每段固定 129 个月
   （`10.75 × year_days`），七颗行星按 `sequence` 轮流，超过一轮后重复。
   L2 在每个 L1 内从该主星起按同一序列循环，长度取该曜小年月数
   （太阳 19、月亮 25、水星 20、金星 8、火星 15、木星 12、土星 30），
   合计 129 个月。
5. 时间区间左闭右开；`start = chart.request.jd_tdb`，
   `end = start + span_years × year_days`；最后一个 L1 及其 L2 截断到
   分析终点。`max_level = 1` 时不生成 `children`。
6. 预计主周期数 `ceil(span_years / 10.75)` 超过 10000 时返回错误，避免
   极大但有限的跨度导致无界循环；终点溢出另行报错。
7. 不改 `Chart`、既有相位表、宫位、盘种、界面或 LAP；不计算 L3/L4、
   其他起始光体/主星序列、民用历月或太阳年换算、其他小年表、解释文本、
   与法达/黄道释放的混合，也不实现变体说法。
8. 不改应用界面；截图不变。三套构建零警告、CTest（18/18、19/19、19/19）
   与全部 29 条 LAP 通过；Markdown 链接与 `git diff --check` 通过。

## 来源

- 公开规则与计算步骤参考
  [Decennials: Planetary Periods of Life](https://astrobot.chat/en/library/knowledge/techniques/ancient/decennials)；
  129 个月、七主周期、光体起算、按本命黄经排序与 L2 小年月数均按该文
  的公开说明自行实现。另参考
  [Vettius Valens, Anthology（Mark T. Riley 译本整理）](https://github.com/janegca/latex-valens)
  的公开文本。本仓库只按公开规则自行编码，不复制其代码、数据表、字符串表或资源。
- 昼夜几何判定沿用本仓库既有约定，见
  [ADR-0161](0161-western-firdaria.md)、
  [ADR-0162](0162-western-profections.md) 与
  [ADR-0169](0169-western-zodiacal-releasing.md)；不把任一公开实现的
  内部结构、校验或输出 schema 混入本结果。

## 后果

- 领域层现在可以独立求希腊十年的 L1/L2、光体起算序列与末段截断，
  `Chart`、相位、盘种、界面与 LAP 不变。
- 由于起算顺序依赖本命黄经，调用方必须提供带七曜位置的 `Chart`；
  这与黄道释放的显式起运接口不同，不能混用输入约定。
- L3/L4、其他起始约定、其他月制与解释层仍属后续工作，本 ADR 不把
  这些写为已实现。
