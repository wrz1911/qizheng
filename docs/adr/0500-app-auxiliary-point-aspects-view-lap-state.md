# ADR-0500：应用四辅助点相位语义视图及只读 LAP 状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternAuxiliaryPointAspectViewModel`（`summary`/`aspects`/
  `aspects_text`）与
  `make_western_auxiliary_point_aspect_view_model(chart, orbs = {})`；
  `WesternViewModel` 追加可选 `auxiliary_point_aspects`；
  `app/src/western_view_model.cpp` 实现；`app/src/main.cpp` 在本命视图初始
  与每次重建后以默认 `AspectOrbs` 调用并写入该字段（失败打印
  `辅助点相位视图失败` 并留空），新增只读 LAP
  `state.auxiliary_point_aspects` 与
  `state.auxiliary_point_aspects_list`；`app/tests/app_test.cpp` 与真实
  LAP 验证；不改既有视图与状态、页面、盘种、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域算法、星历、数据文件、依赖或页面
- 承接：[ADR-0499](0499-western-auxiliary-point-aspects.md) 的
  `auxiliary_point_aspects`，以及
  [ADR-0498](0498-app-hermetic-lot-aspects-view-lap-state.md) 的静态相位
  应用视图/只读 LAP 模式

## 背景

ADR-0499 已在 `qizheng` 核心提供 `auxiliary_point_aspects`（十曜与四辅助点
14 个 `AspectPatternAuxiliaryPointMember` 锚点的黄经相位），但应用与 LAP
没有对应语义视图。本轮按既有静态相位视图模式接入，仅暴露只读 LAP 状态，
不改变页面或视觉，也不改动交互式流年搜索面板。

## 决定

1. 新增 `WesternAuxiliaryPointAspectViewModel`（`summary`、`aspects`、
   `aspects_text`）与
   `make_western_auxiliary_point_aspect_view_model(chart, orbs = {})`；
   `WesternViewModel` 追加可选 `auxiliary_point_aspects`。
2. 视图以默认 `AspectOrbs`（五主相位，容许度可逐项覆盖，次相位字段
   显式启用）调用 `auxiliary_point_aspects(chart, orbs)`，每条行为
   `<第一锚点中文名> <相位中文名> <第二锚点中文名> 分离 X.XXX° 容许
   Y.YYY°`（十曜按 `kBodyOrder` 中文名、四辅助点按
   `auxiliary_point_name`）；`summary` 为 `十曜与四辅助点 · N 条黄经
   相位`；`aspects_text` 以 ` · ` 连接；失败返回带
   `auxiliary point aspect view` 上下文的错误。不调用星历、不修改
   `Chart`、不改变既有视图与页面；不含上升/中天、十二宫头、月球虚点、
   七赫尔墨斯点、恒星、中点、入相/出相。
3. 主程序在本命视图初始构建与每次重建后以默认 `AspectOrbs` 调用视图并
   写入 `WesternViewModel::auxiliary_point_aspects`（失败打印 `辅助点相位
   视图失败` 并留空）；其他盘种或失败时为空。
4. LAP 新增只读 `state.auxiliary_point_aspects`（摘要）与
   `state.auxiliary_point_aspects_list`（以 ` · ` 连接的事件行）；不改变
   页面、盘种、布局、绘制、截图或交互式流年搜索面板。
5. 测试以测试本命盘独立调用 `auxiliary_point_aspects` 拼装期望并与视图
   核对；启用半六合后与领域一致；负容许度、NaN GAST、交角 0、纬度 91 与
   NaN 宫头返回错误；真实 LAP 读取摘要与列表。

## 边界

不调用 `build_chart` 或生成 `Chart`；不含入相/出相或按容许度筛选；
`auxiliary_point_aspects` 的前提错误原样带视图上下文传播。不新增星历、
数据、依赖、页面或领域 API。

## 验证

- `app/tests/app_test.cpp`：测试本命盘独立调用 `auxiliary_point_aspects`，
  按十曜中文名、`auxiliary_point_name`、相位中文名与三位小数拼装期望，
  核对 `aspects`/`aspects_text`/`summary`；启用 `semi_sextile_deg = 8.0`
  后与领域一致并出现半六合；负容许度、NaN GAST、交角 0、纬度 91 与 NaN
  宫头返回错误；`qizheng.app` 8.47 秒通过。
- 真实 LAP：启动 8.96 秒，`state.auxiliary_point_aspects` 为
  `十曜与四辅助点 · 47 条黄经相位`，`state.auxiliary_point_aspects_list`
  为 1578 字符（首条 `太阳 合相 月亮 分离 7.779° 容许 7.779°`）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
