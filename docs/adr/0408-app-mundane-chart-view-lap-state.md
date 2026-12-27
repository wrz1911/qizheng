# ADR-0408：应用独立天象单盘（mundane chart）视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `make_western_mundane_chart_view_model(provider, base_request, target)`
  声明；`app/src/western_view_model.cpp` 以目标时刻（为空取星盘时刻）与
  本命地点/选项构造 `ChartRequest`，调用 `make_western_view_model` 得到
  该时刻/地点的独立单盘，并设 `title` 为 `天象单盘`、`subtitle` 为
  `天象单盘 · <宫制>`；`app/src/shell.hpp` 的 `ShellViews` 追加
  `western_mundane_chart`；`app/src/main.cpp` 新增
  `build_mundane_chart_view` lambda 与 `western_mundane_chart_view`，在
  初始与每次输入重建后以共享目标时刻填充，并新增只读 LAP 状态
  `state.mundane_chart`、`state.mundane_chart_bodies` 与
  `state.mundane_chart_aspects`；不改变页面、盘种、菜单、布局、绘制或
  截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/shell.hpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域 API、星历、数据文件或依赖
- 承接：既有 `western::build_chart` 与
  `make_western_view_model(provider, request)` 的单盘构造、
  `WesternTargetMoment` 共享目标时刻机制与流年视图（`make_western_view_model`
  的流年分支不改变）、[第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  第 2 域“天象/当前盘”的现状（无独立天象单盘；可用本命页手工填当前时刻，
  缺专用盘种）

## 背景

缺口第 2 域“天象/当前盘”没有独立天象单盘：应用可用本命页手工填当前时刻
得到一张单盘，但没有专用的“任意时刻/地点独立单盘”语义视图与 LAP 状态。
领域已有 `build_chart` 与单盘视图构造，本轮不新增领域 API，新增由本命
请求（地点/选项）与可选共享目标时刻构建独立单盘的语义视图与只读 LAP
状态；不增加盘种菜单项、页面或视觉变化。

## 决定

- 新增 `make_western_mundane_chart_view_model(provider, base_request,
  target)`，返回 `WesternViewModel`：`target` 为空时取星盘时刻
  （`base_request.jd_tdb/jd_ut1/jd_tt`）；非空时必须三项有限，使用目标
  TDB/UT1/TT；以该时刻、`base_request.location` 与
  `base_request.options` 构造 `ChartRequest` 并调用
  `make_western_view_model`。视图为该时刻/地点的独立单盘（十曜、宫头、
  上升/中天、星体间相位；无本命内圈、无跨盘相位、无返照/推运）；`title`
  为 `天象单盘`、`subtitle` 为 `天象单盘 · <宫制>`，
  `location_subtitle`/`footer` 沿用单盘字段；非有限目标或排盘失败返回带
  `mundane chart view: ` 前缀的错误；不调用新领域路径、不修改 `Chart`、
  既有视图、盘种或页面。
- `ShellViews` 追加
  `const WesternViewModel* western_mundane_chart = nullptr`；
  `app/src/main.cpp` 新增 `build_mundane_chart_view` lambda；初始以
  `std::nullopt`（星盘时刻）、每次输入重建后以共享 `next_target_moment`
  重建视图（与流年/推运/三限共用目标时刻）；`result->footer` 前加
  `footer_prefix`。
- LAP 新增只读 `state.mundane_chart`（`天象单盘 · <宫制> · UT1 <民用时>
  · <地点>`）、`state.mundane_chart_bodies`（十曜 `星体名 星座度数 宫位`，
  以 ` · ` 连接）与 `state.mundane_chart_aspects`（盘内相位文本，以
  ` · ` 连接）。不改变页面、盘种、布局、绘制或截图；不含盘种菜单项、
  天象搜索、页面或其他天象/返照视图。

## 验证

- `app/tests/app_test.cpp` 核对空目标的
  `make_western_mundane_chart_view_model(provider, western_request,
  std::nullopt)`：`title`/`subtitle`、`chart.request.jd_tdb` 与星盘时刻
  一致、地点/上升/太阳星座度数/相位文本与 `make_western_view_model` 的
  本命单盘一致；以 `kJd + 40` 的显式目标与直接
  `make_western_view_model` 对照（时刻、十曜黄经、上升、相位条数一致）；
  目标 TDB 为 NaN 返回错误；`ctest -R 'qizheng.app$'` 通过约 8.16 秒。
- 真实 LAP（默认测试盘本命 UT1 2025-11-21 00:00:00、地点 0°/0°）：初始
  `state.mundane_chart` 为 `天象单盘 · Placidus · UT1 2025-11-21
  00:00:00 · 北纬 0.0000° · 东经 0.0000°`，
  `state.mundane_chart_bodies` 首条 `太阳 天蝎 28°55′ 3宫`，
  `state.mundane_chart_aspects` 首条 `日月 合相 7.8°/7.8°`；通过“时间/
  地点”面板把共享目标时刻改为 UTC 2027-06-01 12:00:00 后，
  `state.mundane_chart` 更新为 `天象单盘 · Placidus · UT1 2027-06-01
  12:00:00 · 北纬 0.0000° · 东经 0.0000°`，十曜首条 `太阳 双子 10°47′
  9宫`，相位首条 `日火 刑相 86.6°/3.4°`；启动到读取约 7.91 秒（重跑
  8.10 秒）。
- 页面、盘种、视觉与截图不变；仍是本命/流年等既有页面，不新增页面或
  盘种菜单项。

## 来源与边界

- 单盘构造、选项与时刻字段沿用既有 `make_western_view_model` 与
  `ChartRequest`；
- 应用视图与 LAP 语义状态做法沿用
  [ADR-0397](0397-app-folded-dial-view-lap-state.md) 等只读语义接入轮次；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
