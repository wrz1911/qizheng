# ADR-0496：应用月球虚点相位语义视图及只读 LAP 状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternLunarPointAspectViewModel`（`summary`/`aspects`/`aspects_text`）
  与 `make_western_lunar_point_aspect_view_model(provider, chart,
  node_model, orbs = {})`；`WesternViewModel` 追加可选
  `lunar_point_aspects`；`app/src/western_view_model.cpp` 实现；
  `app/src/main.cpp` 在本命视图初始与每次重建后以 provider、本命 chart、
  `NodeModel::TrueNode` 与默认 `AspectOrbs` 调用并写入该字段（失败打印
  `月球虚点相位视图失败` 并留空），新增只读 LAP
  `state.lunar_point_aspects` 与 `state.lunar_point_aspects_list`；
  `app/tests/app_test.cpp` 与真实 LAP 验证；不改既有视图与状态、页面、
  盘种、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域算法、星历、数据文件、依赖或页面
- 承接：[ADR-0495](0495-western-lunar-point-aspects.md) 的
  `lunar_point_aspects`，以及
  [ADR-0485](0485-app-house-cusp-aspects-view-lap-state.md) 的静态相位应用
  视图/只读 LAP 模式

## 背景

ADR-0495 已在 `qizheng` 核心提供 `lunar_point_aspects`（十曜与六月球虚点
16 个 `AspectPatternMember` 锚点的黄经相位），但应用与 LAP 没有对应语义
视图。本轮按既有静态相位视图模式接入，仅暴露只读 LAP 状态，不改变页面
或视觉，也不改动交互式流年搜索面板。

## 决定

1. 新增 `WesternLunarPointAspectViewModel`（`summary`、`aspects`、
   `aspects_text`）与
   `make_western_lunar_point_aspect_view_model(provider, chart, node_model,
   orbs = {})`；`WesternViewModel` 追加可选 `lunar_point_aspects`。
2. 视图以默认 `AspectOrbs`（五主相位，容许度可逐项覆盖，次相位字段
   显式启用）与 `node_model` 调用 `lunar_point_aspects`，每条行为
   `<第一锚点中文名> <相位中文名> <第二锚点中文名> 分离 X.XXX° 容许
   Y.YYY°`（十曜按 `kBodyOrder` 中文名、虚点按 `lunar_point_name`）；
   `summary` 为 `十曜与六月球虚点 · 真交点 · N 条黄经相位`（平交点时为
   `平交点`）；`aspects_text` 以 ` · ` 连接；失败返回带
   `lunar point aspect view` 上下文的错误。不修改 `Chart`、不改变既有
   视图与页面；不含上升/中天、十二宫头、恒星、中点、七赫尔墨斯点、入相/
   出相。
3. 主程序在本命视图初始构建与每次重建后以 provider、本命 chart、
   `NodeModel::TrueNode` 与默认 `AspectOrbs` 调用视图并写入
   `WesternViewModel::lunar_point_aspects`（失败打印 `月球虚点相位视图
   失败` 并留空）；其他盘种或失败时为空。
4. LAP 新增只读 `state.lunar_point_aspects`（摘要）与
   `state.lunar_point_aspects_list`（以 ` · ` 连接的事件行）；不改变
   页面、盘种、布局、绘制、截图或交互式流年搜索面板。
5. 测试以测试本命盘、provider 与 `NodeModel::TrueNode` 独立调用
   `lunar_point_aspects` 拼装期望并与视图核对；启用半六合后与领域一致；
   负容许度、非法 `NodeModel`、NaN 十曜与 NaN 宫头返回错误；真实 LAP
   读取摘要与列表。

## 边界

不调用 `build_chart` 或生成 `Chart`；视图调用 `lunar_point_aspects` 时会
调用 provider；不含入相/出相或按容许度筛选。不新增星历、数据、依赖、
页面或领域 API。

## 验证

- `app/tests/app_test.cpp`：测试本命盘、provider 与
  `NodeModel::TrueNode` 独立调用 `lunar_point_aspects`，按十曜中文名、
  `lunar_point_name`、相位中文名与三位小数拼装期望，核对 `aspects`/
  `aspects_text`/`summary`；启用 `semi_sextile_deg = 8.0` 后与领域一致并
  出现半六合；负容许度、非法 `NodeModel`、NaN 十曜与 NaN 宫头返回错误；
  `qizheng.app` 8.47 秒通过。
- 真实 LAP：启动 8.55 秒，`state.lunar_point_aspects` 为
  `十曜与六月球虚点 · 真交点 · 65 条黄经相位`，
  `state.lunar_point_aspects_list` 为 2199 字符（首条 `太阳 合相 月亮
  分离 7.779° 容许 7.779°`）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
