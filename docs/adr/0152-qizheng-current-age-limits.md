# ADR-0152：七政当前虚岁与当前限

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：七政左栏今日行追加当前虚岁；中心提示在
  未选中当前虚岁流年时追加当前虚岁及当前虚岁的童限、小限、月限、
  飞限；应用测试、LAP、三套构建与全部测试通过；重拍全部 18 张含
  七政盘的截图
- 范围：`app/src/view_model.cpp`、`app/src/view_model.hpp`、
  `app/src/wheel.cpp`、`app/src/main.cpp`、`app/tests/app_test.cpp`、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md`、
  `README.md`、`AGENTS.md`；不改月限公式、大限区间、流程输入或圆盘
- 承接：[ADR-0151](0151-qizheng-current-date-line.md) 的今日日期行、
  [ADR-0148](0148-qizheng-month-limit.md) 的当前虚岁月限、
  [ADR-0145](0145-qizheng-fly-limit.md) 的飞限与
  [ADR-0146](0146-qizheng-child-limit.md) 的童限
- 后续：[ADR-0153](0153-qizheng-current-limit-highlight.md) 在未选
  流年时默认按当前虚岁高亮大限宫段与年格；
  [ADR-0154](0154-qizheng-current-year-pillar-lunar-month-day.md) 在
  中心提示当前块中补充当前年柱与农历月日
- 决定：复用现有 `now_local` 参数与当前限函数，不改出生时刻、流年
  选择或大限区间；不复制 Java Moira 的 GPL 代码、`.prop` 表或截图
  资源

## 背景

Java `ChartData` 在非取盘、非西洋模式下默认启用 `show_now`。资料栏与
`center_tip` 的当前日期块含当前年柱、农历月日和当前年龄的童限、小限、
月限、飞限。ADR-0151 只在七政左栏加入当前公历与农历日期行；当前虚岁
与当前虚岁的限仍只在“输入面板按当前年份填流年虚岁草稿”和“已应用
流年虚岁恰好等于当前虚岁”时出现，默认盘看不到当前年龄与当前限。

## 决定

1. 视图模型在 `now_local` 与出生年份都存在且
   `当前本地年份 − 星盘 UT1 出生年份 + 1 ≥ 1` 时，填写
   `current_age`。当前虚岁取星盘 UT1 出生年份，不取四柱用时的年柱。
2. 当前虚岁的四项限独立于已选流年虚岁，分别填写：
   - `current_child_limit`：`child_limit_text(view, *current_age)`；
   - `current_small_limit`：`small_limit_palace(...)` 的“小限 宫支”；
   - `current_month_limit`：用本机当前农历月与星盘出生农历月按
     `month_limit_palace` 求“月限 宫支”；不再要求已应用流年虚岁等于
     当前虚岁；
   - `current_fly_limit`：`fly_limit_text(view, *current_age)`。
   缺项为空。`current_limits_line` 按“童限、小限、月限、飞限”顺序以
   “ · ”连接非空项。
3. 左栏今日行由
   “今日 2026-12-26 · 农历丙午年十一月十八”扩展为
   “今日 2026-12-26 · 农历丙午年十一月十八 · 虚岁 2”，新增部分只追加
   当前虚岁，不把当前四限塞入左栏。
4. 中心提示在出生 UT1 日期与农历日期之后，若未选流年或
   `flow_age != current_age`，追加
   “ · 当前 N 岁 · 童限 … · 小限 … · 月限 … · 飞限 …”；
   若 `flow_age == current_age`，只显示已选流年的限，不重复追加当前块。
5. LAP 新增只读状态 `state.current_age` 与 `state.current_limits`；
   `state.current_limits` 是当前四项限的连接文本，不改变已有
   `state.flow_*` 含义。
6. 不自动选择流年虚岁，不自动高亮当前大限/小限，不显示当前年柱，
   不实现 now 环或具体公历日期时间轴；提示仍为单行文本，不实现悬停。

## 依据

- ADR-0148 已实现当前农历月驱动的月限，ADR-0146/0145 与
  `small_limit_palace` 已提供童限、飞限和小限，无需新增领域算法；
- Java 的 `show_now` 块与已选流年虚岁可以同时存在，因此当前虚岁与
  当前限应以“当前”标注独立显示；只在所选虚岁等于当前虚岁时省略当前
  块，避免同一组四限重复出现；
- 左栏空间已在 ADR-0151 验证，追加“虚岁 N”而不追加四限，可保持现有
  布局；当前限放在点击中心后的提示中，符合“常显当前虚岁、详细查看
  当前限”的交互；
- 主程序原本已传入 `current_local_civil()`，本改动不新增时钟调用点，
  也不改变月限公式在已选流年上的既有行为。

## 验证

- `qizheng.app` 固定 `now_local = 2026-12-26 12:00:00`：
  - `current_date_line` 为
    “今日 2026-12-26 · 农历丙午年十一月十八 · 虚岁 2”；
  - `current_age == 2`，当前限为
    “童限 未 · 小限 未 · 月限 午 · 飞限 申”；
  - `flow_age == 2` 时中心提示含当前选流年的限且不含“当前”块；
  - 未选流年或 `flow_age == 15` 时中心提示追加“当前 2 岁”与当前四限；
  - 未传 `now_local` 时当前日期、当前虚岁与当前限为空；
- 真实 LAP：
  - 默认七政页 `state.current_age` 为 2（抓帧日期 2026-12-26），
    `state.current_limits` 含“小限 ”与“月限 ”；
  - 中心提示默认、流年 15、流年 5 均含动态的“当前 N 岁”块；若所选
    虚岁等于当前虚岁，脚本相应不要求该块；
  - 输入面板把出生时刻改为 2000-01-01T12:00:00 后，
    `state.current_age` 更新为当前本地年份 − 2000 + 1，当前限随之更新；
- 三套构建（含 `-Wall -Wextra -Wpedantic` 严格警告构建）、CTest
  （18/18、19/19、19/19）、29 条真实 Wayland LAP 通过；Markdown
  链接无缺失，`git diff --check` 无问题；
- 已重拍全部 18 张含七政盘的页面/提示截图；输入面板与输入选择器两张
  因浮层遮住左栏今日行而与上轮逐字节相同；西洋与比较盘截图不显示
  当前虚岁行或七政中心提示，保持不变。

## 参考

- [APP.md](../APP.md)、[LAP.md](../LAP.md)、
  [JAVA-RENDERING.md](../JAVA-RENDERING.md)、
  [README.md](../../README.md)、[AGENTS.md](../../AGENTS.md)；
- [view_model.cpp](../../app/src/view_model.cpp)、
  [view_model.hpp](../../app/src/view_model.hpp)、
  [wheel.cpp](../../app/src/wheel.cpp)、
  [main.cpp](../../app/src/main.cpp)、
  [app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0145](0145-qizheng-fly-limit.md)、
  [ADR-0146](0146-qizheng-child-limit.md)、
  [ADR-0148](0148-qizheng-month-limit.md)、
  [ADR-0151](0151-qizheng-current-date-line.md)。
