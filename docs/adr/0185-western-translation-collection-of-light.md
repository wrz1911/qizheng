# ADR-0185：西洋光线传递与收集（Translation and Collection of Light）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：新增 `TranslationOfLight`、
  `CollectionOfLight`、`translations_of_light` 与
  `collections_of_light`；只使用七古典行星与迦勒底轻重序，只读取黄经与
  视黄经速度；不修改 `Chart`、既有相位表、盘种、界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0166](0166-western-receptions.md)、
  [ADR-0156](0156-western-secondary-aspects.md)；不引入星历、依赖、
  数据文件、盘种结构或 UI 选择器
- 承接：[ADR-0163](0163-western-essential-dignities.md)（七古典尊贵与
  庙主）、[ADR-0166](0166-western-receptions.md)（七曜接纳）、
  [ADR-0156](0156-western-secondary-aspects.md)（相位与容许度）与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 18 域
  “古典尊贵/宫神星/古典参数”
- 决定：按传统定义实现当前时刻的传递与收集两类几何关系，仅限七古典
  行星与合/主相位（次相位在显式启用时参与），不判断提问象征星、宫主
  或未来完美化次序

## 背景

传统占星把以下两种通过第三颗星连接两方的方式视为“看不见的相位”：

- **传递光线（translation of light）**：一颗较轻的星曜从一颗较重星曜
  的合或相位分离，随即向另一颗较重星曜入相，把前一星的光转移到后一星；
  公开文本以“light planet separates from the body or aspect of a more
  weighty one, and immediately applies to another superior planet”表述；
- **收集光线（collection of light）**：两颗主要象征星互不成相，但都向
  第三颗更重的星曜入相，由该星收集两星之光；公开教学资料也以“两颗星
  都向一颗更重的星入相且彼此不成相”说明。

传统作者对“分离/入相是否必须仍在容许度内”、可用相位集合与轻重顺序
有不同细节。Middleton 把“仍在容许度内”的分离称为仍在 platick 相位
中；轻重顺序通常采用迦勒底序：土星最重，依次为木星、火星、太阳、
金星、水星，月亮最轻。本库把上述选择作为显式入口约定并在本 ADR、
头文件与 WESTERN 文档写明，不声称是唯一历史口径。

本仓库已有七古典行星的黄经、视黄经速度、`AspectOrbs` 与内部
`match_aspect`；传递/收集不需要星历、宫位、地球定向或 `Chart::aspects`，
因此可作为独立领域模块实现。它不判断问题的象征星、宫主或宫位背景，
只列出七曜中满足成对条件的全部几何事件。

## 决定

1. 新增 `TranslationOfLight`（translator、source、target、
   source/target 的 AspectKind 与 orb）、`CollectionOfLight`
   （collector、first、second、first/second 的 AspectKind 与 orb）、
   `translations_of_light(chart, orbs)` 与
   `collections_of_light(chart, orbs)`。
2. 参与星曜只限七古典行星，按 `Body` 枚举序；轻重采用迦勒底序（轻→重）
   月、水、金、日、火、木、土（即重→轻为土、木、火、日、金、水、月）。
3. 只读取 `Chart::bodies` 中七古典行星的归一化黄经与
   `longitude_speed_deg_per_day`；不读取外行星、交点、虚点、宫头、角度、
   地球定向或 `Chart::aspects`，不调用星历，不修改 `Chart`。
4. 相位匹配沿用 `AspectOrbs` 与全局最佳匹配规则（多相位同时命中时取
   角距误差最小者）；默认合、六合、刑、拱、冲五项，六个次相位字段在
   显式赋值时按其启用集合参与。
5. 入相/出相由当前双方视黄经速度与角距误差方向判定：误差为
   `separation − exact_angle`，误差绝对值下降为入相、上升为分离；误差
   恰为 0 或相对速度为 0 时两者都不算。传递要求 translator 与 source
   在容许度内且正在分离、与 target 在容许度内且正在入相，同时
   translator 比 source 与 target 都轻、三者互异。source 与 target 之间
   是否成相不限制。
