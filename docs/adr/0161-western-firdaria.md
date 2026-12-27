# ADR-0161：法达（Firdaria）领域

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `FirdariaRuler`、`FirdariaNodePlacement`、
  `FirdariaOptions`、`FirdariaSubperiod`、`FirdariaMajorPeriod`、
  `FirdariaSet`、`FirdariaMoment`、`firdaria_periods`、`firdaria_at` 与
  `firdaria_ruler_name`；实现主/子周期、昼夜序、节点位与可选两轮；不修改
  `Chart`、相位、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不引入星历、依赖、数据、盘种结构或 UI 选择器
- 后续扩展：[ADR-0212](0212-western-firdaria-ab-subperiods.md) 增加显式
  AB 比例法子周期；[ADR-0251](0251-western-firdaria-node-subperiods.md)
  与 [ADR-0258](0258-western-firdaria-ab-node-subperiods.md) 追加节点
  主周期细分；[ADR-0260](0260-western-firdaria-third-level.md) 追加第三层
  细分；本 ADR 的默认七等分、主周期与节点位语义不变
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0064](0064-western-part-of-fortune.md)（同一太阳几何高度昼夜判定）
  与 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“法达”条目
- 决定：只按公开传统规则和已建本命盘计算法达主/子周期；不引入第三方
  软件表、代码或数据；本 ADR 的决定不包含现代 AB 比例法（后续由
  ADR-0212 提供）

## 背景

缺口对照把“法达”列为缺失领域，并记录了昼/夜序、子周期、节点位与可选
两轮等用户可见能力。既有 `Chart` 已包含本命 TDB 时刻、太阳位置、真黄赤
交角、GAST 与地点，足以按公开传统规则判定昼夜并从本命时刻起算；因此
无需新的星历或数据。

公开资料显示：

- 七颗古典行星主周期长度固定为太阳 10、金星 8、水星 13、月亮 9、
  土星 11、木星 12、火星 7 年，共 70 年；北交点 3 年、南交点 2 年，
  含节点共 75 年；
- 昼生从太阳开始，夜生从月亮开始，随后沿迦勒底顺序循环；
- 每颗行星的主周期分成七个等长行星子周期，从该主周期统治者起沿同一
  迦勒底顺序循环；节点主周期不细分；
- 昼/夜由太阳在地平线上方还是下方判定；
- 夜生盘南北交点的位置存在分歧：阿布·马沙尔/比鲁尼一系把交点放在
  七曜之后（70–75 岁），博纳蒂/佐勒一系把交点放在火星之后（夜生
  39–44 岁）；昼生两法相同；
- 75 年之后周期按同样顺序重新开始；年长在传统文献中没有统一到日，
  现代实现使用不同的回归年常数。

本项目已有 `part_of_fortune` 与 `hermetic_lots` 共用的太阳几何高度昼夜
判定；本轮复用该口径，不另立“日出/日落”定义。

## 决定

1. 新增 `FirdariaRuler`（太阳、月亮、水星、金星、火星、木星、土星、
   北交点、南交点）、`FirdariaNodePlacement`（`AfterAllPlanets` /
   `AfterMars`）、`FirdariaOptions`、`FirdariaSubperiod`、
   `FirdariaMajorPeriod`、`FirdariaSet`、`FirdariaMoment`、
   `firdaria_periods`、`firdaria_at` 与 `firdaria_ruler_name`。
   `firdaria_ruler_name` 返回“太阳”“月亮”“水星”“金星”“火星”
   “木星”“土星”“北交点”“南交点”，未知枚举值为空。
2. 昼夜与 `part_of_fortune` 共用太阳几何高度判定：高度 `> 0°` 为昼生，
   否则夜生。只要求太阳位置存在且黄经/黄纬有限、真黄赤交角在
   `(0, 90)`、GAST 与地点经纬度有限合法；不要求十曜齐全、宫头或相位。
3. 主周期顺序由 `FirdariaRuler` 的迦勒底顺序与昼夜起点共同决定：
   昼生 `Sun, Venus, Mercury, Moon, Saturn, Jupiter, Mars`，夜生
   `Moon, Saturn, Jupiter, Mars, Sun, Venus, Mercury`。长度按第 2 节
   的固定年数；`include_nodes=false` 时只保留七颗行星（一轮 70 年），
   为真时追加北交点 3 年与南交点 2 年（一轮 75 年）。节点主周期不
   生成子周期。
4. `FirdariaNodePlacement::AfterAllPlanets` 是默认值：昼生与夜生都在
   七曜之后追加交点（夜生由 70 岁开始）。`AfterMars` 只在夜生改变顺序：
   在火星之后立即插入北交点、南交点（39–44 岁），然后继续太阳、金星、
   水星；昼生两种排法结果相同。调用方若排除节点，`node_placement` 仍
   必须是合法枚举。
