# ADR-0076：应用西洋比较盘

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `WesternComparisonViewModel` 与
  `make_western_comparison_view_model`；盘种菜单扩为十项并追加“比较盘”
  （`comparison`）；新增左右并排的双盘独立页面；LAP 增加
  `chart_menu.comparison` 与 `state.comparison`；真实 LAP、页面截图与
  第二盘更新通过。
- 范围：`app/src/western_view_model.*`、`app/src/western_page.*`、
  `app/src/shell.*`、`app/src/main.cpp`、`app/tests/app_test.cpp`、
  `docs/WESTERN.md`、`docs/APP.md`、`docs/LAP.md`、`README.md`、
  `AGENTS.md` 与比较盘截图；不改领域 `western::Chart`、本命盘、关系盘、
  组合盘、太阳弧角或七政页面
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0035](0035-western-relationship-domain.md)、
  [ADR-0036](0036-western-composite-domain.md)、
  [ADR-0048](0048-app-western-solar-arc-chart.md)、
  [ADR-0073](0073-qizheng-flow-year-shensha-ring.md)
- 说明：Java 西洋菜单把比较盘列在太阳弧角之后，并以两张盘为输入；
  本仓库只参照菜单顺序与“比较两张独立盘”的行为，不复制 Java 代码、
  属性表或截图资源。页面采用全新的左右并列布局，不沿用关系盘的中心
  跨盘相位或互落宫位。

## 背景

当前应用已有西洋本命、太阳/太阴返照、流年、推运、组合盘、关系盘与
太阳弧角；关系盘显示两盘之间的跨盘相位与互落宫位，组合盘显示两盘
合成结果，但没有把两张本命盘各自的宫位、星体与盘内相位并列展示的
页面。Java 的西洋盘种列表末尾有比较盘（`COMPARISON_MODE`），本仓库
按“至少覆盖 Java 已有功能”的目标补齐该盘种。

## 决定

1. 视图模型：
   - 新增 `WesternComparisonViewModel`，包含两个各自独立的
     `WesternViewModel`（`first`/`second`）、四行摘要 `rows` 与页脚；
     `rows` 依次记录第一盘时间、第一盘角度、第二盘时间、第二盘角度
     （时间含 UT1 民用时与地点，角度含上升、中天与宫制）；
   - `make_western_comparison_view_model(provider, first_request,
     second_request)` 分别调用 `make_western_view_model`，不在两盘之间
     计算跨盘相位、互落宫位或合成结果；错误以 `first chart:`/`second
     chart:` 区分；
   - 第二盘沿用现有 `partner_request` 与“第二盘”输入面板；未给出的
     字段跟随第一盘。
2. 盘种与入口：
   - `ChartKind` 增加 `WesternComparison`，标签“比较盘”，LAP/CLI 标识
     `comparison`，菜单顺序第 10 项（太阳弧角之后）；
   - `parse_chart_kind` 接受 `comparison`、`comparison-chart`、
     `comparison_chart`、`比较盘`、`比较`；LAP 菜单对象为
     `chart_menu.comparison`，状态 `state.comparison`；
   - 顶部按钮、提示与不可用页沿用现有盘种机制；第二盘输入、组合盘
     参考地点与搜索面板对比较盘不影响其布局。
3. 页面（1640×900 基准）：
   - 页头“比较盘”，副标题“两盘并列 · 各盘独立宫位与相位”；
   - 左右两列各放置一张完整本命轮盘（中心 x=420/1230、y=330、
     半径 235，内部比例按 235/372 缩放），分别使用各自盘的上升/中天、
     宫头、星体与盘内相位；
   - 每个轮盘下方依次列出本盘时间/地点、上升/中天/宫制，四列十曜表
     （曜、星座度数、宫位、速度）、本盘 TDB/UT1/TT 与“盘内相位 N 条”；
     页面底部显示两盘共同的星历/时间来源页脚。
4. 其它：
   - `state.comparison` 由四行摘要以“第一盘时间 … · 第二盘角度 …”拼接，
     第二盘输入提交、清除覆盖或第一盘更新时重建；
   - 不新增领域 API；两张盘都通过既有的 `western::build_chart` 与本命
     视图模型得到；不改变关系盘、组合盘、太阳弧、七政或 LAP 搜索面板。

## 验证

- `qizheng.app`：两张测试请求构建的比较盘各自与本命视图一致（名称、
  星座度数、宫位、盘内相位数）；四行摘要、页脚与非法第二盘错误通过；
  第十项菜单标签、选中状态与点击切换通过；
- 真实 LAP：十项菜单包含 `chart_menu.comparison`，切换后
  `state.chart_kind` 为 `comparison`、标签为“比较盘”、
  `state.comparison` 含两盘 UT1、地点、上升/中天与宫制；第二盘面板改
  2011-06-01 后更新时间，清空后跟随第一盘；截图核对两轮独立宫位/相位、
  两盘十曜表与页脚；
- 比较盘截图为 2430×1320；盘种菜单截图已重拍为十项；
- 默认 18/18、应用 19/19、严格警告 19/19 零警告；链接与
  `git diff --check` 通过。

## 来源与边界

- Java 参照：`ChartMode.COMPARISON_MODE`、西洋菜单顺序与比较盘
  `comparison_` 前缀（仅查阅行为）；
- 本页面不显示跨盘相位、互落宫位、组合中点、宫头数字表或城市名称；
  不实现主限、小行星或恒星；
- 两盘各自的星历位置、宫位与相位由现有领域计算；比较盘只是独立展示，
  不引入新的合盘算法或 Swiss Ephemeris；
- 第二盘面板与启动参数沿用组合/关系盘输入，未填写时跟随第一盘。

## 后果

- 用户可在同一页看到两张本命盘的完整独立轮盘、各自上升/中天与盘内
  相位，并可切换第二盘输入进行对比；
- 关系盘仍专用于跨盘相位与互落宫位，组合盘仍专用于中点合成，比较盘
  不复制它们的结果，三者职责分离；
- 盘种菜单由九项变为十项，现有菜单截图与文档中的盘种列表同步更新；
  其余盘种页面保持不变。

> 后续：[ADR-0143](0143-western-comparison-aspect-table.md) 在两列右半栏
> 增加盘内相位文本表；比较盘仍不计算跨盘相位。
