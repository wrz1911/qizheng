# ADR-0296：西洋希腊十年宗派光体受克自动改用另一光体

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`DecennialsStartRule` 末尾追加
  `SectLightOrOtherIfAfflicted`，并新增 `decennials_start_rule_name`
  名称、`DecennialsAfflictionOptions`、`DecennialsOptions::affliction` 与
  `DecennialsSet::sect_light_afflicted`；`decennials` 按受克判据在宗派
  光体与另一光体间自动选择；不修改既有起算规则的结果、`Chart`、星历、
  盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`
- 承接：[ADR-0170](0170-western-decennials.md) 的希腊十年基础、
  [ADR-0262](0262-western-decennials-start-rules.md) 的起算规则推导，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 15 域“自动判断宗派光体
  受克、其他起算规则”缺口
- 决定：新增 `SectLightOrOtherIfAfflicted` 起算规则；受克判据由
  `DecennialsAfflictionOptions` 显式配置（与火星或土星的合/刑/冲、火土
  夹持、月亮与太阳的光束下），默认开启且容许度为 3°/12°/17°

## 背景

希腊十年（Decennials）的起算主星默认取宗派光体，另一光体可由
`OtherLight` 显式选择，但 ADR-0262 明确不自动判断宗派光体是否受克后
改用另一光体。公开整理（如 Astrobot.chat 的 Decennials 条目）只写
“some begin with the other light if the sect light is afflicted”，并未
统一“受克”的定义；不同传统对受克的判据（凶星相位、夹持、光束下等）
也有差异。

本决定不把未定义的“受克”藏进默认行为，而是新增一个显式规则，并把它
采用的判据与默认容许度公开写在类型与文档中；调用方可用布尔开关与容许度
覆盖，也可显式选择 `OtherLight` 或其他规则。既有 `SectLight` 与其他规则
不变。

## 决定

1. 在 `qizheng/western.hpp`：
   - `DecennialsStartRule` 末尾追加
     `SectLightOrOtherIfAfflicted`；`decennials_start_rule_name` 返回
     “宗派光体受克用另一光体”；
   - 新增 `DecennialsAfflictionOptions`：
     - `malefic_aspects`（默认 true）、`malefic_aspect_orb_deg`
       （默认 3°，须有限、非负且 <45°）：宗派光体与火星或土星成合（0°）、
       刑（90°）或冲（180°），最小黄经角距与精确角之差不超过该值即受克；
       六合/拱不计数；
     - `besieged`（默认 true）、`besieged_orb_deg`（默认 12°，须有限、
       非负且 <180°）：宗派光体被火星与土星两侧夹持、两侧黄经间距都不超过
       该值即受克；沿用 `besiegements` 的黄经几何（不要求同星座，目标与
       某凶星同经不计）；
     - `solar_beams`（默认 true）、`solar_beams_orb_deg`（默认 17°，须
       有限、非负且 <180°）：仅夜生宗派光体（月亮）与太阳的最小黄经角距
       不超过该值即受克；对太阳不适用。
   - `DecennialsOptions` 末尾追加 `DecennialsAfflictionOptions affliction`；
     选项校验始终进行；
   - `DecennialsSet` 末尾追加 `bool sect_light_afflicted`：新规则回显是否
     受克，其他规则恒 false。
2. `decennials` 中：受克则 `first_ruler` 取另一光体，否则取宗派光体；
   `start_rule` 回显 `SectLightOrOtherIfAfflicted`；`first_ruler` 与推导
   规则同时给出仍报错；其余排序、L1..L4 与 `day_chart` 逻辑不变。
3. 只读取七曜黄经（火土夹持复用 `besiegements` 的七古典黄经口径）；不读
   宫头、黄纬、速度、相位表、地点或外行星，不调用星历，不修改 `Chart`。

## 验证

- `tests/western_test.cpp`（`qizheng.western`）新增块：
  - 日生太阳 0°、火星 90° 刑 → 受克改用月亮；夜生无硬相位/夹持 → 不受克；
  - 日生火星 120°/土星 240° 的拱相不计数；
  - 冲相（180°）受克；日生火土两侧各 10° 夹持受克、`besieged_orb_deg=5`
    时不受克、`besieged=false` 时不受克；
  - 夜生月亮距太阳 10° 受克、`solar_beams_orb_deg=5` 或关闭后不受克；
  - `malefic_aspects=false` 关闭硬相位；
  - 容许度非法（45°/180°/负/NaN）报错；与 `first_ruler` 冲突报错；
  - 名称表 6 项与未知枚举空名称；默认规则下 `sect_light_afflicted` 为
    false；
- `tests/chart_jpl_test.cpp` 真实 DE440s：以法达昼夜标志确定宗派光体，
  从本命七曜黄经独立重算三项受克判据，核对新规则的 `first_ruler` 与
  `sect_light_afflicted`。

## 后果

- 希腊十年起算规则多一个显式选项；默认规则与既有结果不变。
- “受克”是本 ADR 明确定义的判据，不是所有传统的统一口径；未实现其他
  受克定义（如凶宫落位、落陷/失势、逆行、焦伤等）与“受克后另一光体
  也受克再取上升之后行星”的连锁规则；其他起算规则、重复 129 天周期
  变体、民用历月/太阳年换算、界面/LAP 接入仍未实现。

## 来源与边界

公开整理（Astrobot.chat “Decennials: Planetary Periods of Life”，其
“Disputed cases” 只说明有传统从受克宗派光体改用另一光体，并称起算规则
应显式固定）与 Vettius Valens《Anthology》相关传统；受克判据中火土夹持
沿用本仓库 `besiegements` 的显式口径（ADR-0187），太阳附近状态沿用
ADR-0217 的公开阈值 17° 光束下；本决定自行定义组合与容许度，不复制
第三方代码、数据表或字符串。
