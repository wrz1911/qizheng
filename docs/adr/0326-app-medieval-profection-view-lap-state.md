# ADR-0326：应用中世纪连续度数小限视图与 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternMedievalProfectionViewModel` 与
  `make_western_medieval_profection_view_model(chart, target_jd_tdb,
  options)`；`app/src/western_view_model.cpp` 调用
  `medieval_profection_at` 生成摘要；`app/src/shell.hpp` 的 `ShellViews`
  末尾追加 `medieval_profection`；`app/src/main.cpp` 在初始视图与每次
  输入重建时构建该视图，并新增只读 LAP 状态 `state.medieval_profection`；
  `app/tests/app_test.cpp` 增加桩盘测试；不改变页面、盘种、菜单、布局、
  绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/shell.hpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域 API、星历、数据文件或依赖
- 承接：[ADR-0198](0198-western-medieval-profections.md) 的中世纪连续
  度数小限领域 API 与 [ADR-0323](0323-app-profection-view-lap-state.md)
  的整宫小限应用视图，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  第 16 域“中世纪小限未接入盘面或 LAP”的现状
- 决定：按与法达/整宫小限/黄道释放/希腊十年应用视图相同的“语义接入”
  做法，新增中世纪连续度数小限的应用视图与只读 LAP 状态；目标时刻复用
  共享的流年/推运/太阳弧目标，留空取星盘时刻（年龄 0）；不改界面视觉、
  不新增页面或选项控件

## 背景

中世纪小限领域 API 已有每年 30° 连续推进、可选起点/年长/方向与按完成
整年处整宫星座的年主（ADR-0198），另有精确推进相位搜索、整盘旋转点
列表、上升/中天、福点/精神点与七赫尔墨斯点精确相位搜索（ADR-0238、
ADR-0239、ADR-0240、ADR-0243、ADR-0244）。但应用没有中世纪小限视图或
LAP 状态；整宫小限应用视图（ADR-0323）与其是不同体系。界面视觉细节需
人工配合，本轮只做中世纪小限主结果的语义接入，为自动化核对与后续页面
提供只读摘要；不改盘种、页面、布局与绘制。

## 决定

1. `WesternMedievalProfectionViewModel` 保存：`natal_jd_tdb`、
   `target_jd_tdb`、`year_days`、`age_years`、`completed_years`、
   `origin_longitude_deg`、`origin_zodiac`、`converse`、`shift_deg`、
   `progressed_longitude_deg`、`progressed_zodiac`、`year_sign`、
   `year_ruler` 与 `summary` 文本。
   - `summary` 形如
     `目标 0.000 岁 · 推进 狮子 28°04′（0.000°） · 年主 狮子 太阳`
     （推进星座度数文本取自 `sign_degree_text`，括号内为累计位移
     `30 × age_years`，三位小数、逆行（`Converse`）为负；年主为完成整年
     处整宫星座及其传统守护星，名称取自 `zodiac_sign_name` 与
     `profection_ruler_name`）；
2. `make_western_medieval_profection_view_model` 调用
   `medieval_profection_at(chart, target_jd_tdb, options)`；`options`
   默认 365.2422 天/年、从本命上升完整度数起、顺行（领域可传显式起点、
   其他年长或 `Converse`）。目标早于本命、选项非法、缺少有限上升且无
   显式起点或年龄过大时返回带 `medieval profection view` 上下文的错误。
   不调用星历 provider、不修改 `Chart`、既有视图字段、盘种或界面；与
   整宫小限视图（`WesternProfectionViewModel`、`state.profection` 等）
   是不同体系，不混算。
3. `app/src/main.cpp`：
   - 初始构建时用星盘时刻（目标未设，年龄 0）构建该视图；
   - 每次 `input.apply` 重建时使用共享目标时刻 `target_time`（留空取
     星盘时刻）；目标早于本命或计算失败时打印 stderr 并置空该视图，
     不影响其他视图与既有状态；
   - `ShellViews::medieval_profection` 保存当前视图指针（末尾追加，
     默认空）。
4. LAP 新增只读状态 `state.medieval_profection`（`summary` 文本）；
   视图不可用时为空。应用不新增中世纪小限页面、盘种、菜单项或选项控件；
   显式起点、`Converse`、其他年长不通过界面暴露（领域 API 仍可直接
   调用）。初始与留空目标取星盘时刻（目标年龄 0），与法达/整宫小限/
   黄道释放/希腊十年的共享目标约定一致。

## 验证

- `app/tests/app_test.cpp`（桩 provider）：
  - 出生目标（`target = natal`）：视图字段与 `medieval_profection_at`
    逐项一致，`summary` 与按领域结果独立拼装的预期一致（`目标 0.000 岁`
    / `推进 …（0.000°）` / `年主 …`）；
  - 1 年目标：`completed_years=1`、位移 30°、推进黄经/星座与年主同领域，
    摘要含 `（30.000°）`；2.5 年目标位移 75°；30 年目标位移 900°；
  - `Converse`：位移 −30°、年主按逆行整宫星座，摘要含 `（-30.000°）`；
  - 显式起点 `origin_longitude_deg = 100`：字段与摘要同领域；
  - 目标早于本命、非有限目标、`year_days = 0` 与缺有限上升（且无显式
    起点）返回错误。
- 真实 LAP 读取（`qizheng_app`）：初始
  `state.medieval_profection` 为
  `目标 0.000 岁 · 推进 狮子 28°04′（0.000°） · 年主 狮子 太阳`；注入
  共享目标时刻 `2027-06-01T12:00:00` 并应用后更新为
  `目标 1.526 岁 · 推进 天秤 13°52′（45.792°） · 年主 处女 水星`。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可通过 LAP 读取目标时刻的连续度数推进黄经/星座、累计位移与年主；
  初始状态对应星盘时刻（目标年龄 0）。每次输入重建多调用一次
  `medieval_profection_at`，只在视图重建时发生，不进入每帧绘制。
- 页面、盘种、视觉与截图不变；后续中世纪小限页面可复用
  `WesternMedievalProfectionViewModel`，并可另接相位搜索/旋转点等既有
  领域 API。

## 来源与边界

- 中世纪连续度数小限规则沿用 ADR-0198；
- 本轮不新增领域算法、星历、数据或第三方资源；文本格式由本仓库约定，
  不改既有 LAP 对象与界面。
