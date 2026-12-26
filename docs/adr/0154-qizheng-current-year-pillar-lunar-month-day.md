# ADR-0154：七政中心提示补充当前年柱与农历月日

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：七政中心提示的当前块在虚岁前补充当前年柱、
  在虚岁后补充当前农历月日；所选流年虚岁等于当前虚岁时仍不重复追加
  当前块；领域、视图字段、应用测试、LAP 状态与文档已更新；只重拍
  中心提示与童限提示两张含当前块的截图
- 范围：`include/qizheng/lunar.hpp`、`src/lunar.cpp`、
  `tests/four_pillars_test.cpp`、`app/src/view_model.hpp`、
  `app/src/view_model.cpp`、`app/src/wheel.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/JAVA-RENDERING.md`、`docs/SIZHU.md`、`README.md`、`AGENTS.md`
  与两张提示截图；
  不改星盘、四柱规则、流年选择、盘面环层、命中区域、今日行或左栏布局
- 承接：[ADR-0151](0151-qizheng-current-date-line.md) 的当前日期行、
  [ADR-0152](0152-qizheng-current-age-limits.md) 的当前虚岁/当前限与
  [ADR-0153](0153-qizheng-current-limit-highlight.md) 的默认当前虚岁
  高亮
- 决定：只增加月日文本接口与两个视图字段，不新增 LAP 命令、环层或
  自动选择；不复制 Java Moira 的 GPL 代码、`.prop` 表或截图资源

## 背景

Java `ChartData` 的 `show_now` 当前块包含当前年柱、当前虚岁、农历月日
与当前虚岁的童限/小限/月限/飞限；本应用已在中心提示当前块中显示
当前虚岁与四限（ADR-0152），但缺少当前年柱与当前农历月日，左栏今日行
则是“公历日期 · 农历日期 · 虚岁”。本轮补齐当前块剩余的两项，使其
顺序与内容更接近 Java 的可见当前信息。

## 决定

1. 领域新增 `lunar_month_day_text(const CivilDateTime&) noexcept`：
   - 返回农历月名加日名，不含“农历”和年，如“十一月十八”
     “十二月廿三”“闰二月初一”；
   - 复用 `lunar_day_text` 的日期范围（2..3000 年）与校验，仅取
     `CivilDateTime` 的民用年、月、日，不做时区、夏令时、真太阳时或
     UTC/UT1 换算；非法日期或转换失败时为空。
2. `ChartViewModel` 新增：
   - `current_year_pillar`：对传给视图的 `now_local` 调用
     `qizheng::four_pillars` 后取 `pillar_name(pillars->year)`，如
     “丙午”；年柱以立春为界，沿用仓库四柱的北京时间节气口径，因此
     可能与农历年不同；未提供当前日期或四柱失败时为空；
   - `current_lunar_month_day_text`：由 `lunar_month_day_text` 求得，
     如“十一月十八”；未提供当前日期或转换失败时为空。
   两个字段与既有当前日期/当前虚岁一样只在视图重建时按本机本地民用
   日期刷新，不自动选择流年虚岁。
3. 中心提示当前块格式改为：
   `当前 丙午年 · 2 岁 · 农历十一月十八 · 童限 未 · 小限 未 ·
   月限 午 · 飞限 申`。
   - 年柱、虚岁、农历月日、当前四限依次拼接，缺项省略；
   - 当前块仍在未选流年或所选流年虚岁不等于当前虚岁时追加；所选流年
     虚岁等于当前虚岁时整块不追加（因此该状态下不显示当前年柱/月日），
     以免重复年龄与四限；
   - 示例盘固定本地日期 `2026-12-26` 的当前块为
     `当前 丙午年 · 2 岁 · 农历十一月十八 · 童限 未 · 小限 未 ·
     月限 午 · 飞限 申`。
4. 左栏今日行保持“今日 公历日期 · 农历日期 · 虚岁 N”，不加入年柱；
   当前年柱与农历月日只在中心提示当前块中显示。
