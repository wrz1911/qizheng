# ADR-0146：七政童限

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增童限领域函数；选择流年虚岁时左栏
  “命身”末行与点击中心提示按“童限、小限、飞限”顺序显示；大限年格
  提示追加童限；领域测试、应用测试、两条真实 LAP 与三套构建零警告
  通过；新增流年 5 岁童限中心提示截图
- 范围：`include/qizheng/limit.hpp`、`src/limit.cpp`、
  `app/src/view_model.*`、`app/src/wheel.cpp`、`app/src/page.cpp`、
  `app/src/main.cpp`、`tests/limit_test.cpp`、`app/tests/app_test.cpp`、
  `docs/APP.md`、`docs/LIMITS.md`、`docs/LAP.md`、
  `docs/JAVA-RENDERING.md`、`README.md`、`AGENTS.md`；不改大限环几何、
  起岁、年格刻度、流年高亮或命中优先级
- 承接：[ADR-0072](0072-qizheng-small-limit.md)、
  [ADR-0145](0145-qizheng-fly-limit.md) 的限宫显示与
  [ADR-0139](0139-qizheng-limit-year-tip.md) 的年格提示
- 决定：复用现有左栏、`state.wheel_tip` 与浮层，不新增面板、命令或
  输入对象；不复制 Java Moira 的 GPL 代码、`.prop` 表或截图资源

## 背景

Java `ChartData.getChildLimit(boolean)` 以命宫度求童限止岁，
`getChildLimit(cur_age, sep)` 用 `child_seq` 取童限宫，并在
`getLimitTip`、中心提示与流年资料中显示。公开《星学大成》童限歌为
“一命二财三疾厄，四妻五福顺行流，六岁却从官禄起，看看移到命宫休”，
宫序为命、财、疾厄、妻、福、官、迁、疾厄、妻、奴、男女、田宅、兄弟、
财、命。本仓库此前只有小限、飞限与流年虚岁，童限未实现。

## 决定

1. 在 `qizheng::limit` 新增两个函数：
   - `child_limit_end_age(degree_in_palace)`：按
     `lround(9 + degree_in_palace / 3)` 求童限止岁（虚岁，含）；非有限
     或负数返回空值。
   - `child_limit_palace(life_palace, age)`：按公开童限歌取十五宫序列，
     由命宫宫支反推；`age < 1` 或无效命宫返回空值，`age > 15` 按 Java
     的实现继续取第十五项（命宫）。
2. 命宫度取本仓库 `LimitStart::degree_in_palace`（量天尺命宫度），
   与既有大限起岁同源；不使用 Java 的 `life_sign_pos mod 30`。因此
   对同一盘，童限止岁可能与 Java 输出不同；本应用以本仓库命度口径
   和大限区间为准。
3. `ChartViewModel` 新增 `flow_child_limit`，`child_limit_text` 生成
   “童限 宫支”。选择流年虚岁后：
   - 左栏“命身”末行依次追加童限、小限、飞限，例如
     `起限 15 岁 · 童限 戌 · 小限 辰 · 飞限 子`；
   - 点击中心提示同样按“童限、小限、飞限”追加，圆心常显起限行仍
     只追加小限，避免挤压中心小圆；
   - 大限年格提示在活动年柱之后、小限之前追加童限。
   仅当虚岁不超过童限止岁时显示童限；示例盘命宫度为 12.2506°，
   童限止岁为 13，所以 15 岁不显示，5 岁显示“童限 戌”。
4. 本轮不实现月限、农历月或按当前日期自动定位；不改变大限年格、
   起岁环、流年神煞、飞限或页面布局。

## 依据

- 公开童限歌见《星学大成》卷三：
  [维基文库全览](https://zh.wikisource.org/wiki/%E6%98%9F%E5%AD%B8%E5%A4%A7%E6%88%90_(%E5%9B%9B%E5%BA%AB%E5%85%A8%E6%9B%B8%E6%9C%AC)/%E5%85%A8%E8%A6%BD)；
- Java 参照：`ChartData.getChildLimit(boolean)`、
  `getChildLimit(int, String)` 与 `getLimitTip`（仅查阅）；不复制
  `.prop` 的 `child_seq` 或 GPL 文本，十五宫序列由公开歌诀录入；
- 与 [ADR-0144](0144-qizheng-limit-year-gregorian.md) 的示例盘公历年份、
  [ADR-0145](0145-qizheng-fly-limit.md) 的活动年柱/飞限口径一致。

## 验证

- `qizheng.limit` 核对童限止岁：命宫度 0→9、2→10、3→10、12.5→13、
  13.5→14、29.9→19，负数与非有限值为空；命宫申 1–15 岁宫序为
  申、未、丑、寅、戌、亥、子、丑、寅、卯、辰、巳、午、未、申，
  16 岁仍为申，0 岁与无效命宫为空；
- `qizheng.app` 核对流年 1 岁“童限 申”、5 岁“童限 戌”/“小限 辰”/
  “飞限 子”、15 岁无童限；中心提示 5 岁含童限/小限/飞限；
  5.5 岁年格提示含“2029 年 · 戊辰 · 童限 戌 · 小限 辰 · 飞限 子”，
  15.5/25.5 岁不含童限；
- 真实 LAP：流年 15 岁 `state.flow_child_limit` 为空；流年 5 岁为
  “童限 戌”，中心提示为“中心 · 命宫 申 · 身宫 卯 · 起限 15 岁 ·
  童限 戌 · 小限 辰 · 飞限 子 · 大限 命宫 · 流年 戊辰 · 5 岁”；
  清空与时支改变后童限清空；
- 新增 `qizheng-child-limit-tip-2025.png` 一张截图；既有流年 15 岁、
  大限年格与其余截图不变。

## 参考

- [LIMITS.md](../LIMITS.md)、[APP.md](../APP.md)、[LAP.md](../LAP.md)、
  [JAVA-RENDERING.md](../JAVA-RENDERING.md)；
- [limit.hpp](../../include/qizheng/limit.hpp)、
  [limit.cpp](../../src/limit.cpp)、
  [view_model.hpp](../../app/src/view_model.hpp)、
  [view_model.cpp](../../app/src/view_model.cpp)、
  [wheel.cpp](../../app/src/wheel.cpp)、
  [page.cpp](../../app/src/page.cpp)、
  [limit_test.cpp](../../tests/limit_test.cpp)、
  [app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0072](0072-qizheng-small-limit.md)、
  [ADR-0139](0139-qizheng-limit-year-tip.md)、
  [ADR-0144](0144-qizheng-limit-year-gregorian.md)、
  [ADR-0145](0145-qizheng-fly-limit.md)。
