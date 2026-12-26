# ADR-0171：西洋相位格局（Aspect Patterns）基础

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `AspectPatternKind`、`AspectPattern`、
  `AspectPatternOptions`、`AspectPatternSet`、`aspect_patterns` 与
  `aspect_pattern_name`；实现大三角、T 三角、大十字、Yod、风筝、
  神秘矩形与同星座星群；不修改 `Chart`、既有相位表、盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不引入星历、依赖、数据文件、盘种结构或 UI 选择器
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0156](0156-western-secondary-aspects.md)（相位与容许度）、
  [ADR-0165](0165-western-midpoint-aspects.md)（相邻的多点几何域）
  与 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“格局”条目
- 决定：先交付基于十曜黄经的七类几何格局；使用独立、可逐项覆盖的
  格局容许度；不实现摇篮/Group/大六合等变体，也不做解释层

> 后续扩展：[ADR-0182](0182-western-aspect-pattern-variants.md) 增加
> 摇篮与大六合；本 ADR 的基础七类、选项、成员顺序与容许度约定不变。

## 背景

西方相位格局是由三颗或更多星曜通过多个相位首尾相接形成的闭合几何图形。
它不同于单个相位：必须检查所有组成相位是否实际存在，且容许度通常比
普通相位网格更紧，否则会出现看似图形、实际不闭合的“近似格局”。

公开教学资料把常见格局归纳为：三个星曜两两拱相的大三角；两曜对冲、
第三曜与二者皆刑的 T 三角；两两对冲且四边皆刑的大十字；两曜六合、
第三曜与二者皆梅花相的 Yod；大三角加一曜、该曜与一个顶点对冲并与另两
顶点六合的 kite；两组对冲、两侧为两拱两六合的神秘矩形；以及同一星座
或窄合相内三颗以上星曜的星群（stellium）。

这些名称的几何定义在各家整理中基本一致，但容许度、是否要求同元素/
同模式、是否计入外行星与角点、以及子格局是否同时报告，做法并不统一。
本项目先实现十曜之间的纯黄经几何，不把任何一套容许度或解释文本当成
唯一传统。

## 决定

1. 新增 `AspectPatternKind`（`GrandTrine`、`TSquare`、`GrandCross`、
   `Yod`、`Kite`、`MysticRectangle`、`Stellium`）、`AspectPattern`
   （类型、组成星曜、仅星群使用的共同星座）、`AspectPatternOptions`、
   `AspectPatternSet`、`aspect_patterns(chart, options)` 与
   `aspect_pattern_name`。结果 `body_count` 为参与检测的十曜数。
2. 只读取 `Chart::bodies` 的十曜黄经（按 `kBodyOrder`），不读取
   `Chart::aspects`、宫头、角度、虚点、阿拉伯点或中点；不需要地球定向
   或纬度，不调用星历，不修改 `Chart`。
3. 各相位类型使用独立的容许度，默认值取公开教学资料的格局工作范围：
   六合 5°、刑 6°、拱 6°、冲 6°、梅花 3°。判定为
   `|实际最小角距 - 精确角| <= orb`；调用方可逐项覆盖。这是显式的
   项目入口约定，不声称是各传统统一的唯一数值。
4. 星群按归一化黄经每 30° 一宫的同星座分组，要求同一星座内至少
   `min_stellium_bodies` 颗星曜；默认 3，只接受 3..10。本 ADR 的星群
   口径是“同星座”，不是全盘合相角宽度。
5. 所有可行的子格局都列出：例如大十字中的每个 T 三角仍单独报告；
   风筝会同时报告其大三角。每个四曜集合至多取一种对角配对，星群每个
   星座只报告一组。
6. 成员顺序固定并写入公开注释：大三角与星群按 `Body` 枚举序；T 三角、
   Yod 先列基础两曜（枚举序）再列顶点；大十字与神秘矩形列两组对冲
   （组内枚举序、组间按首曜枚举序）；风筝先列第四曜（尾），再列被其
   对冲的大三角顶点，最后列两翼（枚举序）。结果按格局类型枚举序、
   星群按星座、其余按成员次序排列。
7. 黄经非有限、任一容许度非有限或为负、`min_stellium_bodies` 不在
   3..10 时显式返回错误。
8. 不实现摇篮/梯形（Cradle/Trapeze）、缺口表所称 Group、大六合、
   半六合/半刑/五分相/补八分相等次相位格局、与角点或虚点/中点相关的
   格局、变体容许度体系、入相/出相与解释文本；不接入应用盘面或 LAP。
9. 不改应用界面；截图不变。三套构建零警告、CTest（18/18、19/19、19/19）
   与全部 29 条 LAP 通过；Markdown 链接与 `git diff --check` 通过。

## 来源

- 格局几何、闭合条件与工作容许度参考
  [Aspect Configurations: Geometry, Orbs and Practical Interpretation](https://astrobot.chat/en/library/knowledge/reference/configurations/aspect_configurations)。
  该文区分普通相位与格局，指出格局容许度通常更窄，并给出大三角/T 三角/
  大十字/Yod/风筝/神秘矩形/星群的定义与推荐范围；本仓库按这些公开规则
  自行实现检测，不复制其代码、数据表、字符串表或资源。
- 相位角与最小角距的定义沿用本仓库既有约定，见
  [ADR-0156](0156-western-secondary-aspects.md)；星群与子格局的取舍、
  成员顺序和默认容许度是本 ADR 的显式项目约定，不声称是唯一历史口径。

## 后果

- 领域层现在可以输出本命盘的七类几何格局及成员，供后续盘面、LAP 或
  解释层消费；`Chart` 与既有相位结果不变。
- 由于容许度默认较紧、且会报告所有子格局，调用方若需要“只报最外层
  图形”或不同容许度体系，需要在结果上自行筛选或覆盖选项；本 ADR 不
  提供抑制子格局或合并图形的开关。
- 摇篮/Group、大六合、次相位格局与按元素/模式、角点或虚点参与的变体
  仍属后续工作；本 ADR 不把缺口表所有格局名称写为已实现。
