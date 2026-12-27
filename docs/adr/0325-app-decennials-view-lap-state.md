# ADR-0325：应用希腊十年视图模型与 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternDecennialsLevel`、`WesternDecennialsViewModel` 与
  `make_western_decennials_view_model(chart, target_jd_tdb, options)`；
  `app/src/western_view_model.cpp` 调用 `decennials` 生成 75.25 年周期
  树并按左闭右开求目标命中链与 7 个 L1 表；`app/src/shell.hpp` 的
  `ShellViews` 末尾追加 `decennials`；`app/src/main.cpp` 在初始视图与
  每次输入重建时构建该视图，并新增只读 LAP 状态 `state.decennials` 与
  `state.decennials_periods`；`app/tests/app_test.cpp` 增加桩盘测试；
  不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/shell.hpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域 API、星历、数据文件或依赖
- 承接：[ADR-0170](0170-western-decennials.md)、
  [ADR-0256](0256-western-decennials-l3-l4.md)、
  [ADR-0259](0259-western-decennials-explicit-start-ruler.md)、
  [ADR-0262](0262-western-decennials-start-rules.md)、
  [ADR-0296](0296-western-decennials-sect-light-affliction.md) 与
  [ADR-0300](0300-western-decennials-day-cycle-subdivision.md) 的希腊十年
  领域 API，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 15 域
  “希腊十年未接入盘面或 LAP”的现状；采用与
  [ADR-0322](0322-app-firdaria-view-lap-state.md)（法达）、
  [ADR-0323](0323-app-profection-view-lap-state.md)（小限）和
  [ADR-0324](0324-app-zodiacal-releasing-view-lap-state.md)（黄道释放）
  相同的目标时刻共享约定
- 决定：先做希腊十年的语义接入：用固定 75.25 年（903 个月、7 个 L1
  主周期的一完整轮）调用 `decennials`，求目标时刻命中的 L1..L4 链与
  7 个 L1 表，接入应用视图与只读 LAP 状态；不改界面视觉、不新增页面或
  选项控件

## 背景

希腊十年领域 API 已有昼夜/黄经序列、129 个月 L1、L2 小年月数、L3/L4
按小年比例或 129 天周期递归再分、起算主星推导规则与显式起算主星、
宗派光体受克规则与 360 天/自定义分配年（ADR-0170、ADR-0256、ADR-0259、
ADR-0262、ADR-0296、ADR-0300），但应用没有希腊十年视图或 LAP 状态。
界面视觉细节需人工配合，本轮按“语义接入”做法，为自动化核对与后续页面
提供只读摘要；不改盘种、页面、布局与绘制。

## 决定

1. `WesternDecennialsLevel` 保存一级周期的 `level`、`ruler`、
   `start_jd_tdb`/`end_jd_tdb`；`WesternDecennialsViewModel` 保存
   `natal_jd_tdb`、`target_jd_tdb`、`year_days`、`day_chart`、
   `first_ruler`、`start_rule`、`sect_light_afflicted`、`subdivision`、
   `current`（目标命中链，从 L1 到最深命中层）与 `summary`/`periods`
   文本。
   - `summary` 形如
     `目标 0.000 年 · 昼生 · 起运 太阳（宗派光体） · L1 太阳 0.000–10.750 年 · L2 水星 0.000–1.583 年`
     （“年”为 `year_days` 天，默认 360 天；年龄和区间以本命起算并保留
     三位小数；起运统治者与起算规则名取自 `classical_ruler_name` 与
     `decennials_start_rule_name`）；
   - `periods` 为 7 个 L1 主周期（一完整 903 个月循环），形如
     `月亮 0.000–10.750 年 · 火星 10.750–21.500 年 · … · 太阳 64.500–75.250 年`。
2. `make_western_decennials_view_model` 调用
   `decennials(chart, 75.25, options)`；`options` 默认 `max_level=2`、
   `year_days=360`、`start_rule=SectLight`、`subdivision=Proportional`
   （领域可传其他规则、显式起算主星、129 天周期或 3/4 层）。目标早于
   本命、目标 ≥75.25 年（周期末端）或目标不落在已释放周期内时返回带
   `decennials view` 上下文的错误；目标非有限、选项非法、缺七曜或
   七曜黄经非有限等由领域返回的错误同样带该上下文。不调用星历 provider、
   不修改 `Chart`、既有视图字段、盘种或界面。
