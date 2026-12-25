# ADR-0071：应用太阳弧日期范围搜索

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：太阳弧页顶部加入“太阳弧搜索”按钮；共用的
  搜索面板扩展为流年/推运/太阳弧三种模式；真实 LAP 搜索得到 5 条并
  生成新截图，太阳弧页截图已重拍。
- 范围：`app/src/transit_search.*`、`app/src/shell.*`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/LAP.md`、
  `docs/APP.md`、`docs/WESTERN.md` 与截图；不改太阳弧盘本身、盘种菜单
  或其他盘面
- 承接：[ADR-0054](0054-app-transit-range-search.md)、
  [ADR-0069](0069-app-progression-range-search.md)、
  [ADR-0070](0070-western-solar-arc-range-search.md)
- 说明：Java 的太阳弧搜索菜单只作功能范围参照；本应用沿用现有面板、
  自有领域 API 与 LAP 对象，不复制 Java 源码或资源。

## 背景

ADR-0070 已提供 `find_solar_arc_aspects`，但应用只在流年/推运页提供
搜索面板。太阳弧页没有范围搜索入口；`TransitSearchCurrent` 原先只有
流年/推运布尔模式，无法安全承载第三种模式。

## 决定

1. 模式模型：
   - `TransitSearchMode` 枚举流年 `transit`、推运 `progression`、
     太阳弧 `solar_arc`；`TransitSearchCurrent::mode` 保存最近成功搜索
     的模式；
   - `chart_has_search_panel` 覆盖流年/推运/太阳弧三个盘种；
     `chart_search_label` 分别给出“流年搜索”“推运搜索”“太阳弧搜索”；
     `chart_search_mode` 把盘种映射为搜索模式；
   - `state.transit_search_mode` 增加 `solar_arc`；节点 ID 继续沿用
     `topbar.transit_search` 与 `transit_search.*`，按钮文案随盘种变化。
2. 面板与结果：
   - 三种模式共用 540×560 面板；标题、按钮与星体字段标签随盘种变为
     “流年搜索/推运搜索/太阳弧搜索”“流年星体/推运星体/太阳弧星体”；
   - 结果、预填与分页按模式匹配；切换搜索页不误用旧模式结果；
   - 新增 `make_solar_arc_search_result`：调用
     `find_solar_arc_aspects`，摘要以“太阳弧”开头，事件行以“弧”开头并
     给出太阳弧度数，如
     `2048-03-26 05:26:50 UT1  弧日→天 刑相 90.00° · 弧 21.744°`；
   - 目标范围早于本命时领域返回错误，应用显示“太阳弧搜索失败：…”并保持
     面板；与太阳弧盘的单时刻目标互不影响。
3. 验证与截图：
   - `qizheng.app` 增加太阳弧搜索结果/模式辅助/预填测试；
   - 真实 LAP 以 `--chart-kind solar-arc` 启动，打开面板搜索太阳
     2025-08-01T04:00:00 至 2060-08-01T04:00:00，得到 5 条、摘要
     “太阳弧 太阳 · 共 5 条”，`state.transit_search_mode=solar_arc`；
   - 重拍太阳弧页截图（新按钮可见），新增
     `qizheng-western-solar-arc-search-2025.png`。

## 验证

- 默认 18/18、应用 19/19、严格警告 19/19 无警告；Markdown 链接与
  `git diff --check` 通过；流年/推运搜索回归保持原结果。

## 来源与边界

- 领域：`find_solar_arc_aspects`（ADR-0070）；
- 应用面板：ADR-0054/ADR-0069 的共用控件与模式隔离机制；
- 未实现内容：主限搜索、多方向体一次搜索、按容许度过滤；太阳弧搜索
  目标必须晚于本命，不提供逆向搜索。

## 后果

- 用户可在太阳弧页直接搜索太阳弧方向相位日期与太阳弧度数；流年与推运
  搜索行为及 LAP 兼容性不变；
- 三种模式共用一套面板，新增按钮只出现在三个搜索盘种顶部；其他盘种
  页面与既有截图逻辑不变。
