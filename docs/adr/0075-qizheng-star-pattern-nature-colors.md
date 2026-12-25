# ADR-0075：七政星格吉忌分类与着色

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：领域新增 `StarPatternNature`、
  `StarPatternMatch::nature` 与 `star_pattern_nature_name`；当前 52 条
  星格中 23 吉、20 忌、9 未分；七政星格环与左栏摘要按绿/红/正文着色，
  说明区增加第三行图例；LAP 新增 `state.star_pattern_natures`；七政
  5 张截图已重拍。
- 范围：`include/qizheng/star_pattern.hpp`、`src/star_pattern.cpp`、
  `tests/chart_test.cpp`、`app/src/view_model.*`、`app/src/wheel.cpp`、
  `app/src/page.cpp`、`app/src/main.cpp`、`app/tests/app_test.cpp`、
  星格/应用/LAP 文档与截图；不改 `Chart`、星格条件、神煞环、大限环或
  其他盘种
- 承接：[ADR-0052](0052-qizheng-star-patterns-first-batch.md)、
  [ADR-0053](0053-app-star-pattern-summary.md)、
  [ADR-0057](0057-qizheng-star-pattern-ring.md)、
  [ADR-0074](0074-qizheng-star-patterns-second-batch.md)
- 说明：GoodStar `styles.json` 的来源篇名含“合格”“忌格”“愚格”等
  分类词；本仓库只据此显示吉/忌，不复制 Java `showStyles` 的显示名单
  或代码，也不引入强弱、轻重或权重。

## 背景

当前星格命中名已经进入盘圈外环与左栏两行摘要，但所有名称同色，没有
吉/忌区分。Java 的 `showStyles` 会在资料栏与中心提示中区分好/忌格局；
GoodStar 数据本身没有独立的吉凶字段，只有各条目的来源书名、篇名与
原文。本轮利用来源篇名中明示的章节分类，为现有 52 条规则加上可见的
吉/忌/未分标记，同时不把赋文中的模糊评价猜测成吉凶。

## 决定

1. 领域类型：
   - 新增 `StarPatternNature { Auspicious, Inauspicious, Unclassified }`；
   - `StarPatternMatch` 增加 `nature`，默认 `Unclassified`；
   - 新增 `star_pattern_nature_name(nature)`，返回“吉”“忌”“未分”。
2. 分类规则：
   - 从 GoodStar 来源篇名归纳：含“合格”归吉，含“忌格”或“愚格”归忌；
   - 当前 52 条中吉 23 条、忌 20 条、未分 9 条；未分条目为
     土好宝瓶、木孛符印、木罗会合、水临双女、水清宝瓶、泉枯牛壑、
     火土会牛、火旺南离、金骑人马；
   - 分类只由 `star_pattern.cpp` 的固定名称表查得，不改变规则条件、
     命中顺序、规则摘要或数据文件；未分类不代表中性评价。
3. 应用显示：
   - `ChartViewModel` 增加与 `star_pattern_names` 对齐的
     `star_pattern_natures`；
   - 盘圈星格环的命中名按吉/忌/未分使用主题 `wood`（绿）/`danger`
     （红）/正文色；左栏两行摘要中的星格名也按同一分类逐段着色，
     “星格：”前缀、顿号和省略号保持正文色；
   - 左栏“说明”增加第三行
     “星格按来源篇名着色：绿=吉、红=忌、正文=未分。”；
   - 不新增名称前缀、面板、筛选或强弱数值，不改变两行摘要的换行与
     截断规则。
4. LAP：新增 `state.star_pattern_natures`，按 `state.star_patterns` 的
   命中顺序输出 `吉`/`忌`/`未分`，无命中或七政视图不可用时为空。

## 验证

- `qizheng.chart`：核对分类名称；52 条规则的最小命盘均核对命中名称、
  顺序、规则非空及 `nature`，其中覆盖 23 吉/20 忌/9 未分；中立盘仍无
  命中，反例仍不命中；
- `qizheng.app`：核对 `star_pattern_natures` 与领域命中的 `nature`
  逐项一致；示例盘 7 个命中名依次为
  忌、忌、忌、忌、忌、吉、忌；
- 真实 LAP：默认七政 `state.star_pattern_natures` 为
  “忌、忌、忌、忌、忌、吉、忌”，与 `state.star_patterns` 对齐；
- 重拍七政 5 张截图（默认、流年虚岁、四柱、盘种菜单、输入面板），
  核对绿色/红色/正文色、左栏摘要与三行说明不溢出；
- 默认 18/18、应用 19/19、严格警告 19/19 零警告；链接与
  `git diff --check` 通过。

## 来源与边界

- 数据：GoodStar `qizheng-data` v1.0.0 `styles.json`（CC BY 4.0）；
  分类仅取来源篇名中的“合格”“忌格”“愚格”；
- Java 参照：`ChartData.showStyles` 的好/忌显示行为（仅查阅），未复制
  `.prop` 名单或代码；
- 不计算星格强弱、轻重、权重、与化曜/神煞/大限的组合或未分类条目的
  吉凶；其余 92 条命名条目与 7 组参数化条目仍未实现；
- 颜色仅表示来源篇名分类，不替代完整古法判断；完整命中与分类仍由
  领域 API 和 LAP 状态提供。

## 后果

- 用户能在星格环与左栏摘要直接区分明确的吉格、忌格与未分类条目，
  不必查阅规则原文；
- 类型与视图层新增分类，不改变星格数据、规则条件或排盘结果；
- 后续若实现更多星格，只需在分类映射中补充来源篇名明确的条目；
  未分类条目保持正文色，避免在缺少依据时误标。
