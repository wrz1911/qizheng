# ADR-0093：七政流年神煞补入年干/甲子类

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：流年神煞环新增 GoodStar 年干、甲子索引的六项
  天厨、禄勋、羊刃、游奕、擎天、天乙；流年环由 38 个标签增至 44 个；
  新增 `flow_aux_shensha_labels` 与 LAP `state.flow_aux_shensha`。
- 范围：`app/src/view_model.hpp`、`app/src/view_model.cpp`、
  `app/src/wheel.cpp`、`app/src/main.cpp`、`app/tests/app_test.cpp`、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md`、`README.md`、
  `AGENTS.md` 与流年虚岁截图；不改核心领域 API、神煞表、星历、四柱或
  西洋盘
- 承接：[ADR-0078](0078-qizheng-flow-after-shensha.md)、
  [ADR-0092](0092-qizheng-flow-shensha-year-branch-classes.md)
- 数据：GoodStar `shensha.json` 1.0.0（CC BY 4.0）的 `tianchu` 天厨、
  `luxun` 禄勋、`yangren` 羊刃（`yearStem`）与 `youyi` 游奕、
  `qingtian` 擎天（`sixtyCycle`）、`tianyi` 天乙（`yearStem`）；
  不复制 Java Moira 的 GPL 代码、`.prop` 表或截图资源

## 背景

ADR-0092 用 GoodStar 年支表的 36 个落宫等价类把流年环补到 38 个标签，
但 Java `now_master_display_list` 还含年干和甲子索引的条目：天厨、禄勋、
阳刃、游奕、擎天、天贵。它们不属于年支落宫类，所以上一轮未纳入。

GoodStar `shensha.json` 提供了其中五项的同一传统表，且“羊刃”与 Java
所称“阳刃”同表，“天乙”的十干落宫与 Java 的“天贵”一致。项目约束是
不复制 Java `.prop` 表，因此本轮仍从 GoodStar 既有表按 ID 取数，使用
GoodStar 表名显示，不把 Java 的别名或显示清单写入仓库。

## 决定

1. 新增六个表 ID：
   - 年干索引：`tianchu` 天厨、`luxun` 禄勋、`yangren` 羊刃、
     `tianyi` 天乙；
   - 六十甲子索引：`youyi` 游奕、`qingtian` 擎天。
2. `ChartViewModel` 新增 `flow_aux_shensha_labels`（按宫支归组）；
   流年视图构造时逐项查找 GoodStar 表、要求落宫数为 1、落宫合法，缺失
   或落宫不合法时返回错误。流年环在驾前、驾后、补全年支类之后追加这
   六项；不改动其他标签。
3. 流年神煞环共 44 个标签。按 GoodStar 六十甲子表的落宫预检，每宫
   最多 8 个标签；现有环带 `0.865–0.895R`、沿宫弧单行排布与
   7.6–6.0 字号自适应不变。实际捕获流年 5 岁（戊辰，每宫最多 8 个标签）
   的页面可正常绘制。
4. LAP 新增 `state.flow_aux_shensha`，格式与其他流年标签状态相同：按
   子至亥列出有标签的宫支及其名称；未选流年或七政视图不可用时为空。
5. 名称与 Java 的对应关系：
   - Java“阳刃”在本应用显示为 GoodStar 的“羊刃”；
   - Java“天贵”在本应用显示为 GoodStar 的“天乙”（两者十干落宫相同）；
   - 天厨、禄勋、游奕、擎天同名。
   本应用不把 Java 的显示名替换到 GoodStar 表名上，也不复制 `.prop`
   的 36 项显示名单。

## 验证

- `qizheng.app` 核对甲子（1 岁）与戊寅（15 岁）的六个新条目：
  - 甲子：子擎天、寅禄勋、卯羊刃、巳天厨、午游奕、未天乙；
  - 戊寅：子游奕、丑天乙、巳禄勋、午天厨/羊刃/擎天。
  未选流年时六项标签为空；
- 真实 LAP 核对 `state.flow_aux_shensha` 在流年 15 岁时为
  “子 游奕 · 丑 天乙 · 巳 禄勋 · 午 天厨、羊刃、擎天”，清空流年与
  改变时支后为空；
- 重拍流年虚岁截图，确认 44 个标签仍在流年环带内；另外实际捕获
  流年 5 岁（戊辰）每宫 8 个标签的页面，绘制正常；默认、四柱、盘种菜单
  与输入面板 4 张七政截图逐字节不变；
- 默认 18/18、应用 19/19、严格警告构建 19/19 且零警告。

## 后果

- 流年环在完整 36 个年支落宫类之外，又覆盖 Java now 名单中的六个
  非年支条目（使用 GoodStar 表名）；
- 每宫最多 8 个二字符标签，仍可由现有单行自适应布局容纳；
- 本应用仍不逐项复刻 Java 的 36 项显示名单，也不显示 Java 自己的
  `.prop` 标签文本；后续若需要精确逐名对齐，应另立 ADR 说明数据来源
  与许可边界。