5. LAP 新增 `state.current_year_pillar` 与
   `state.current_lunar_month_day`；`state.current_lunar` 保持完整农历
   日期文本；不新增命令，也不改变 `state.flow_age` 或任何流年状态。

## 依据

- Java `ChartData` 的 `show_now` 当前块同时给出 `now_year`、年龄、农历
  月日与当前限；当前应用已有年龄与当前限（ADR-0152），补上年柱和月日
  即可覆盖该块的全部可见字段；
- 年柱直接复用仓库 `four_pillars`，与本应用四柱显示和立春边界保持
  一致，不引入第二套干支规则；
- 2026-02-10 为立春之后、农历乙巳年十二月廿三：年柱应为“丙午”，而
  农历年仍是乙巳，可验证两种口径不会互相替代；
- 农历闰月在 `2023-03-22` 返回“闰二月初一”，月名直接取 tyme4cpp 的
  农历月名，避免自行拼接闰月前缀。

## 验证

- `qizheng.four_pillars` 核对月日文本：
  2025-11-21 “十月初二”、2025-01-28 “十二月廿九”、2025-01-29
  “正月初一”、2024-02-10 “正月初一”、2023-03-22 “闰二月初一”、
  2026-02-10 “十二月廿三”、2026-12-26 “十一月十八”；非法日期同时
  检查 `lunar_day_text` 与 `lunar_month_day_text` 为空；
- `qizheng.app` 核对：
  - 未传 `now_local` 时两个新字段为空；
  - 固定 2026-12-26 时 `current_year_pillar` 为“丙午”、
    `current_lunar_month_day_text` 为“十一月十八”；
  - 默认与流年 15 的中心提示包含
    “当前 丙午年 · 2 岁 · 农历十一月十八”；流年 2（等于当前虚岁）
    时中心提示不重复当前块；
  - 固定 2026-02-10 时年柱“丙午”，而 `current_lunar_text` 为
    “农历乙巳年十二月廿三”、月日为“十二月廿三”、今日行为
    “今日 2026-02-10 · 农历乙巳年十二月廿三 · 虚岁 2”；
- 真实 LAP：
  - `center_tip` 核对默认、流年 15、流年 5 的当前块前缀
    “当前 <年柱>年 · <虚岁> 岁 · 农历<月日>”；
  - `flow_now` 核对 `state.current_year_pillar` 为两个汉字、
    `state.current_lunar_month_day` 为 `state.current_lunar` 的后缀，
    提交出生时刻后两个字段保持不变；
- 只重拍 `qizheng-center-tip-2025.png` 与
  `qizheng-child-limit-tip-2025.png`（两者都含当前块）；当前虚岁月限
  截图因所选虚岁等于当前虚岁不显示当前块，其余七政与西洋/比较盘
  截图不变；
- 三套构建（含 `-Wall -Wextra -Wpedantic` 严格警告构建）、CTest
  （18/18、19/19、19/19）与 29 条真实 Wayland LAP 通过；Markdown 链接
  无缺失，`git diff --check` 无问题。

## 参考

- [APP.md](../APP.md)、[LAP.md](../LAP.md)、
  [JAVA-RENDERING.md](../JAVA-RENDERING.md)、
  [SIZHU.md](../SIZHU.md)、
  [README.md](../../README.md)、[AGENTS.md](../../AGENTS.md)；
- [lunar.hpp](../../include/qizheng/lunar.hpp)、
  [lunar.cpp](../../src/lunar.cpp)、
  [four_pillars_test.cpp](../../tests/four_pillars_test.cpp)、
  [view_model.hpp](../../app/src/view_model.hpp)、
  [view_model.cpp](../../app/src/view_model.cpp)、
  [wheel.cpp](../../app/src/wheel.cpp)、
  [main.cpp](../../app/src/main.cpp)、
  [app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0151](0151-qizheng-current-date-line.md)、
  [ADR-0152](0152-qizheng-current-age-limits.md)、
  [ADR-0153](0153-qizheng-current-limit-highlight.md)。
