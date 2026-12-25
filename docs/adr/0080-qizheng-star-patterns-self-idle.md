# ADR-0080：七政星格补入“身居闲极”

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：在第四批之外补入 #126 身居闲极；
  当前共 70 条（吉 31、忌 27、未分 12）；领域、应用与严格警告测试通过。
- 范围：`src/star_pattern.cpp`、`tests/chart_test.cpp`、
  `app/src/view_model.cpp`、`app/src/wheel.cpp`、
  `app/tests/app_test.cpp`、`docs/STAR_PATTERNS.md`、`docs/APP.md`、
  `docs/LAP.md`、`docs/GOODSTAR-DATA.md`、`docs/JAVA-RENDERING.md`、
  `README.md`、`AGENTS.md` 与计数文档；不改星历、四柱、宫位或西洋盘
- 承接：[ADR-0079](0079-qizheng-star-patterns-fourth-batch.md)、
  [ADR-0075](0075-qizheng-star-pattern-nature-colors.md)
- 数据：GoodStar `styles.json` 1.0.0（CC BY 4.0）；闲极即兄弟宫见
  《古今图书集成·艺术典》兄弟宫条；不复制 Java Moira 的 GPL 代码、
  `.prop` 表或截图资源

## 背景

第四批暂缓了原文条件有歧义的“木打宝瓶”“水泛白羊”等条目，
但 GoodStar 的命名条目 #126“身居闲极”条件明确：身宫所在人事宫为
兄弟宫，而闲极宫就是兄弟宫。该条与既有“身居福地”（#125，身宫在
福德宫）采用同一类 `house_of(self.palace, life.palace)` 判定，
不需要新的星历、输入或派生星。

## 决定

1. 新增 #126 身居闲极：
   - `house_of(Chart::self.palace, Chart::life.palace)` 为
     `House::Siblings` 时命中；
   - 规则摘要为“身宫在兄弟宫（闲极宫）”；
   - GoodStar 来源篇名为“身命合格”，归为吉；
   - 插在 #125 身居福地之后、#127 辰星居垣之前，保持规则表顺序。
2. 不引入新的公共 API；继续使用既有 `star_patterns(chart, context)`；
   缺省 `Chart` 字段无法判定时保持不命中，不做隐含推算。
3. 测试与文档：
   - `qizheng.chart` 名称与分类数组扩为 70 条（吉 31、忌 27、
     未分 12）；去重规则用例扩为 62 条（另 8 条上下文用例不变），
     新增“身居闲极”最小命盘；
   - 无命中文案改为“星格：无命中（首批 70 条规则）”；
   - 示例盘身宫在卯、命宫在申，身宫落奴仆宫，不新增命中；
     示例盘仍命中 10 条，`state.star_pattern_natures` 仍为
     “忌、忌、忌、忌、忌、忌、忌、忌、吉、忌”；
   - 重拍 5 张七政截图并逐张核对，因示例盘命中不变，本轮截图
     与上一轮逐字节相同；四柱、盘种菜单、输入面板亦不变。

## 验证

- 默认 18/18、应用 19/19、严格警告 19/19 零警告；
- 真实 LAP：默认七政 `state.star_patterns`/`state.star_pattern_natures`
  与上轮一致；流年 15 岁的 `state.flow_shensha`、
  `state.flow_after_shensha` 等不变；
- 规则表编号单调，70 条名称与测试数组逐项一致；
- Markdown 链接与 `git diff --check` 通过。

## 来源与边界

- GoodStar `styles.json` 1.0.0 的 `身居閑極`（来源
  《張果星宗五·身命合格》）与异文 `身居兄弟`；
- 《古今图书集成·艺术典》兄弟宫条：“闲极宫，即兄弟宫也，自立命宫
  第三宫是也”（[识典古籍](https://www.shidianguji.com/mid-page/7597555537065377819)）；
- 未实现：其余 74 个命名条目与 7 组参数化条目；强弱/权重/生克判断；
  “木打宝瓶”“水泛白羊”等有异说条目仍不纳入。

## 后果

- 星格总数从 69 增至 70，吉 31、忌 27、未分 12；
- 身居福地与身居闲极现在都按身宫所在人事宫判断，口径一致；
- 示例盘命中不变，现有七政截图无需改变；文档中的星格计数与
  测试数组同步更新。
