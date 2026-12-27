# ADR-0324：应用黄道释放视图模型与 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternZodiacalReleasingLevel`、
  `WesternZodiacalReleasingViewModel` 与
  `make_western_zodiacal_releasing_view_model(chart, target_jd_tdb, lot,
  options)`；`app/src/western_view_model.cpp` 调用
  `zodiacal_releasing_from_chart` 生成 211 年周期树并按左闭右开求目标
  命中链与 12 个 L1 表；`app/src/shell.hpp` 的 `ShellViews` 末尾追加
  `zodiacal_releasing`；`app/src/main.cpp` 在初始视图与每次输入重建时
  构建该视图，并新增只读 LAP 状态 `state.zodiacal_releasing` 与
  `state.zodiacal_releasing_periods`；`app/tests/app_test.cpp` 增加桩盘
  测试；不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/shell.hpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域 API、星历、数据文件或依赖
- 承接：[ADR-0169](0169-western-zodiacal-releasing.md)、
  [ADR-0178](0178-western-zodiacal-releasing-deeper-levels.md)、
  [ADR-0179](0179-western-zodiacal-releasing-lot-start.md)、
  [ADR-0180](0180-western-zodiacal-releasing-peak-flags.md)、
  [ADR-0188](0188-western-zodiacal-releasing-grades-and-explicit-start.md) 与
  [ADR-0304](0304-western-zodiacal-releasing-trine-loosing-bond.md) 的
  黄道释放领域 API，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  第 14 域“黄道释放未接入盘面或 LAP”的现状；采用与
  [ADR-0322](0322-app-firdaria-view-lap-state.md)（法达）和
  [ADR-0323](0323-app-profection-view-lap-state.md)（小限）相同的目标
  时刻共享约定
- 决定：先做黄道释放的语义接入：用固定 211 年（一完整 L1 循环）调用
  `zodiacal_releasing_from_chart`，默认从福点起运，求目标时刻命中的
  L1..L4 链与 12 个 L1 表，接入应用视图与只读 LAP 状态；不改界面视觉、
  不新增页面或选项控件

## 背景

黄道释放领域 API 已有显式起运 L1..L4、LB（对宫/向三角宫位）、福点/
精神点自动起运与精神点同宫前移、峰值/角宫分级与任意黄经起运
（ADR-0169、ADR-0178、ADR-0179、ADR-0180、ADR-0188、ADR-0304），但
应用没有黄道释放视图或 LAP 状态。界面视觉细节需人工配合，本轮按“语义
接入”做法，为自动化核对与后续页面提供只读摘要；不改盘种、页面、布局
与绘制。

## 决定

1. `WesternZodiacalReleasingLevel` 保存一级周期的 `level`、`sign`、
   `ruler`、`start_jd_tdb`/`end_jd_tdb` 与 `is_loosing_of_the_bond`、
   `is_angular`、`is_peak`、`is_major`、`is_moderate`、`is_minor`；
   `WesternZodiacalReleasingViewModel` 保存 `natal_jd_tdb`、
   `target_jd_tdb`、`year_days`、`lot`、`start_sign`、`current`（目标
   命中链，从 L1 到最深命中层）与 `summary`/`periods` 文本。
   - `summary` 形如
     `目标 0.000 年 · 起运 福点 狮子 · L1 狮子 太阳 0.000–19.000 年（主峰） · L2 狮子 太阳 0.000–1.583 年（主峰）`
     （“年”为 `year_days` 天，默认 360 天；年龄和区间以本命起算并保留
     三位小数）；
   - 标记映射（每周期最多一个峰值标签，可另带 LB）：`is_major`→主峰，
     否则 `is_peak`→峰值，否则 `is_moderate`→中峰，否则 `is_minor`→
     次峰，否则 `is_angular`→角宫；`is_loosing_of_the_bond`→LB；
   - `periods` 为 12 个 L1 主周期（一完整 211 年循环），形如
     `狮子 太阳 0.000–19.000 年（主峰） · 处女 水星 19.000–39.000 年 · … · 巨蟹 月亮 186.000–211.000 年`。