6. 收集要求 collector 比 first 与 second 都重；两星都与 collector 匹配
   到相位且在容许度内正在入相，同时两星彼此当前不匹配任何启用相位；
   `first < second` 按 `Body` 枚举序。
7. 输出排序：传递事件按 translator、source、target 的 `Body` 枚举序；
   收集事件按 collector、first、second 的 `Body` 枚举序。不合并或去重
   不同原因的事件之外的结果。
8. 七古典黄经或速度非有限、缺少七古典之一、`orbs` 非有限或为负时返回
   错误；错误带 `translations of light`/`collections of light` 上下文。
9. 不实现：外行星/交点/虚点参与、提问象征星或宫主判断、未来/历史
   入相搜索、完美化先后、宫位、解释文本、盘面或 LAP；也不改变既有
   接纳与相位 API 的语义。

## 边界

- 要求分离与入相“当前仍在容许度内”是本模块的保守准入规则。传统文献中
  “入相”可发生在尚未进入容许度之前；本函数只报告当前时刻已落入
  `AspectOrbs` 的关系，不搜索超出容许度或未来的入相。
- 收集要求两星彼此“当前不匹配任何启用相位”；不检查两者历史/未来是否
  成相。也不判断哪一颗星会先完成入相、是否会被其他星拦截。
- 传递/收集的几何条件可以同时被多个组合满足，函数列出全部满足者；
  不把其中一个标为“主要”事件。
- 轻重只用迦勒底序；不引入偶然尊贵强度、宫位强弱或现代外行星守护。

## 验证

1. 桩盘传递：月亮 5°（+13°/天）、土星 0°、木星 10°（其余 0）时，
   仅返回 Moon 从 Saturn 分离并向 Jupiter 入相（两者均为合相，orb 5°）；
   月亮同时向土星 10° 与木星 12° 入相时不返回事件；木星以 +13°/天
   从月亮 0° 分离并向土星 10° 入相时不返回事件（翻译星不比来源轻）。
2. 桩盘收集：土星 0°、水星 58°（+1.2°/天）、金星 92°（−1.5°/天）
   时返回以 Saturn 为 collector、Mercury（六合 orb 2°）与 Venus
   （刑 orb 2°）为两星的事件；水星 58°、金星 62° 同时向土星入相但
   二者成合相时不返回事件。
3. 隔离与错误：外行星黄经/速度、角度、宫头设为 NaN 后结果不变；
   七古典速度非有限、缺七曜之一、非法容许度返回错误。
4. 真实 DE440s：由本命七曜黄经与速度独立枚举预期传递/收集事件，逐项
   比较数量、成员、相位类型与 orb。
5. 三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
   Markdown 链接与 `git diff --check` 通过。

## 来源

- 传递光线的“轻星从较重星的身体或相位分离、随即入相另一较重星”
  定义参考
  [John Middleton, Practical Astrology](https://quod.lib.umich.edu/e/eebo2/A50786.0001.001/1:8.8?print=1;rgn=div2;vid=61484;view=fulltext)
  与 [William Ramesey, Astrologia Restaurata](https://quod.lib.umich.edu/e/eebo2/A57689.0001.001/1:15.43?rgn=div2;view=fulltext)；
- 收集光线的“两星不相位、共同向第三颗更重星入相”定义参考
  [Lilly Digested, Volume 1](http://www.worldastrology.net/wp-content/uploads/2008/12/lilly-digested-volume-1-by-jane-griscti.pdf)；
- 轻重所依据的迦勒底序参考
  [Decan](https://en.wikipedia.org/wiki/Decan)；
  本仓库只按公开规则自行实现识别、轻重与入相/出相判定，不复制其
  代码、数据表、字符串表或资源。
