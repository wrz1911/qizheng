# ADR-0022：应用显示完整化曜 24 表

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：已在七政四余整页右栏显示其余 24 张化曜表；
  `ChartViewModel::huayao_tables`、应用测试与真实快照均已更新。
- 范围：应用化曜展示与单页布局；不改变化曜领域 API、输入、取值或
  GoodStar 数据
- 承接：[ADR-0009](0009-huayao-and-nayin.md)、
  [ADR-0012](0012-app-rule-summary-and-explicit-pillars.md)、
  [ADR-0015](0015-single-page-light-chart-ui.md)
- 说明：仍保持七政四余的单一整页浅色盘面，不增加“摘要/完整”切换、
  弹层、显示模式或主题。

> 后续：神煞 99 表的整页紧凑展示由
> [ADR-0024](0024-app-complete-shensha-tables.md) 完成；本 ADR 的化曜
> 24 表显示决定不变。

## 背景

领域 `huayao` 已返回 18 个年干化曜、24 张其余化曜表与 4 条规则；
ADR-0012 的应用首版只显示 18 个年干化曜和 4 条规则，并在末尾注明
“完整 24 表见领域 API”。随着应用要求在七政四余页补全化曜界面，
24 张表不能继续只留在领域层。

24 表的取值取决于当前年柱、节气月支与命宫支，因此它们不是静态的
古籍目录，而是当前盘面的计算结果。多星值需要保留为星曜集合，例如甲年
“禄神”为木、孛两颗，应用按既有口径显示为“木·孛”。

## 决定

1. 在 `ChartViewModel` 增加 `huayao_tables`，包含 24 个 `RuleRow`，
   顺序、表名与星曜直接取自 `huayao()` 的结果；显示值沿用
   `body_set_text`，多星以“·”连接。
2. 七政四余整页右栏在十八年干化曜下方增加“其余化曜（24 表）”小表，
   采用 6 列 × 4 行常显排布：表名用弱化文字，星曜用现有星曜配色；
   该块取代原来的“完整 24 表见领域 API”提示，不设置切换或弹层。
3. 为容纳该块，将右栏“化曜规则”与“快捷键”整体下移；保留四柱用时
   启用时的快捷键暂停提示。所有行仍位于页脚分隔线之上。
4. 化曜四规则继续显示；神煞仍保持八张选表摘要和“完整 99 表见领域 API”
   提示；卦气仍不在应用摘要中。本轮不改变神煞、卦气、`Chart` 接入或
   应用输入面板。
5. 不新增数据文件、不修改 `huayao.json` 或派生表、不引入新依赖。

## 依据

- `include/qizheng/huayao.hpp` 与 `src/huayao.cpp` 的 18 行、24 表、
  4 规则返回结构；
- `docs/HUAYAO.md` 对 24 表索引与多星值的说明；
- ADR-0012 的摘要范围与 ADR-0015 的单一整页约束；
- 本轮应用测试：默认示例核对全部 24 表名称与取值（含“木·孛”），
  第二组年柱/月支核对部分取值；真实 Wayland 快照核对右栏布局。

## 后果

- 当前盘面的化曜信息在整页上完整显示：18 个年干化曜、24 张表、
  4 条规则和四凶标记；
- 右栏纵向占位增加，化曜规则与快捷键下移；页面仍保持单一整页、
  无模式切换、所有信息常显；
- 应用仍需通过显式年柱/月支、规则键步进或四柱用时提供化曜输入，
  尚无应用内直接输入/选择器；
- 神煞 99 表、卦气、`Chart` 接入、恩难详情面板等仍属后续工作。

## 参考

- [HUAYAO.md](../HUAYAO.md)、[APP.md](../APP.md)；
- [huayao_test.cpp](../../tests/huayao_test.cpp)、
  [view_model.hpp](../../app/src/view_model.hpp)、
  [view_model.cpp](../../app/src/view_model.cpp)、
  [page.cpp](../../app/src/page.cpp) 与
  [app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0009](0009-huayao-and-nayin.md)、
  [ADR-0012](0012-app-rule-summary-and-explicit-pillars.md)、
  [ADR-0015](0015-single-page-light-chart-ui.md)。
