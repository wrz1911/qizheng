# ADR-0090：应用七政星格分组摘要

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：左栏星格摘要由两行顺序名单改为按吉格/忌格/未分
  分组的常显列表，最多八行；新增 LAP `state.star_pattern_summary`；示例盘
  13 条命中全部显示为四行；重拍 5 张七政截图；未改变 94 条领域规则。
- 范围：`app/src/view_model.hpp`、`app/src/view_model.cpp`、
  `app/src/page.cpp`、`app/src/main.cpp`、`app/tests/app_test.cpp`、
  `docs/APP.md`、`docs/STAR_PATTERNS.md`、`docs/LAP.md`、
  `docs/JAVA-RENDERING.md`、`README.md`、`AGENTS.md` 与 5 张七政截图；
  不改星格判定、星历、四柱、宫位或西洋盘
- 承接：[ADR-0053](0053-app-star-pattern-summary.md)、
  [ADR-0057](0057-qizheng-star-pattern-ring.md)、
  [ADR-0075](0075-qizheng-star-pattern-nature-colors.md)、
  [ADR-0089](0089-qizheng-star-patterns-tenth-batch.md)
- 数据：GoodStar `styles.json` 1.0.0（CC BY 4.0）；不复制 Java Moira 的
  GPL 代码、`.prop` 表或截图资源

## 背景

ADR-0053 为左栏增加两行“星格：”摘要，按规则表顺序以“、”连接命中名；
ADR-0057 又在盘圈增加完整星格外环，ADR-0075 按来源篇名给名称着色。
两行摘要的容量有限：示例盘 13 条命中已经刚好填满两行，再增加命中就会
截断。Java `ChartData.showStyles` 把好格/忌格分别写入左侧资料栏与中心
提示，当前实现只按规则表顺序混排，没有把吉、忌、未分分组。

本轮把左栏摘要改为分组列表，并将容量扩为八行；分组顺序固定为
吉格、忌格、未分，组内仍按规则表顺序。卦气与说明的位置随实际摘要
行数下移，避免八行时重叠。

## 决定

1. 摘要按 `StarPatternNature` 分组，依次显示：
   - 吉格：吉格命中名；
   - 忌格：忌格命中名；
   - 未分：未分类命中名。
   空组不显示；无命中时保持“星格：无命中（首批 94 条规则）”。
2. 每行按显示宽度（ASCII 1、非 ASCII 2）限宽 66，截断时追加“…”后
   总宽仍不超过 68；首行带组前缀，
   续行以三个全角空格对齐；最多八行，超出容量的名称截断并在末行
   追加“…”；不保留行尾顿号。
3. 名称仍按吉/忌/未分着绿/红/正文色，组前缀与顿号使用正文色；
   盘圈星格外环仍按规则表顺序显示全部命中名，不改 ADR-0057 的绕排。
4. `star_pattern_lines` 由两行扩为八行；星格块顶部保持 y=522、行高 16。
   卦气标题位置取 `max(562, 摘要底部 + 8)`，说明标题取
   `max(610, 卦气标题 + 46)`，说明行再下移 30；摘要不超过两行时
   卦气与说明位置不变。
5. LAP 新增 `state.star_pattern_summary`，把非空摘要行以换行连接；
   `state.star_patterns` 与 `state.star_pattern_natures` 保持原样，
   分别继续提供完整、有序的命中名与分类。
6. 不新增强弱分类、规则摘要、原文或单条详情；不把 Java 的
   `center_tip` 或喜格/忌格原始措辞搬入本应用。

## 验证

- `qizheng.app` 核对示例盘八行数组精确等于：

  ```text
  吉格：荧惑居垣、金水相涵
  忌格：土在木宫、孛犯太阳、日陷奴宫、月躔日宿、水乘火位、水火相刑
  　　　火孛共战、火罗犯日、火金交战、金乘火位
  未分：日出扶桑
  ```

  其余四行为空；13 条命中全部出现且无截断；`star_pattern_names` 与
  `star_pattern_natures` 仍与领域逐项一致；
- 真实 LAP 核对 `state.star_pattern_summary` 与页面摘要一致；流年 LAP
  增加相同断言；
- 重拍默认、流年虚岁、四柱、盘种菜单与输入面板 5 张七政截图，核对
  分组摘要、星格外环、卦气、说明与页脚不相交；
- 默认 18/18、应用 19/19、严格警告构建 19/19 且零警告。

## 后果

- 示例盘 13 条命中不再逼近两行上限，可按吉/忌/未分直接阅读；
- 当前规则下常见命盘可在八行内完整显示；极端命盘超过八行时仍会截断，
  完整名单继续由盘圈星格外环和 `state.star_patterns` 提供；
- 左栏布局具有动态下移逻辑，但左侧仍为单一常显块，不引入滚动面板
  或 Java 的中心提示；
- 与 Java `showStyles` 的分组展示更接近，但 Java 的喜格/忌格原始
  命名、中心提示和强弱评价仍不在范围内。
