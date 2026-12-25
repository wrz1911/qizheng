# ADR-0101：七政星格与年柱神煞接通

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 3 条神煞星格，当前共 113 条（吉 46、
  忌 40、未分 27）；`StarPatternContext` 新增可选出生年干/年支；领域、
  应用、真实 LAP 与现有截图验证通过
- 范围：`src/star_pattern.cpp`、`include/qizheng/star_pattern.hpp`、
  `tests/chart_test.cpp`、`app/src/view_model.cpp`、`app/src/wheel.cpp`、
  `app/tests/app_test.cpp`、`docs/STAR_PATTERNS.md`、`docs/APP.md`、
  `docs/LAP.md`、`docs/GOODSTAR-DATA.md`、`docs/JAVA-RENDERING.md`、
  `README.md`、`AGENTS.md`；不改星历、四柱、宫位、截图或西洋盘
- 承接：[ADR-0100](0100-qizheng-star-patterns-sixteenth-batch.md)、
  [ADR-0099](0099-qizheng-star-patterns-fifteenth-batch.md)、
  [ADR-0055](0055-qizheng-shensha-ring.md)
- 数据：GoodStar `styles.json` 1.0.0（星格 144 个命名条目与 7 组参数化
  条目）与 `shensha.json` 1.0.0（99 张神煞表）；均 CC BY 4.0；不复制
  Java Moira 的 GPL 代码、`.prop` 表或截图资源
- 公开核对：
  [欽定古今圖書集成·羊刃詳解例（羊刃以年干取）](https://zh.wikisource.org/wiki/Page:Gujin_Tushu_Jicheng,_Volume_468_%281700-1725%29.djvu/35)、
  [文淵閣四庫全書·天狗臨兒](https://zh.wikisource.org/wiki/Page:%e6%96%87%e6%b7%b5%e9%96%a3%e5%9b%9b%e5%ba%ab%e5%85%a8%e6%9b%b8_0809%e5%86%8a.djvu/543)、
  [七政四余论子息（天狗守男女宫）](https://www.xiaohongshu.com/discovery/item/65dd3e3a0000000007024056)

## 背景

第十六批后已实现 110 条星格，剩余 34 个命名条目。其中“刃临妻位”
“天狗临儿”“福宫坐刃”只依赖年干/年支起例的神煞与命宫反查的人事宫，
现有 `shensha` 领域已经提供 `yangren`（羊刃）与 `tiangou`（天狗）表，
但 `StarPatternContext` 此前只携带月支与昼夜，没有年柱，无法判定这些
条目。

## 决定

1. `StarPatternContext` 新增可选字段：
   - `year_stem`（出生年干）、`year_branch`（出生年支）；
   - 应用传入当前活动年柱（四柱年柱或显式年柱），不用于流年推算；
   - 两个字段缺失时，不判定三条神煞星格；年柱不是合法六十甲子时同样
     不判定。
2. 新增 3 条，按 GoodStar 编号插入现有固定顺序：

   | # | 星格 | 判定条件 | 分类 |
   |---|---|---|---|
   | 10 | 刃临妻位 | 年干羊刃所在宫支为夫妻宫 | 忌 |
   | 32 | 天狗临儿 | 年支天狗所在宫支为子女宫 | 忌 |
   | 114 | 福宫坐刃 | 年干羊刃所在宫支为福德宫 | 忌 |

3. 神煞取法：
   - 使用 `shensha(ShenshaInput{year_stem, year_branch, 子, 子})` 的
     99 表结果，取 `yangren` 和 `tiangou` 两张表的 `ShenshaValue::branch()`；
   - 夫妻宫、子女宫、福德宫由 `branch_of_house(house, life_palace)`
     反查，与羊刃/天狗宫支相等即命中；
   - 羊刃按年干起（公开《羊刃详解例》与 GoodStar `shensha.json` 的
     `yangren` 表一致）；天狗按年支起（`tiangou` 表）；不另分阳刃、
     飞刃、刃宫、刃星、刃度；
   - 只比较宫支，不要求神煞在星体、命度或其他宫位形成吉凶组合。
4. 性质：三条来源篇名分别为《妻星忌格》《子星忌格》《福主忌格》，
   均含“忌格”，归忌。
5. 当前计数：113 条（吉 46、忌 40、未分 27），剩余 31 个命名条目
   与 7 组参数化条目；`qizheng.chart` 命盘用例 94 不变，上下文用例
   16→19（新增 3 条年柱神煞用例）。

## 验证

- `qizheng.chart`：名称数组 113，吉/忌数组 46/40；新增甲子年柱下
  “刃临妻位（命酉）”“天狗临儿（命寅）”“福宫坐刃（命丑）”三条正例，
  以及缺少年柱、错误命宫不命中；三条年柱神煞均不命中中立命盘；
- 示例盘（甲子年、命宫申）仍为 14 条命中，名单与吉忌序列不变；
  `qizheng.app` 的星格预期上下文同步加入年干/年支；真实流年、昼夜、
  直接输入 LAP 与 5 张七政截图重拍验证通过；
- 默认构建 18/18、应用构建 19/19、严格警告构建零警告；
  Markdown 链接与图片检查见本轮验证日志。

## 未实现

- 剩余 31 个命名星格与 7 组参数化条目；
- 天雄/地雌/飞刃等更多年支/年干神煞类星格；羊刃的阳刃/飞刃/刃宫/
  刃星/刃度细分；神煞与星体、命度、宫主之间的组合判断；
- 仍不判断命/身度边界、神煞组合、用神、庙旺加权或吉凶强弱。

## 后果

- 星格总数从 110 增至 113，忌格增至 40；
- 星格模块首次读取年柱神煞表，但复用了现有 `shensha()` 和
  `branch_of_house`，没有引入新的天文、四柱或神煞计算；
- 现有两字段 `StarPatternContext{月支, 昼夜}` 初始化仍兼容，无年柱时
  三条新规则不命中；应用已传入年柱，示例命中与截图不变。