5. 每颗行星主周期分成七个等长行星子周期；子周期从该主周期统治者起按
   迦勒底顺序循环。节点主周期的 `subperiods` 为空。主周期与子周期都保存
   起止年龄、起止 TDB 时刻和统治者，结果顺序固定。
6. 以 `chart.request.jd_tdb` 为本命时刻；年龄按
   `age_years = (target_jd_tdb - natal_jd_tdb) / year_days`，反算
   `jd_tdb = natal_jd_tdb + age_years * year_days`。`year_days` 默认
   `365.2422`（沿用次限推运的回归年常量），可由调用方显式覆盖；不按
   民用生日、历法月或系统时钟计年。
7. `FirdariaOptions::cycle_count` 默认 1，只接受 1 或 2；第一轮之后按
   同一顺序重复一轮，因此含节点覆盖 150 年、不含节点覆盖 140 年。
   该选项对应公开传统中 75 年后周期重新开始的规则，并在本项目中显式
   暴露“两轮”开关。
8. `firdaria_at` 按左闭右开区间查找目标 TDB 所在的主周期与子周期；
   节点主周期返回空 `std::optional` 子周期。目标早于本命或不在本次周期
   表范围内时返回错误；不自动延长轮数。
9. 输入校验：`year_days` 正有限；`cycle_count` 为 1 或 2；节点排法为
   合法枚举；本命 TDB 有限；太阳存在且黄经/黄纬有限；GAST 有限；真黄赤
   交角在 `(0, 90)`；经度有限且纬度在 `(-90, 90)`。错误显式返回，不
   静默选择昼夜、节点位或年长。
10. 本函数不调用星历、不修改 `Chart`、不写入相位、现有宫位表、盘种
    视图、应用界面或 LAP；不计算现代 AB 比例法、节点子周期、中世纪
    小限、黄道释放或希腊十年。
11. 测试：
    - 桩盘以太阳 0°、赤道地点、真黄赤交角与 GAST 0°/180° 区分昼夜，
      核对昼生/夜生主周期顺序、起止年龄、起止 TDB，七个子周期及其
      迦勒底循环、节点主周期无子周期；
    - 核对夜生 `AfterAllPlanets` 与 `AfterMars` 两派（40 岁在交点、
      44 岁进入太阳主周期）、昼生两派一致、`include_nodes=false`、
      `cycle_count=2`（第二轮从太阳/月亮重新开始）与自定义
      `year_days`；
    - `firdaria_at` 核对出生点、主周期与子周期边界、节点主周期无子周期、
      第二轮起点、早于本命/超出末轮/非有限目标；
    - 错误路径覆盖缺太阳、非有限太阳黄经/黄纬、非有限本命时刻、
      非有限 GAST、非法黄赤交角、非法地点、非法年长、轮数与节点排法；
    - 真实 DE440s 本命盘核对 9 个主周期、首轮合计 75 年、首周期统治者
      与昼夜一致、行星主周期七个子周期、`firdaria_at` 出生与节点查询、
      不含节点及两轮周期。
12. 不改应用界面；截图不变。三套构建零警告、CTest（18/18、19/19、19/19）
    与全部 29 条 LAP 通过；Markdown 链接与 `git diff --check` 通过。

## 后果

- 领域层现在可以直接从本命盘取得 75 年（或 70 年）法达周期表和任意
  目标时刻所在的主/子周期，且节点位置、是否含节点与轮数都是显式选项，
  不把有争议的夜生节点排法藏在默认行为之外。
- 法达仍与相位、盘面和 LAP 分离；应用层若要显示时间主星表，需要另行
  设计页面、标签与当前时刻的交互，而不是把本 ADR 扩展到 UI。

## 来源与边界

- 公开传统规则的整理参考 [Firdaria](https://en.wikipedia.org/wiki/Firdaria)
  （主周期年数、昼/夜序、子周期、节点长度、75 年后重来与节点位置分歧）
  与 [Firdaria Node Placement](https://astrologynew.com/blog/tutorials/firdaria-node-placement/)
  （夜生两派与“节点主周期不细分”的历史综述）；本仓库只据这些公开的
  规则描述自行实现，不复制其代码、数据表、字符串表或资源。
- 年长 `365.2422` 沿用本仓库次限推运的回归年约定（见
  [ADR-0033](0033-western-secondary-progression.md) 与
  `SecondaryProgressionOptions::year_days`）；它不是传统文献的固定日数，
  可由调用方显式覆盖。
- 昼夜判定沿用 [ADR-0064](0064-western-part-of-fortune.md) 的太阳几何
  高度口径；不采用第三方软件的日出/日落时刻或隐藏时区设置。
- 现代 AB 比例法、节点子周期与应用层时间主星页面不在本 ADR 范围；若
  后续需要，须先用公开资料另行设计，不修改本 ADR 的传统周期语义。

## 后续

- 节点主周期可选七等分细分由
  [ADR-0251](0251-western-firdaria-node-subperiods.md) 的
  `include_node_subperiods` 提供；默认关闭，本 ADR 的节点主周期不细分
  口径不变。
