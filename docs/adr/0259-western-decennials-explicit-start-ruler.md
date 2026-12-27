# ADR-0259：西洋希腊十年显式起算主星

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：在 `DecennialsOptions` 末尾追加
  `std::optional<ClassicalRuler> first_ruler`（默认 `std::nullopt`）；
  `decennials` 在给出时以该古典主星为序列第一位，其余六曜按黄经从它起
  的顺行弧升序排列；默认宗派光体起算与既有结果不变；位于
  `qizheng::western` 核心库；不修改 `Chart`、星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0170](0170-western-decennials.md) 的后续说明；
  不新增星历、数据文件、依赖或页面
- 后续扩展：[ADR-0262](0262-western-decennials-start-rules.md) 追加
  `DecennialsStartRule` 与 `DecennialsOptions::start_rule`，可自动推导
  另一光体、上升之后行星与上升主星；`first_ruler` 显式起算语义不变
- 承接：[ADR-0170](0170-western-decennials.md) 的宗派光体起算、
  [ADR-0256](0256-western-decennials-l3-l4.md) 的 L3/L4，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 15 域“希腊十年”的
  “其他起算约定”缺口
- 决定：提供显式起算主星选项，由调用方表达副光体、上升主星或首年小限
  主星等起算约定；不自动推导这些变体（后续由 ADR-0262 提供
  `start_rule` 推导）

## 背景

ADR-0170 固定起算光体为昼生太阳、夜生月亮，并按本命黄经从该光体起
排序其余六曜；范围注明不包含其他起算约定。公开资料列出若干分支：
有的从另一光体起、有的从上升点之后的行星起、有的从首年小限主星起。
这些约定都需要调用方先决定“谁是起算主星”，然后本命黄经序列规则不变。
若在库内自动推导“上升主星”或“首年小限主星”，会牵入宫头、小限与
派生规则；因此本轮只增加显式输入，把选择权留给调用方，同时保持
序列公式、L1..L4 细分与截断规则不变。

## 决定

1. `DecennialsOptions` 末尾追加 `std::optional<ClassicalRuler> first_ruler;`，
   默认 `std::nullopt`（沿用昼夜光体起算）。结构体追加在末尾，不改变
   既有字段顺序与默认行为。
2. `first_ruler` 有值时：
   - 必须是七古典主星之一（太阳、月亮、水星、金星、火星、木星、土星）；
     其他枚举值返回错误 `decennials first_ruler is invalid`；
   - 以该主星为 `sequence[0]`；其余六曜按
     `normalize_degrees(黄经 - 起算主星黄经)` 的顺行弧升序排列，绕白羊
     0° 继续；两颗不同行星黄经相等（或与起算主星同黄经）时返回错误
     `decennials cannot order a classical planet at the same longitude as
     the starting ruler`；
   - `DecennialsSet::first_ruler` 回显实际起算主星；`day_chart` 仍按
     太阳几何高度判定并照常回显，不因显式起算主星而改变。
3. 默认 `std::nullopt` 时行为与 ADR-0170 完全一致：昼生太阳、夜生月亮，
   其余六曜从该光体起按黄道弧排序。
4. L1 的 129 个月循环、L2 小年月数、L3/L4 按小年比例递归再分、末段
   截断与跨度/年长校验全部沿用既有规则，只是序列第一位由 `first_ruler`
   决定；子周期仍从各主周期主星起沿同一序列循环。
5. 不自动推导副光体/上升主星/首年小限主星等变体（调用方用已有领域 API
   求得主星后传入）；不实现其他固定序列、其他年制、其他小年表、“重复
   129 天周期”变体、解释文本、盘面或 LAP；不调用星历、不修改 `Chart`。

## 依据

- 希腊十年的 129 个月、光体起算与“从另一光体、上升点之后行星或首年
  小限主星起算”的分歧说明参考
  [Decennials: Planetary Periods of Life](https://astrobot.chat/en/library/knowledge/techniques/ancient/decennials)
  的 Disputed cases 与 Calculation 两节；本仓库不把其中任一分支定为唯一
  传统，而是提供显式的 `first_ruler` 让调用方选择；
- 序列按黄经顺行弧排序、L1..L4 与截断规则沿用 ADR-0170、
  ADR-0256；未引入任何第三方代码、数据表、字符串或运行时依赖。

## 验证

- 桩测试（`tests/western_test.cpp`）：
  - 日照与夜照盘默认结果不变；
  - 显式太阳：日盘与默认逐项一致；夜盘（太阳非宗派光体）序列为
    太阳、水星、金星、火星、木星、月亮、土星，`day_chart` 仍为 false，
    8 个 L1 与默认时间边界一致；
  - 显式月亮：日盘（月亮非宗派光体）序列为 月亮、土星、太阳、水星、
    金星、火星、木星；
  - 显式土星：日盘与夜盘序列均为 土星、太阳、水星、金星、火星、木星、
    月亮，`day_chart` 各自保持；
  - 非法枚举值 `static_cast<ClassicalRuler>(7)` 返回错误；把另一行星
    黄经设成与显式起算主星相同则返回同经错误。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：显式土星起算的
  `first_ruler`、按本命黄经独立排序的七项序列、8 个 L1 的统治者与起止
  TDB 与默认盘逐项核对，`day_chart` 回显一致。
- 三套构建零警告、CTest（18/18、19/19、19/19）与 LAP 冒烟通过；
  Markdown 链接与 `git diff --check` 通过；应用界面与截图未改动。

## 后果

- 第 15 域仍为“部分”：已可显式指定起算主星以表达副光体、上升主星、
  首年小限主星等约定；仍缺自动推导这些约定、其他年制、重复 129 天周期
  变体、盘面/LAP 接入；25 域计数不变。
- 默认调用的结果、字段、顺序和既有 API 完全不变；只新增一个带默认值的
  选项字段与对应的错误路径。
