# ADR-0023：应用接入卦气与昼夜输入

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：已在输入面板增加昼夜（卦气）分段、在整页左侧
  显示完整卦气摘要，并同步视图测试、LAP 与真实窗口快照。
- 范围：应用输入面板、共享输入状态、视图模型、整页左侧显示与 LAP 投影；
  不改卦气领域口径、数据或西洋盘
- 承接：[ADR-0012](0012-app-rule-summary-and-explicit-pillars.md)、
  [ADR-0014](0014-guaqi-counting-and-independent-api.md)、
  [ADR-0018](0018-in-app-time-location-input.md)、
  [ADR-0020](0020-app-four-pillars-integration.md)
- 说明：仍保持七政四余单一整页浅色盘面；昼夜是输入值，不是新的显示
  模式或主题切换。

## 背景

领域 `guaqi()` 已按 ADR-0014 实现：年干先取卦宫，沿地支逆序数到昼生
太阳或夜生太阴所在宫，推干后取禄宫。它需要显式传入：

- 年干（应用已有，由显式年柱或四柱用时提供）；
- 昼/夜生；
- 太阳宫支与太阴宫支。

应用此前只在左侧显示神煞规则与八张选表摘要，没有显示卦气；原因是
缺少显式的昼夜输入。命盘中的太阳、太阴落宫已经可得，因此日月宫不必
让用户重复输入；真正需要补充的是昼夜。领域本身不把昼夜从地点或升落
自动推算，应用也应保持这个边界。

## 决定

1. 在共享输入中增加 `day_birth`（默认 `true`，即昼生），并贯穿
   `ChartInputCurrent`、`ChartInputDraft`、`ParsedChartInput` 与
   `ShellState`。输入面板在“宫制”右侧增加“昼夜（卦气）”分段控件：
   “昼生”/“夜生”，显示当前草稿值；点击只改变草稿，应用后生效，
   取消不改已提交值。
2. 该设置没有命令行选项，启动默认昼生；与其他面板设置一样在盘种之间
   共享。它不改变星盘时刻、时支、四柱、命盘或西洋盘，只影响卦气。
3. `make_chart_view_model` 增加可选参数 `bool day_birth = true`，并在
   视图中新增 `guaqi` 字符串。新增 `guaqi_text(year_stem, day_birth,
   sun_palace, moon_palace)` 负责调用领域 `guaqi()` 并格式化；年干取自
   活动规则输入，太阳/太阴宫支取自 `Chart::bodies` 的落宫。
   输出格式为：
   `昼生 · 乾·亥 → 日宫卯 → 逆8步 → 壬 → 禄亥`。
4. 七政四余页左侧在“神煞”与“说明”之间增加一行“卦气”，完整显示
   起卦、光体宫、步数、推干和禄宫；下方“说明”整体下移但仍在页脚
   分隔线之上。不增加摘要/完整切换或弹层。
5. LAP 增加 `input.day.day`/`input.day.night` 对象，
   `state.input_day_birth`（面板草稿）、`state.day_birth`（已提交）与
   `state.guaqi`；点击与应用走真实输入面板路径。
6. 不改动 `qizheng::guaqi`、`GuaqiInput`、`GuaqiResult`、数据文件与
   卦气逆数口径；不引入太阳高度/升落自动昼夜判断。

## 依据

- [ADR-0014](0014-guaqi-counting-and-independent-api.md) 与
  [SHENSHA.md](../SHENSHA.md) 的卦气逆数规则、两则《张果星宗》算例；
- [APP.md](../APP.md) 的默认示例（甲子年、太阳与太阴在卯宫）给出
  昼生卦气“乾·亥 → 日宫卯 → 逆8步 → 壬 → 禄亥”；
- 应用测试核对默认昼生、夜生切换与日月宫不同的 `guaqi_text` 结果；
- LAP 真实流程核对面板草稿与已提交值的区别及切换后的卦气文本；
- 真实 Wayland 快照核对输入面板昼夜分段、左栏卦气行与下移后的说明。

## 后果

- 卦气在应用内完整显示，且与其他盘面信息同时常显；
- 昼夜是用户输入，默认昼生；应用不根据地点、日期或太阳高度自动判断
  昼夜，用户需要按出生时段选择；
- 太阳/太阴宫落随命盘时间与星历变化；昼夜不随命盘变化；
- 神煞 99 表后由 [ADR-0024](0024-app-complete-shensha-tables.md) 在
  同一页面显示；流年虚岁选择与年格高亮后由
  [ADR-0026](0026-app-flow-year-age.md) 接入，当前大限宫段高亮再由
  [ADR-0027](0027-current-limit-segment-highlight.md) 接入；行限度或
  星格判定仍未实现，这些不在本 ADR 范围内；
- 设置只在输入面板中修改，没有新增命令行选项；应用启动后的初始示例
  仍使用显式年柱/月支/时支与昼生默认值。

## 参考

- [APP.md](../APP.md)、[SHENSHA.md](../SHENSHA.md)、[LAP.md](../LAP.md)；
- [chart_input.hpp](../../app/src/chart_input.hpp)、
  [view_model.hpp](../../app/src/view_model.hpp)、
  [view_model.cpp](../../app/src/view_model.cpp)、
  [shell.cpp](../../app/src/shell.cpp)、
  [main.cpp](../../app/src/main.cpp) 与
  [app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0014](0014-guaqi-counting-and-independent-api.md)。
