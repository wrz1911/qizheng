# ADR-0026：应用的当前流年虚岁与年格高亮

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：输入面板新增“流年虚岁”；有效提交后起岁环
  高亮对应年格，圆心追加“流年 年柱 · N 岁”；视图测试、LAP 验证与真实
  快照已更新。
- 范围：应用输入、视图校验、起岁环高亮与圆心摘要、LAP 投影；不改
  `limit_start`、`limit_years`、`limit_ranges`、`limits.json`，不实现
  流年星、公历年份/日期、行限度或顶度
- 承接：[ADR-0018](0018-in-app-time-location-input.md)、
  [ADR-0021](0021-major-limit-ranges-and-ring.md)、
  [ADR-0025](0025-major-limit-year-ticks.md)
- 说明：仍保持七政四余单一整页浅色盘面；流年选择是同一盘面上的年份
  标记，不增加显示模式、标签页或弹层。

> 后续：[ADR-0027](0027-current-limit-segment-highlight.md) 增加当前
> 大限宫段的蓝色高亮与圆心“大限 宫名”行，圆心由四行扩展为五行；本
> ADR 的输入字段、虚岁校验、年柱推导与年格粉色高亮口径不变。

## 背景

ADR-0025 已在起岁环外缘画出整数岁的年格细刻度，但还没有“当前流年”：
用户无法指定这一年的虚岁，环上也没有对应高亮。用户要求的“大限/流年
环”需要这一层选择。

本库没有“虚岁→公历年份/日期”的历法换算数据；星盘示例的 TDB/UT1 也
不必与四柱用时一致。可确定的是：

- 起岁环由 `limit_ranges` 的十二段虚岁区间与宫界给出；
- 当前活动年柱（显式年柱，或填写四柱用时后的年柱）已知；
- 同一虚岁推进一年，年柱在六十甲子中前进一位。

因此本轮把“当前流年”定义为**按虚岁选择的年格**，年柱由活动年柱与
虚岁推出；不猜测公历年份。

## 决定

1. 输入面板新增第五个文本字段“流年虚岁（1 岁起；留空不标）”，全宽
   500 逻辑像素；面板高度由 540×424 改为 540×486，宫制、昼夜、提示与
   应用/取消按钮整体下移。空文本表示不标流年。
2. `ChartInputCurrent`、`ChartInputDraft`、`ParsedChartInput` 增加
   `flow_age`（已提交的 `std::optional<int>`、草稿文本、解析结果）。
   `parse_chart_input` 对去空白后的非空文本用 `std::from_chars` 解析
   正整数；`0`、负数、小数、非数字等返回
   “流年虚岁无效：请输入正整数”。
3. `make_chart_view_model(..., bool day_birth = true,
   std::optional<int> flow_age = std::nullopt)` 在计算
   `limit_ranges` 后校验：设 `max_age = ceil(末段终点) - 1`，流年虚岁
   须在 `1..max_age`；越界返回
   “流年虚岁须在 1 至 N 之间”。示例盘末段终点为 100.5，故
   `max_age = 100`。校验通过后设置 `view.flow_age` 与
   `view.flow_year`：`flow_year` 由当前活动年柱的天干、地支分别加
   `(flow_age - 1)` 后按 10/12 循环得到。示例甲子年、虚岁 15 为
   “戊寅”，虚岁 100 为“癸卯”。
4. 起岁环在对应年格画淡色高亮：范围为
   `[flow_age, min(flow_age + 1, 末段终点))`，用
   `limit_ring_age_angle` 转为屏幕角度后绘制；高亮先于环线、十二宫
   分界线、年格刻度与段内数字绘制，因此界线和标签仍可见。跨 12 点的
   高亮按一条连续弧绘制；末段只余半岁时（虚岁 100）只亮半年。年格
   细刻度与“各宫起岁”标签的口径不变。
5. 有流年选择时，圆心改为四行：命宫、身宫、起限与
   “流年 年柱 · N 岁”（无年柱时省略年柱）；四行整体重排为
   `-33/-11/+11/+33` 逻辑像素，字号 11.2/11.2/10.2/9.2。未选择流年时
   仍保持原三行位置与内容。
6. `←`/`→` 改变时支（从而改变命宫与大限区间）时，已应用的流年虚岁
   被清除并重建视图；`↑`/`↓` 身法、年柱与月支步进不改变大限区间，
   不清除流年。经输入面板提交时，则按新盘重新校验输入的流年虚岁；
   失败时保留面板并显示错误，成功才更新已应用的流年。流年不影响
   星盘、四柱、卦气或大限区间。
7. 流年虚岁校验失败直接显示“流年虚岁须在 …”或“流年虚岁无效：…”，
   不添加“排盘失败：”前缀；其他排盘错误仍保留原前缀。
8. 不新增命令行选项；LAP 增加 `input.flow_age`、`state.flow_age`、
   `state.flow_year`，`state.input_focus` 增加 `flow_age`。输入面板的
   Tab/Shift+Tab 按五个文本字段循环。
9. 本轮不实现流年星、流年神煞、公历年份/日期对应、当前大限（宫段）
   高亮、行限度、顶度/顶星，也不改变 `Chart` 或领域接口。

## 后果

- 用户可以在单一整页上按虚岁标出当前流年：环上高亮该年格，圆心显示
  推得的年柱与虚岁；不标流年时页面与 ADR-0025 一致；
- 流年不依赖虚构的公历换算，年柱由活动年柱推出；四柱用时改变活动
  年柱后，同一虚岁的流年年柱随之改变；
- 流年虚岁受当前大限总区间约束；时支改变后旧选择被清除，避免留下
  越界或错位的年格；
- 面板高度增加到 486 逻辑像素，仍位于 1620×880 窗口与最小
  1280×720 窗口内，不覆盖页脚底部；单页信息不增加切换；
- `ChartViewModel::flow_age/flow_year` 为纯显示字段，不进入星盘或
  四柱结果；后续若接入公历时间轴或流年星，应在此定义上另行决定。

## 参考

- [LIMITS.md](../LIMITS.md)、[APP.md](../APP.md)、[LAP.md](../LAP.md)；
- [chart_input.hpp](../../app/src/chart_input.hpp)、
  [chart_input.cpp](../../app/src/chart_input.cpp)、
  [view_model.hpp](../../app/src/view_model.hpp)、
  [view_model.cpp](../../app/src/view_model.cpp)、
  [wheel.cpp](../../app/src/wheel.cpp)、
  [main.cpp](../../app/src/main.cpp)、
  [shell.cpp](../../app/src/shell.cpp)、
  [app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0018](0018-in-app-time-location-input.md)、
  [ADR-0021](0021-major-limit-ranges-and-ring.md)、
  [ADR-0025](0025-major-limit-year-ticks.md)。