3. `app/src/main.cpp`：
   - 初始构建时用星盘时刻（目标未设，目标年龄 0）构建希腊十年视图；
   - 每次 `input.apply` 重建时使用共享目标时刻 `target_time`（留空取
     星盘时刻）；目标越界、早于本命或计算失败时打印 stderr 并置空该
     视图，不影响其他视图与既有状态；
   - `ShellViews::decennials` 保存当前视图指针（末尾追加，默认空）。
4. LAP 新增只读状态：
   - `state.decennials`：`summary` 文本；
   - `state.decennials_periods`：`periods` 文本（7 个 L1）。
   视图不可用时两者为空。应用不新增希腊十年页面、盘种、菜单项或选项
   控件；`start_rule`/`first_ruler`/`subdivision`/`max_level` 等选项不
   通过界面暴露（领域 API 仍可直接调用）。初始与留空目标取星盘时刻
   （目标年龄 0），与法达/小限/黄道释放的共享目标约定一致。

## 验证

- `app/tests/app_test.cpp`（桩 provider）：
  - 出生目标（`target = natal`）：视图 `current` 与 `decennials` 周期树
    独立遍历结果逐层一致（level/统治者/起止 TDB），`summary` 与按领域
    结果独立拼装的预期一致，`periods` 的 7 个 L1 逐项独立拼装一致，
    `year_days`/昼夜/起运主星/起算规则/受克标记/细分方式回显正确；
  - 1 年目标：当前链与独立遍历一致，`summary` 含 `目标 1.000 年`、
    `L1`、`L2`；75 年目标仍在 75.25 年跨度内且当前链非空；
  - 75.25 年目标、早于本命目标与非有限目标返回错误；
  - `options.max_level = 4` 时当前链达到 L4 且 `summary` 含 `L3`/`L4`；
  - `first_ruler = Saturn` 时有效规则为 `ExplicitFirstRuler`、摘要含
    `起运 土星（显式主星）`；`subdivision = DayCycle` 回显；
  - 非法 `max_level = 5` 与土星黄经非有限返回错误。
- 真实 LAP 读取（`qizheng_app`）：初始
  `state.decennials` 为
  `目标 0.000 年 · 夜生 · 起运 月亮（宗派光体） · L1 月亮 0.000–10.750 年 · L2 月亮 0.000–2.083 年`，
  `state.decennials_periods` 为 7 个 L1（月亮 0–10.750 年、火星
  10.750–21.500 年、土星 21.500–32.250 年、木星 32.250–43.000 年、金星
  43.000–53.750 年、水星 53.750–64.500 年、太阳 64.500–75.250 年）。
  注入共享目标时刻 `2027-06-01T12:00:00` 并应用后，
  `state.decennials` 更新为
  `目标 1.549 年 · 夜生 · 起运 月亮（宗派光体） · L1 月亮 0.000–10.750 年 · L2 月亮 0.000–2.083 年`，
  `state.decennials_periods` 不变。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可通过 LAP 读取目标时刻的当前希腊十年 L1..L2 链与 7 个 L1 主
  周期表；初始状态对应星盘时刻（目标年龄 0）。每次输入重建多调用一次
  `decennials`（span 75.25 年、默认两层），只在视图重建时发生，不进入
  每帧绘制。
- 固定 75.25 年跨度意味着目标时刻须在本命后 75.25 年内，否则该视图
  为空（不改变其他状态）。页面、盘种、视觉与截图不变；后续希腊十年
  页面可复用 `WesternDecennialsViewModel`。

## 来源与边界

- 希腊十年规则、起算、受克与细分沿用 ADR-0170、ADR-0256、ADR-0259、
  ADR-0262、ADR-0296 与 ADR-0300；
- 本轮不新增领域算法、星历、数据或第三方资源；文本格式由本仓库约定，
  不改既有 LAP 对象与界面。
