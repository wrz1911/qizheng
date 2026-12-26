# ADR-0151：七政左栏当前日期行

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：七政左栏命身块下方常显本机当前公历与农历
  日期（如“今日 2026-12-26 · 农历丙午年十一月十八”）；应用测试、
  LAP、三套构建与全部测试通过；重拍全部 18 张含七政盘的截图
- 范围：`app/src/view_model.cpp`、`app/src/view_model.hpp`、
  `app/src/time_input.cpp`、`app/src/time_input.hpp`、
  `app/src/page.cpp`、`app/src/main.cpp`、`app/tests/app_test.cpp`、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md`、
  `README.md`、`AGENTS.md`；不改出生日期、流年虚岁、月限公式或圆盘
- 承接：[ADR-0147](0147-qizheng-center-lunar-date.md) 的出生 UT1
  日期/农历显示与 [ADR-0148](0148-qizheng-month-limit.md) 的当前
  虚岁月限
- 后续：[ADR-0152](0152-qizheng-current-age-limits.md) 在今日行追加
  当前虚岁，并在中心提示追加当前虚岁与当前限
- 决定：复用现有 `now_local` 参数和本机本地日期入口，不新增环境变量、
  时钟调用点、输入字段或盘面环层；不复制 Java Moira 的 GPL 代码、
  `.prop` 表或截图资源

## 背景

Java `ChartData` 的非西洋、非取盘模式默认 `show_now` 为真，会在资料
栏和 `center_tip` 输出当前日期块：当前年柱、农历月日，以及当前年龄的
童限/小限/月限/飞限。本应用此前已有：

- 出生 UT1 民用日期与农历日期（ADR-0147，位于中心提示）；
- 以当前本地日期驱动的当前虚岁月限（ADR-0148，位于左栏末行与中心
  提示，仅在已应用流年虚岁等于当前虚岁时显示）；
- 输入面板“当前”按钮按当前年份填流年虚岁草稿（ADR-0141，不自动应用）。

盘面本身没有当前日期显示，因此使用者无法一眼看到“今天”对应的公历与
农历日期。

## 决定

1. `make_chart_view_model` 复用已有可选参数 `now_local`（主程序传入
   `current_local_civil()`）。当它存在时：
   - `current_date_text = format_civil_date(*now_local)`，格式
     “YYYY-MM-DD”；
   - `current_lunar_text = lunar_day_text(*now_local)`，如
     “农历丙午年十一月十八”。
   二者不改变出生 UT1 日期、农历日期、流年虚岁或月限计算。
2. 新增 `current_date_line(view)` 只负责拼接左栏显示文本：
   “今日 YYYY-MM-DD · 农历…”。公历日期缺失时只显示农历，农历缺失时
   只显示公历，两者都缺失时为空。七政页不渲染空行。
3. `draw_identity_block` 在“起限 …”末行下方、图例标题上方绘制该行
   （左栏 `x=30`、`y=213`、行高 16、字号 10.6、dim 色）。它不改变
   命身各行、图例、神煞、说明或卦气的位置。
4. 日期值在视图重建时读取一次（启动、或提交输入后重建），不是每秒
   刷新的实时时钟；不自动选择流年虚岁，不自动显示当前虚岁的童限/
   小限/月限/飞限，也不把当前年柱加入盘面。
5. 时间口径为本机本地民用日期（`std::localtime` 的
   `current_local_civil()`），不是星盘 UT1 日期，也不是出生地当地日期；
   与 Java 带时区/夏令时的本地日期在跨时区或跨午夜时可能不同。
6. LAP 新增只读状态：
   - `state.current_date`：当前公历日期文本；
   - `state.current_lunar`：当前农历日期文本。
7. 不实现 now 环、当前时刻流年星体、自动定位、常显当前虚岁、当前
   年柱中心提示或公历日期时间轴；这些仍留给后续里程碑。

## 依据

- Java 的当前日期块只在非取盘、非西洋模式出现，位置在资料栏与中心
  提示；本应用保持“单一整页浅色常显”，把当前日期作为左栏常显行最小
  侵入地接入，并且不改动圆盘结构；
- `lunar_day_text` 已在 ADR-0147 实现了 2..3000 年的民用日期到农历
  日期转换，当前日期只需复用，不引入新历法数据或 GPL 资源；
- 主程序的 `make_chart_view_model` 调用已经传入
  `current_local_civil()`，无需新增时钟入口，也不把时间来源隐藏在
  领域库中；
- 以单独“今日”行显示，避免与出生日期混淆；中心提示保留出生 UT1
  日期/农历，左侧显示当前日期，两者有明确标签。

## 验证

- `qizheng.app`：
  - 不传 `now_local` 时 `current_date_text`、`current_lunar_text` 与
    `current_date_line` 全为空；
  - 固定 `now_local = 2026-12-26 12:00:00` 时，字段分别为
    “2026-12-26”“农历丙午年十一月十八”，行文本为
    “今日 2026-12-26 · 农历丙午年十一月十八”；
- 真实 LAP（默认七政页的当前虚岁/当前日期检查）核对
  `state.current_date` 等于运行日期的 `YYYY-MM-DD`、
  `state.current_lunar` 以“农历”开头并含“年”“月”，提交输入并重建
  视图后两值保持不变；
- 本轮实现时的实际值为 2026-12-26 / 农历丙午年十一月十八；截图抓帧
  日期同为 2026-12-26，因此全部七政截图包含该行；
- 已重拍全部 18 张含七政盘的页面/提示截图；西洋与比较盘截图不显示
  该行，保持不变；
- 三套构建（含 `-Wall -Wextra -Wpedantic` 严格警告构建）、CTest
  （18/18、19/19、19/19）、29 条真实 Wayland LAP 通过；Markdown
  链接无缺失，`git diff --check` 无问题。

## 参考

- [APP.md](../APP.md)、[LAP.md](../LAP.md)、
  [JAVA-RENDERING.md](../JAVA-RENDERING.md)、
  [README.md](../../README.md)、[AGENTS.md](../../AGENTS.md)；
- [view_model.cpp](../../app/src/view_model.cpp)、
  [view_model.hpp](../../app/src/view_model.hpp)、
  [time_input.cpp](../../app/src/time_input.cpp)、
  [time_input.hpp](../../app/src/time_input.hpp)、
  [page.cpp](../../app/src/page.cpp)、
  [main.cpp](../../app/src/main.cpp)、
  [app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0141](0141-app-current-flow-age-button.md)、
  [ADR-0147](0147-qizheng-center-lunar-date.md)、
  [ADR-0148](0148-qizheng-month-limit.md)。
