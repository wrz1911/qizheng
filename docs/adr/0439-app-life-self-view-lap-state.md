# ADR-0439：应用命宫/身宫宫度摘要语义视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/view_model.hpp` 的
  `ChartViewModel` 追加 `life_self_summary`、`life_self_lines`（2 条）与
  `life_self_text`；`app/src/view_model.cpp` 的 `make_chart_view_model`
  调用 `life_self_summary(chart)` 填充三字段（失败留空，不影响排盘）；
  `app/src/main.cpp` 新增只读 LAP `state.life_self` 与
  `state.life_self_list`；不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/view_model.hpp`、`app/src/view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域算法、星历、数据文件或依赖
- 承接：[ADR-0195](../adr/0195-qizheng-life-self-summary.md) 的
  `life_self_summary`、`PalaceDegree` 与 `LifeSelfSummary`，以及
  [ADR-0349](0349-app-auxiliary-point-view-lap-state.md) 等应用语义视图
  与只读 LAP 模式

## 背景

七政领域已有 `life_self_summary(chart)`（ADR-0195）：汇总命宫与身宫的
宫支、宫支阴阳、宫主（命主/身主）、命度/身度与度主。应用页面此前只
分别显示「命宫 申」「身度 房日 4.74 古度」等零散文本，没有把宫主、
度主与宫支阴阳汇总为只读语义视图与 LAP 状态。缺口文档第 4 节也记
“命主/身主/阴阳”与“命/身度、宿度、宫度”未接入。

## 决定

1. `ChartViewModel` 追加三个字段：
   - `life_self_summary`：`命宫 宫支 · 宫主 X · 度主 Y · 身宫 宫支 ·
     宫主 X · 度主 Y`，如 `命宫 申 · 宫主 水 · 度主 水 · 身宫 卯 ·
     宫主 火 · 度主 日`；
   - `life_self_lines`（`std::array<std::string, 2>`）：命宫、身宫两条
     完整文本，每条 `命宫/身宫 宫支 阴阳 宫主 X 度主 Y 宿度 古度`，如
     `命宫 申 阳 宫主 水 度主 水 参水 1.86 古度`、`身宫 卯 阴 宫主 火
     度主 日 房日 4.74 古度`；
   - `life_self_text`：两条 `life_self_lines` 以 ` · ` 连接。
2. `make_chart_view_model` 在 `build_chart` 后调用 `life_self_summary`，
   成功时按领域结果填充；查表失败（缺宫主/度主）时三字段留空，不使
   排盘失败，也不影响既有页面文本（`life_palace`、`life_degree`、
   `self_palace`、`self_degree`）与其他视图字段。
3. `main.cpp` 的只读 LAP 新增 `state.life_self`（摘要）与
   `state.life_self_list`（两条完整文本，以 ` · ` 连接）；七政视图不可用
   或计算失败时为空；既有状态、页面、盘种、布局、绘制和截图不变。
4. 不新增领域 API、不修改 `life_self_summary` 或 `Chart`；只做视图文本
   格式化（宫支、阴阳、宫主/度主名称、宿名与度主名、古度两位小数）。

## 验证

- `app_test`：对七政示例视图独立调用 `life_self_summary(view->chart)`，
  独立拼装命宫/身宫两条完整文本与摘要，逐字段核对 `life_self_lines`、
  `life_self_text` 与 `life_self_summary`；专项 `qizheng.app` 通过。
- 真实 LAP（启动 7.90 秒）读取 `state.life_self` 为
  `命宫 申 · 宫主 水 · 度主 水 · 身宫 卯 · 宫主 火 · 度主 日`，
  `state.life_self_list` 为
  `命宫 申 阳 宫主 水 度主 水 参水 1.86 古度 · 身宫 卯 阴 宫主 火 度主 日 房日 4.74 古度`。
- 验证结果：三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接
  0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 七政视图模型新增命宫/身宫汇总文本与只读 LAP 两个状态；页面显示与
  既有字段不变，图形展示留待人工配合。
- `life_self_summary` 查表失败时三字段留空，LAP 状态为空；不影响排盘
  与其他视图字段。
- 不改动领域层、星历、数据或依赖，也不新增页面控件。

## 来源与边界

- 命宫/身宫宫支、阴阳、宫主/度主与宿度字段沿用
  [ADR-0195](../adr/0195-qizheng-life-self-summary.md) 的
  `life_self_summary` 与本仓库既有查表；
- 应用语义视图与只读 LAP 做法沿用
  [ADR-0349](0349-app-auxiliary-point-view-lap-state.md) 及近期同类 ADR；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
