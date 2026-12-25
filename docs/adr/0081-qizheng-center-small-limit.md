# ADR-0081：七政圆心起限行显示小限

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：选中流年虚岁后，圆心“起限”行追加
  `小限 宫支`；圆心仍为五行，左栏命身块的小限文本与既有
  `state.flow_small_limit` 不变；真实 LAP 与流年截图已核对。
- 范围：`app/src/wheel.cpp` 的圆心文字、`docs/APP.md`、
  `docs/LAP.md`、`docs/LIMITS.md`、`docs/JAVA-RENDERING.md`、
  `README.md`、`AGENTS.md` 与流年虚岁截图；不改领域小限公式、盘圈环层、
  输入面板或 LAP 状态
- 承接：[ADR-0072](0072-qizheng-small-limit.md)、
  [ADR-0027](0027-current-limit-segment-highlight.md)、
  [ADR-0080](0080-qizheng-star-patterns-self-idle.md)
- 说明：Java 的 `center_tip` 由 `getSmallLimit` 在圆心提示给出小限；
  本轮只参照该显示位置，不复制 Java 代码或 `.prop` 表。

## 背景

领域 `small_limit_palace` 与 `ChartViewModel::flow_small_limit` 已实现，
但此前小限只在左栏命身块末行显示为“起限 X 岁 · 小限 宫支”，圆心仍只
有命宫、身宫、起限、大限与流年五行。Java 的圆心提示包含小限，且当前
圆心在选中流年时已有“大限 宫名”“流年 年柱 · N 岁”两行，补入小限可
让圆心与左栏一致，同时不引入月限/飞限等尚未确定的规则。

## 决定

1. `draw_center_text` 在选中流年虚岁（即存在 `flow_age`）时，把
   `view.flow_small_limit` 以“ · ”追加到已有的 `view.limit_age` 后：
   - 例如 `起限 15 岁 · 小限 午`；
   - 这一行改用 9.2 号 caption 文字，以容纳较长文本；圆心仍为五行，
     位置仍为 `cy-36/cy-18/cy/cy+18/cy+36`，不新增第六行；
   - `flow_small_limit` 为空时只显示起限原文；未选流年时圆心文字与
     间距完全不变。
2. 左栏命身块仍保留既有“起限 X 岁 · 小限 宫支”；两处同时显示，
   不删除已有信息。盘圈环层、大限高亮、流年高亮与页脚均不变。
3. 不新增输入、LAP 对象或 `state.*`：小限仍由已选流年虚岁和命宫推得，
   仍不按今天日期自动推算；月限、飞限、童限不在本 ADR 范围。
4. 文档注明 Java 的圆心小限提示只作为显示位置参照；本轮不复制其
   `getSmallLimit` 代码或资源。

## 验证

- 应用构建与测试：默认 18/18、应用 19/19、严格警告 19/19 零警告；
- 真实 LAP：流年 15 岁页面的圆心显示“起限 15 岁 · 小限 午”，
  `state.flow_small_limit` 仍为“小限 午”，其余状态与上一轮一致；
- 重拍 5 张七政截图，仅流年虚岁截图因圆心文案变化而更新；默认、
  四柱、盘种菜单与输入面板逐字节不变；
- 流年 1/15/25/95/96/100 岁的 `flow_small_limit` 断言仍通过。

## 来源与边界

- Java 行为参照：`ChartData` 的 `center_tip` 在 `show_now` 时通过
  `getSmallLimit(current_age, ":")` 给出小限；仅核对显示位置与格式，
  不复制代码；
- 本库小限口径见 [ADR-0072](0072-qizheng-small-limit.md) 与
  `docs/LIMITS.md`；
- 未实现：按实际当前日期/时间自动推算年龄、月限、飞限、童限；
  小限不改变星盘、四柱、大限区间或流年神煞。

## 后果

- 选流年虚岁后，圆心与左栏命身块都显示小限，用户不必只从左栏读取；
- 圆心仍保持五行与现有圆盘比例，不挤压命宫/身宫/大限/流年文字；
- 该变更只影响流年虚岁截图，其他七政与西洋页面截图不变。
