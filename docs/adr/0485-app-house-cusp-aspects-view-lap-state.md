# ADR-0485：应用宫头参与黄经相位语义视图及只读 LAP 状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternHouseCuspAspectViewModel`（`summary`/`aspects`/`aspects_text`）与
  `make_western_house_cusp_aspect_view_model(chart, orbs = {})`；
  `WesternViewModel` 追加可选 `house_cusp_aspects`；
  `app/src/western_view_model.cpp` 实现；`app/src/main.cpp` 在本命视图初始
  与每次重建后构建并写入该字段（失败打印 `宫头参与相位视图失败` 并留空），
  新增只读 LAP `state.house_cusp_aspects` 与
  `state.house_cusp_aspects_list`；`app/tests/app_test.cpp` 与真实 LAP
  验证；不改既有相位/格局视图与状态、页面、盘种、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、
  `README.md`、`AGENTS.md`；不新增领域算法、星历、数据文件、依赖或页面
- 承接：[ADR-0484](0484-western-house-cusp-aspects.md) 的宫头参与黄经相位
  领域 API，以及 [ADR-0483](0483-app-chart-point-aspects-view-lap-state.md)
  的相位应用视图/只读 LAP 模式

## 背景

ADR-0484 已在 `qizheng` 核心提供 `house_cusp_aspects(chart, orbs = {})`（十曜
与十二宫头 22 个 `AspectPatternHouseMember` 锚点的全部黄经相位），但应用
与 LAP 没有对应语义视图。本轮按既有相位视图模式接入，仅暴露只读 LAP
状态，不改变页面或视觉。

## 决定

1. 新增 `WesternHouseCuspAspectViewModel`（`summary`、`aspects`、
   `aspects_text`）与
   `make_western_house_cusp_aspect_view_model(chart, orbs = {})`；
   `WesternViewModel` 追加可选 `house_cusp_aspects`。
2. 视图以默认 `AspectOrbs`（五主相位，容许度可逐项覆盖，次相位字段显式
   启用）调用 `house_cusp_aspects`；每条按
   `太阳 合相 第1宫头 分离 123.456° 容许 45.678°` 拼接（十曜按
   `kBodyOrder` 中文名、宫头按 `第N宫头`、相位中文名、实际角距与容许度
   三位小数）；`summary` 为 `十曜与十二宫头 · N 条黄经相位`；
   `aspects_text` 以 ` · ` 连接；计算失败时返回带
   `house cusp aspect view` 上下文的错误。
3. 主程序在本命视图初始构建与每次重建后写入该字段；失败打印
   `宫头参与相位视图失败` 并留空；其他盘种为空。
4. LAP 新增只读 `state.house_cusp_aspects`（摘要）与
   `state.house_cusp_aspects_list`（列表，以 ` · ` 连接）；既有状态不变。
5. 不改变页面、盘种、布局、绘制或截图；不新增领域算法、星历、依赖或
   页面；不含 `Chart::angles` 的上升/中天、恒星、月球虚点、中点、
   七赫尔墨斯点、入相/出相或页面。

## 验证

- `app/tests/app_test.cpp` 以测试本命盘独立调用 `house_cusp_aspects`，
  按星体中文名/`第N宫头`、相位中文名与三位小数拼装期望，核对 `aspects`、
  `aspects_text` 与 `summary`；启用半六合后与领域一致；负容许度选项返回
  错误。
- 真实 LAP 默认启动 8.49 秒，`state.house_cusp_aspects` 为
  `十曜与十二宫头 · 119 条黄经相位`，列表 4198 字符（首条 `太阳 合相 月亮
  分离 7.779° 容许 7.779°`，含第 1..12 宫头条目）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