2. `make_western_zodiacal_releasing_view_model` 调用
   `zodiacal_releasing_from_chart(chart, lot, 211.0, options)`；`lot` 默认
   `LotKind::Fortune`（可显式传精神点），`options` 默认 `max_level=2`、
   `year_days=360`、`loosing_bond=Opposite`（领域可传 3/4 或向三角宫位）。
   目标早于本命、目标 ≥211 年（周期末端）或目标不落在已释放周期内时
   返回带 `zodiacal releasing view` 上下文的错误；目标非有限、选项非法、
   缺日月/上升/地球定向/地点等由领域返回的错误同样带该上下文。不调用
   星历 provider、不修改 `Chart`、既有视图字段、盘种或界面。
3. `app/src/main.cpp`：
   - 初始构建时用星盘时刻（目标未设，目标年龄 0）构建黄道释放视图；
   - 每次 `input.apply` 重建时使用共享目标时刻 `target_time`（留空取
     星盘时刻）；目标越界、早于本命或计算失败时打印 stderr 并置空该
     视图，不影响其他视图与既有状态；
   - `ShellViews::zodiacal_releasing` 保存当前视图指针（末尾追加，
     默认空）。
4. LAP 新增只读状态：
   - `state.zodiacal_releasing`：`summary` 文本；
   - `state.zodiacal_releasing_periods`：`periods` 文本（12 个 L1）。
   视图不可用时两者为空。应用不新增黄道释放页面、盘种、菜单项或选项
   控件；`lot`、`max_level`、`loosing_bond` 等选项不通过界面暴露（领域
   API 仍可直接调用）。初始与留空目标取星盘时刻（年龄 0），与法达/
   小限的共享目标约定一致。

## 验证

- `app/tests/app_test.cpp`（桩 provider）：
  - 出生目标（`target = natal`）：视图 `current` 与
    `zodiacal_releasing_from_chart` 的周期树独立遍历结果逐层一致
    （level/星座/统治者/起止 TDB/LB/角宫/峰值字段），`summary` 与按
    领域结果独立拼装的预期一致，`periods` 的 12 个 L1 逐项独立拼装
    一致，`year_days`/起运星座/`lot` 回显正确；
  - 1 年目标：当前链与独立遍历一致，`summary` 含 `目标 1.000 年`、
    `L1`、`L2`；
  - 210 年目标仍在跨度内且当前链非空；211 年目标、早于本命目标与非
    有限目标返回错误；
  - `LotKind::Spirit` 与默认福点起运分别与领域 `from_chart` 一致；
  - `options.max_level = 3` 时当前链达到 L3 且 `summary` 含 `L3`；
  - 非法 `max_level = 5` 与太阳黄经非有限（缺福点前提）返回错误。
- 真实 LAP 读取（`qizheng_app`）：初始
  `state.zodiacal_releasing` 为
  `目标 0.000 年 · 起运 福点 狮子 · L1 狮子 太阳 0.000–19.000 年（主峰） · L2 狮子 太阳 0.000–1.583 年（主峰）`，
  `state.zodiacal_releasing_periods` 为 12 个 L1（狮子 太阳 0–19 年（主峰）
  … 巨蟹 月亮 186–211 年）。注入共享目标时刻
  `2027-06-01T12:00:00` 并应用后，`state.zodiacal_releasing` 更新为
  `目标 1.549 年 · 起运 福点 狮子 · L1 狮子 太阳 0.000–19.000 年（主峰） · L2 狮子 太阳 0.000–1.583 年（主峰）`，
  `state.zodiacal_releasing_periods` 不变。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可通过 LAP 读取目标时刻的当前黄道释放 L1..L2 链与 12 个 L1
  主周期表；初始状态对应星盘时刻（目标年龄 0）。每次输入重建多调用
  一次 `zodiacal_releasing_from_chart`（span 211 年、默认两层），只在
  视图重建时发生，不进入每帧绘制。
- 固定 211 年跨度意味着目标时刻须在本命后 211 年内，否则该视图为空
  （不改变其他状态）。页面、盘种、视觉与截图不变；后续黄道释放页面
  可复用 `WesternZodiacalReleasingViewModel`。

## 来源与边界

- 黄道释放规则、LB、峰值与起运沿用 ADR-0169、ADR-0178、ADR-0179、
  ADR-0180、ADR-0188 与 ADR-0304；
- 本轮不新增领域算法、星历、数据或第三方资源；文本格式由本仓库约定，
  不改既有 LAP 对象与界面。
