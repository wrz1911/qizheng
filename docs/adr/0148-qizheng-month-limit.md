# ADR-0148：七政当前虚岁月限

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `lunar_month_number` 与
  `month_limit_palace`；`make_chart_view_model` 接受可选的当前本地
  民用日期，流年虚岁等于当前虚岁时显示月限；左栏与点击中心提示按
  “童限、小限、月限、飞限”顺序显示；LAP 新增 `state.flow_month_limit`；
  领域测试、应用测试、真实 LAP 与三套构建零警告通过；新增当前虚岁
  月限页面截图
- 范围：`include/qizheng/lunar.hpp`、`src/lunar.cpp`、
  `include/qizheng/limit.hpp`、`src/limit.cpp`、
  `app/src/view_model.*`、`app/src/page.cpp`、`app/src/wheel.cpp`、
  `app/src/main.cpp`、`app/src/time_input.*`、
  `tests/four_pillars_test.cpp`、`tests/limit_test.cpp`、
  `app/tests/app_test.cpp`、`docs/`、`README.md`、`AGENTS.md`；不改环层
  几何、年格刻度和命中优先级
- 承接：[ADR-0146](0146-qizheng-child-limit.md) 的童限、
  [ADR-0147](0147-qizheng-center-lunar-date.md) 的农历日期与
  [ADR-0072](0072-qizheng-small-limit.md) 的小限
- 决定：复用现有左栏、中心提示与 `state.wheel_tip`，不新增面板、
  命令或输入字段；不复制 Moira GPL 代码、`.prop` 表或截图资源

## 背景

Java `ChartData.getMonthLimit(cur_age)` 由当前农历月减出生农历月，再按
虚岁求位移，给出月限宫。本应用已有童限、小限、飞限与出生农历日期，
但没有月限；中心提示虽然显示当前虚岁与农历日期，却不使用当前农历月
计算月限。Java 的月限只在当前虚岁的中心提示中出现，年格
`getLimitTip` 不包含月限。

## 决定

1. `lunar_month_number(const CivilDateTime&)` 返回 1..12 的农历月，
   闰月按同月数字处理（与 Java 的月份字段一致），非法日期返回空值；
   它与 `lunar_day_text` 共用 tyme4cpp 的 `LunarDay` 转换。
2. `month_limit_palace(life_palace, age, birth_lunar_month, current_lunar_month)`：
   - `index = current_lunar_month - birth_lunar_month`；
   - 若 `index < 0`，先 `+12` 并加 `age - 2`，否则加 `age - 1`；
   - 从命宫宫支按每宫 30° 退 `index` 宫，取模 12；
   - 年龄、月份或命宫无效时返回空值。
3. `make_chart_view_model` 增加可选的 `now_local` 参数；应用主程序传入
   `current_local_civil()`（`std::localtime` 口径）。视图模型在
   `flow_age` 等于 `now_local.year - birth_year + 1` 时，才用当前
   农历月与出生农历月计算 `flow_month_limit`；其他流年虚岁时为空。
   这不自动选择或改变流年虚岁，用户仍需通过“当前”按钮或手动填写并
   应用；月限不进入年格提示。
4. 左栏“命身”末行与点击中心提示按“童限（适用时）、小限、月限、
   飞限”的顺序显示；圆心常显起限行仍只追加小限。LAP 新增
   `state.flow_month_limit`，未达到当前虚岁条件时为空。
5. 出生农历月取星盘 **UT1 民用日期**；当前农历月取本机本地日期。
   当前虚岁按当前本地年份减星盘 UT1 出生年份加 1。这样做使月限只在
   当前虚岁出现、与 Java 的当前提示位置一致，但跨时区或跨午夜时农历
   月可能与 Java 不同；不显示当前农历日期、不实现 now 环或自动定位。

## 依据

- Java `ChartData.getMonthLimit` 与 `getLimitTip` 的显示位置（仅查阅）；
  月限公式按代码口径重写，不复制 GPL 资源；
- [ADR-0147](0147-qizheng-center-lunar-date.md) 的
  `lunar_day_text`/`lunar_month_number` 与 UT1 日期口径；
- 本仓库现有“当前”按钮按当前本地年份填流年虚岁草稿（ADR-0141），
  月限也要求应用当前虚岁后才显示，不改变该交互。

## 验证

- `qizheng.four_pillars` 核对 `lunar_month_number`：
  2025-11-21→10、2023-03-22 闰二月→2、2026-12-26→11，非法日期为空；
- `qizheng.limit` 核对月限：命宫申、虚岁 15、出生月 10 时，当前月
  10→午、12→辰、2→卯；虚岁 2、出生月 10、当前月 11→午；虚岁 1、
  出生月 10、当前月 9→戌；无效命宫/年龄/月份为空；
- `qizheng.app` 以固定本地日期 2026-12-26 核对流年 2 岁
  `flow_month_limit` 为“月限 午”（`小限 未`、`童限 未`、`飞限 申`），
  流年 15 岁为空；中心提示 2 岁含“月限 午”；
- 真实 LAP：默认出生 2000-01-01 的当前虚岁应用后
  `state.flow_month_limit` 以“月限 ”开头，取值在十二宫支内；
- 新增 `qizheng-current-age-month-limit-2026.png`；该图抓帧时本机日期
  为 2026-12-26、默认盘当前虚岁 2 岁、当前农历十一月，月限为午；
  其余七政与流年截图不变。

## 参考

- [LIMITS.md](../LIMITS.md)、[APP.md](../APP.md)、[LAP.md](../LAP.md)、
  [JAVA-RENDERING.md](../JAVA-RENDERING.md)、[SIZHU.md](../SIZHU.md)；
- [lunar.hpp](../../include/qizheng/lunar.hpp)、
  [lunar.cpp](../../src/lunar.cpp)、
  [limit.hpp](../../include/qizheng/limit.hpp)、
  [limit.cpp](../../src/limit.cpp)、
  [view_model.hpp](../../app/src/view_model.hpp)、
  [view_model.cpp](../../app/src/view_model.cpp)、
  [page.cpp](../../app/src/page.cpp)、
  [wheel.cpp](../../app/src/wheel.cpp)、
  [main.cpp](../../app/src/main.cpp)、
  [time_input.cpp](../../app/src/time_input.cpp)；
- [ADR-0072](0072-qizheng-small-limit.md)、
  [ADR-0141](0141-app-current-flow-age-button.md)、
  [ADR-0146](0146-qizheng-child-limit.md)、
  [ADR-0147](0147-qizheng-center-lunar-date.md)。
