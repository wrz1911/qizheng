# ADR-0256：西洋希腊十年 L3/L4（按小年比例再分）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`DecennialsOptions::max_level` 支持 1..4；
  `decennials` 在 `max_level >= 3` 时递归生成 L3/L4；L1/L2 与默认
  `max_level = 2` 的结果、字段和语义不变
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖、页面或 LAP
- 承接：[ADR-0170](0170-western-decennials.md) 的范围 7
  “不实现 L3/L4”，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  第 15 域“希腊十年”的 L3/L4 缺口
- 决定：在同一主星序列上递归按小年比例再分；不实现“重复 129 天周期”
  的 L3/L4 变体、其他起算约定或其他年制

## 背景

ADR-0170 实现了希腊十年的 L1（129 个月主周期）与 L2（各曜小年月数：
太阳 19、月亮 25、水星 20、金星 8、火星 15、木星 12、土星 30，合计
129 个月）。传统资料还允许继续细分：公开介绍指出第三层可把每个 L2
“按小年比例”（proportionally by the minor years）再分，或另用“重复
129 天周期”；前者不引入新周期长度，只是把父周期的标称长度按各曜小年
与 129 的比例分配给七个子周期。本仓库选择比例口径，并把它推广到 L4，
使任意一层都能从父周期主星起、按同一序列继续向下展开。

## 决定

1. `DecennialsOptions::max_level` 支持 1..4：
   - 1：只返回 L1；2：L1 加 L2（默认，与 ADR-0170 相同）；3：再加 L3；
     4：再加 L4。其他值返回错误
     `decennials max_level must be in 1..4`。
2. 每一级子周期：
   - 从父周期的主星起，按本命 `sequence` 循环最多展开七个子周期；
   - 实际起点从父周期起点连续累加；实际终点取
     `min(起点 + 标称长度, 父周期实际终点)`，因此被截断的父周期可能
     不足七个子周期，或其最后一个子周期被截断；
   - 区间仍为左闭右开，最后一层截断到
     `end = natal + span_years × year_days`。
3. 标称长度：
   - L1：`129 × month_days`（`month_days = year_days / 12`）；
   - L2：`minor_months(child_ruler) × month_days`，与 ADR-0170 逐位一致；
   - L3/L4：`父周期标称长度 × minor_months(child_ruler) / 129`；
     每级七个标称长度之和等于父周期标称长度（129 为七曜小年之和）。
   - 标称长度只用于推导下一级和截断上界；被截断的父周期仍按标称长度
     分出其子周期的标称长度，再按第 2 条截断到父周期实际终点。
4. `DecennialsPeriod::level` 记录实际层号（1..4），`children` 保存下一层；
   `DecennialsSet::max_level` 回显选项。L1/L2 的数据结构、顺序、字段与
   默认行为不变。
5. 其余输入与错误规则沿用 ADR-0170：七古典行星齐全且黄经有限、太阳
   黄纬有限、本命时刻/地点/地球定向有效、序列并列或与光体同黄经报错、
   跨度过大报错、终点溢出报错。
6. 不实现：L3/L4 的“重复 129 天周期”变体、其他起始光体/主星序列、
   其他小年表、民用历月或太阳年换算、解释文本、盘面显示、LAP 或其他
   时间主术的混合；不修改 `Chart`、既有相位表、盘种、界面或截图。

## 依据

- L1/L2 的规则、129 个月与各曜小年月数沿用 ADR-0170 所引公开资料；
- 第三层“按小年比例再分”的说明参考
  [Decennials: Planetary Periods of Life](https://astrobot.chat/en/library/knowledge/techniques/ancient/decennials)
  的 Sub-periods 一节（该文同时列出“重复 129 天周期”作为另一种做法，
  本 ADR 不采用），以及
  [Vettius Valens, Anthology（Mark T. Riley 译本整理）](https://github.com/janegca/latex-valens)
  的公开文本；
- 具体比例公式、递归次序与截断规则由本仓库按公开概念自行设计，不复制
  任何第三方代码、数据表、字符串表或资源，也不声称与商业软件一致。

## 验证

- `qizheng.western` 桩盘（日盘 80 年、夜盘 15 年）：
  - `max_level = 3`：L1 下 7 个 L2，每个 L2 下 7 个 L3；L3 主星按同一
    sequence 从 L2 主星起轮转；长度按 L2 标称 × 小年 / 129 独立重算；
    每级标称之和等于父标称；L2 区间之和等于 129 个月；末段截断到分析
    终点；
  - `max_level = 4`：L3 下 7 个 L4，L4 主星从 L3 主星起轮转、长度按
    L3 标称 × 小年 / 129 重算、和等于 L3 标称；最后一个 L1 的 L2/L3/L4
    逐级截断到分析终点；
  - 默认 `max_level = 2` 不生成 L3；`max_level = 1` 不生成 L2；
    `max_level = 5` 返回错误。
- `qizheng.chart_jpl` 真实 DE440s 本命盘：
  - `max_level = 2` 的既有 L1/L2 校验保持通过；
  - `max_level = 4` 时按本命序列独立重算 L3/L4 的主星、长度、起点与
    末段逐级截断。
- 三套构建零警告、CTest（18/18、19/19、19/19）与 LAP 冒烟通过；
  Markdown 链接与 `git diff --check` 通过；应用界面与截图未改动。

## 后果

- 领域层可求希腊十年的 L1..L4，比例口径由选项控制；`Chart`、既有
  相位表、盘种、界面与 LAP 不变；
- 第 15 域仍为“部分”：L1..L4 已有，仍缺其他起算约定、其他年制、
  盘面/LAP 接入与“重复 129 天周期”变体；25 域计数不变；
- 默认 `max_level = 2` 的既有调用与结果不受影响。
