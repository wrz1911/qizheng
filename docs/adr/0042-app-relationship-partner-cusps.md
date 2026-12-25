# ADR-0042：应用关系盘并列两盘宫头与升中

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：关系盘页面左上并列第一盘/第二盘上升与中天，
  左栏宫头表改为“两盘十二宫宫头”三列（宫、第一盘、第二盘）；视图模型
  保存第二盘自己的上升/中天与十二宫宫头，LAP 增加对应状态节点；
  `qizheng.app` 与真实 LAP/截图验证通过。
- 范围：关系盘视图模型与页面展示、LAP 状态、文档；不改领域关系盘结果、
  圆盘宫头（仍取第一盘）、组合盘/其他盘种或输入面板
- 承接：[ADR-0035](0035-western-relationship-domain.md)、
  [ADR-0038](0038-app-partner-input-panel.md)、
  [ADR-0039](0039-app-western-relationship-chart.md)
- 说明：两盘宫头/角度是关系盘页面常显信息，不增加显示模式、标签页或
  第二套圆盘。
- 后续：[ADR-0046](0046-app-relationship-wheel-partner-cusps.md) 已在
  圆盘上叠加第二盘细蓝宫头线；本 ADR 中“第二盘宫头只在左侧表格并列”
  只代表当时状态，圆盘中心相位参照系与宫数仍取第一盘。

## 背景

ADR-0039 的关系盘页以第一盘为内圈/宫头容器，只显示第一盘的十二宫宫头
与上升/中天；第二盘只有外圈十曜与互落第一盘宫位。第二盘自身的宫头、
上升/中天虽然由 `build_chart` 建好，却没有在关系盘页展示，用户无法直接
比较两盘宫位框架。领域 `RelationshipChart` 有意不保存双方 `Chart`，
但应用视图模型同时构建了第二盘视图，已具备所需数据。

## 决定

1. 视图模型新增字段：
   - `relationship_partner_ascendant`、`relationship_partner_midheaven`：
     第二盘自己的上升/中天文本；
   - `relationship_partner_houses`：第二盘十二宫宫头，按 1..12 宫排列的
     `WesternRow`（label 为“1宫”…“12宫”，value 为星座度数文本）。
   这些字段只在关系盘视图填充；其他盘种为空。第一盘仍是视图的
   `ascendant`/`midheaven`/`houses`，圆盘与中心相位仍取第一盘宫头。
2. 关系盘页面：
   - 左上“关系盘面”块：
     - 上升值与中天值改为 `一 <第一盘> / 二 <第二盘>`（例如“一 天秤
       29°00′ / 二 天秤 27°25′”）；宫制仍显示两盘共用的宫制；
     - 其余盘种的上升/中天显示不变；
   - 左栏宫头区块改为“两盘十二宫宫头”：表头“宫 / 第一盘 / 第二盘”，
     12 行并列两盘宫头；行高 20.2、起点 232，保持整页常显，不切换标签；
   - 说明第 3 行改为“内圈第一盘（一），外圈第二盘（二）；圆盘宫头取
     第一盘。”，让“一/二”与圆盘/左侧表头对应；
   - 右侧“关系十曜”“跨盘相位”、左栏“关系”块与“说明”其余内容不变。
3. LAP 新增状态：
   - `state.relationship_partner_ascendant`、
     `state.relationship_partner_midheaven`：第二盘上升/中天文本；
   - `state.relationship_partner_houses`：第二盘 12 宫头，格式为
     `1宫 天秤 27°25′ · 2宫 天蝎 26°05′ · … · 12宫 天秤 1°48′`；
     `state.relationship` 仍只对应左栏“关系”块五行，不扩充到宫头/角度。
4. 测试：
   - `qizheng.app` 的关系盘视图测试核对
     `relationship_partner_ascendant`/`relationship_partner_midheaven` 与
     第二盘视图的 `ascendant`/`midheaven` 相同，
     `relationship_partner_houses` 12 项的 label/value 与第二盘视图
     `houses` 相同；其余盘种不填充这些字段的约束由结构默认值保持；
   - 真实 LAP：关系盘页 `state.relationship_partner_ascendant`/
     `midheaven` 非空，`state.relationship_partner_houses` 恰有 12 段、
     以“1宫 ”开头并含“12宫 ”；修改第二盘时刻后第二盘相关视图与组合盘
     一起重建；真实快照核对左上“一/二”上升/中天、三列宫头表与说明；
   - 第二盘无输入（跟随第一盘）或第二盘非法时，关系盘不可用路径不变。

## 后果

- 关系盘页现在能直接比较两盘的宫位框架与上升/中天；圆盘仍以第一盘为
  宫头参照系，第二盘宫头只作为并列信息，不改变跨盘相位/互落宫位的语义。
- 左侧宫头行高由 21.5 缩为 20.2 并增加表头，12 行仍落在说明标题
  （510）之前，无布局溢出。
- 本轮不实现关系盘第二盘宫头的圆盘叠加、关系盘相位过滤/搜索、比较盘、
  JD 覆盖直接清除或其他盘种；README、APP、WESTERN、LAP 与 AGENTS 的
  边界同步更新。

## 参考

- [APP.md](../APP.md)、[LAP.md](../LAP.md)、[WESTERN.md](../WESTERN.md)、
  [README.md](../../README.md)、[AGENTS.md](../../AGENTS.md)；
- [western_view_model.hpp](../../app/src/western_view_model.hpp)、
  [western_view_model.cpp](../../app/src/western_view_model.cpp)、
  [western_page.cpp](../../app/src/western_page.cpp)、
  [main.cpp](../../app/src/main.cpp)、[app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0039](0039-app-western-relationship-chart.md)。
