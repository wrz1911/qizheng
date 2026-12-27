# ADR-0323：应用小限视图模型与 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternProfectionViewModel` 与
  `make_western_profection_view_model(chart, target_jd_tdb, options)`；
  `app/src/western_view_model.cpp` 调用 `profection_at` 生成目标时刻
  年度/月度/日度/时度小限摘要与 12 年表；`app/src/shell.hpp` 的
  `ShellViews` 末尾追加 `profection`；`app/src/main.cpp` 在初始视图与
  每次输入重建时构建该视图，并新增只读 LAP 状态 `state.profection` 与
  `state.profection_years`；`app/tests/app_test.cpp` 增加桩盘测试；
  不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/shell.hpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域 API、星历、数据文件或依赖
- 承接：[ADR-0162](0162-western-profections.md)、
  [ADR-0168](0168-western-profections-daily.md)、
  [ADR-0205](0205-western-profections-thirteen-divisions.md)、
  [ADR-0302](0302-western-hourly-profections.md) 的小限领域 API，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 12 域“小限未接入盘面
  或 LAP”的现状
- 决定：按与法达应用视图（[ADR-0322](0322-app-firdaria-view-lap-state.md)）
  对称的做法，先做小限的语义接入：以默认 `ProfectionOptions`
  （十二等分、顺行、365.2422 天/年）求目标时刻的年度/月度/日度/时度
  小限与 12 年表，接入应用视图与只读 LAP 状态；目标时刻复用共享的
  流年/推运/太阳弧目标，留空取星盘时刻（年龄 0）；不改界面视觉、不新增
  页面或小限选项控件

## 背景

小限领域 API 已有年度/月度/日度/时度十二/十三等分、可选起点、顺/逆
计数、太阳返照年与太阳 30° 月、固定月长/日长与中世纪连续度数等入口
（ADR-0162、ADR-0168、ADR-0205、ADR-0302、ADR-0209、ADR-0308、
ADR-0278、ADR-0282、ADR-0198），但应用没有小限视图或 LAP 状态。界面
视觉细节需人工配合，本轮只做语义接入，为自动化核对与后续页面提供只读
摘要；不改盘种、页面、布局与绘制。

## 决定

1. `WesternProfectionViewModel` 保存：`natal_jd_tdb`、`target_jd_tdb`、
   `age_years`、`year_days`、`completed_years`、`month_index`、
   `day_index`、`hour_index`、`origin_sign`、`year`/`month`/`day`/
   `hour`（`ProfectionPeriod`）、`converse`、`thirteen_division`、
   `summary` 与 `years` 文本。
   - `summary` 形如
     `目标 0.000 岁 · 年度 第1宫 狮子 太阳 · 月度 第1宫 狮子 太阳 · 日度 第1宫 狮子 太阳 · 时度 第1宫 狮子 太阳`
     （目标年龄三位小数；每层“第N宫 星座 守护星”，星座与守护星名称取自
     领域的 `zodiac_sign_name` 与 `profection_ruler_name`）；
   - `years` 为 12 个年度小限的摘要，形如
     `第1年 第1宫 狮子 太阳 0.000–1.000 岁 · … · 第12年 第12宫 巨蟹 月亮 11.000–12.000 岁`
     （每年取该年中点 `natal + (i + 0.5) × year_days` 调用
     `profection_at`，按返回的年度小限宫序/星座/守护星拼装）。
2. `make_western_profection_view_model` 调用
   `profection_at(chart, target_jd_tdb, options)`；目标早于本命、选项
   非法（如 `year_days <= 0`）、缺少有限上升/显式起点等由领域返回错误，
   带 `profection view` 上下文。不调用星历 provider、不修改 `Chart`、
   既有视图字段、盘种或界面；与七政小限（`state.flow_small_limit` 等）
   是不同体系，不混算。
3. `app/src/main.cpp`：
   - 初始构建时用星盘时刻（目标未设，年龄 0）构建小限视图；
   - 每次 `input.apply` 重建时使用共享目标时刻 `target_time`（留空取
     星盘时刻）；目标早于本命或计算失败时打印 stderr 并置空该视图，
     不影响其他视图与既有状态；
   - `ShellViews::profection` 保存当前视图指针（末尾追加，默认空）。
4. LAP 新增只读状态：
   - `state.profection`：`summary` 文本；
   - `state.profection_years`：`years` 文本（12 年表）。
   视图不可用时两者为空。应用不新增小限页面、盘种、菜单项或选项控件；
   十三等分/Converse 等选项不通过界面暴露（领域 API 仍可直接调用）。

## 验证

- `app/tests/app_test.cpp`（桩 provider）：
  - 出生时刻（目标 = 本命时刻）：`completed_years=0`、四层均为第 1 宫
    且 `year` 的星座/守护星与 `profection_at` 一致，`summary` 与按领域
    结果独立拼装的预期完全一致；`years` 的 12 项逐项与每年中点
    `profection_at` 独立拼装一致；
  - 目标 1 年：`completed_years=1`、年度第 2 宫、年度星座/守护星同领域，
    摘要含 `年度 第2宫 …`；
  - 目标 12 年回到第 1 宫、目标 13 年为第 2 宫（周期核对）；
  - `ThirteenEqual` + `Converse` 选项：视图的 `thirteen_division`/
    `converse` 标记与领域结果一致，月/日/时序号与四层星座同领域一致；
  - 目标早于本命、`year_days=0`、非有限上升返回错误。
- 真实 LAP 读取（`qizheng_app`）：初始
  `state.profection` 为
  `目标 0.000 岁 · 年度 第1宫 狮子 太阳 · 月度 第1宫 狮子 太阳 · 日度 第1宫 狮子 太阳 · 时度 第1宫 狮子 太阳`，
  `state.profection_years` 为 12 个年度（第 1 年 狮子 太阳 0–1 岁 …
  第 12 年 巨蟹 月亮 11–12 岁）。注入共享目标时刻
  `2027-06-01T12:00:00` 并应用后，`state.profection` 更新为
  `目标 1.526 岁 · 年度 第2宫 处女 水星 · 月度 第8宫 双鱼 木星 · 日度 第11宫 双子 水星 · 时度 第8宫 双鱼 木星`，
  `state.profection_years` 不变。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可通过 LAP 读取目标时刻的年度/月度/日度/时度小限与 12 年表；
  初始状态对应星盘时刻（年龄 0）。每次输入重建多调用 13 次
  `profection_at`（目标一次 + 12 年表各一次），只在视图重建时发生，
  不进入每帧绘制。
- 页面、盘种、视觉与截图不变；后续小限页面可复用
  `WesternProfectionViewModel`。

## 来源与边界

- 小限规则与层级沿用 ADR-0162、ADR-0168、ADR-0205 与 ADR-0302；
- 本轮不新增领域算法、星历、数据或第三方资源；文本格式由本仓库约定，
  不改既有 LAP 对象与界面。
