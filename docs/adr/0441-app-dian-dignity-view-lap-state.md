# ADR-0441：应用七政升殿语义视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/view_model.hpp` 的
  `ChartViewModel` 追加 `dian_summary`、`dian_bodies` 与 `dian_text`；
  `app/src/view_model.cpp` 的 `make_chart_view_model` 对每颗星曜调用三参数
  `dignity_set(body, palace, mansion)`（含“殿”状态）并按 `ChartBody` 顺序
  收集升殿条目；`app/src/main.cpp` 新增只读 LAP `state.dian` 与
  `state.dian_list`；不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/view_model.hpp`、`app/src/view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域算法、星历、数据文件或依赖
- 承接：[ADR-0197](../adr/0197-qizheng-ascend-dignity.md) 的
  `DignityState::Dian` 与带 `Mansion` 的 `dignity_set` 重载，以及
  [ADR-0440](0440-app-wuxing-relations-view-lap-state.md) 的七政应用语义
  视图与只读 LAP 接入模式

## 背景

七政领域已有升殿（“殿”）状态（ADR-0197）：三参数
`dignity_set(body, palace, mansion)` 先取六种宫支表状态，再以所在宿的
宿度主是否等于本星判定升殿；四余不升殿；两参数查表保持六状态。应用
`BodyRow::dignity` 仍只显示六种宫支状态（`Chart` 中 `dignities` 由两参数
`dignity_set` 生成），因此应用与 LAP 看不到“殿”。缺口文档也记“殿”/庙旺
殿未接入页面。

## 决定

1. `ChartViewModel` 追加三个字段：
   - `dian_summary`：`升殿 N 曜`；无升殿时为 `无升殿`；计算失败时为空；
   - `dian_bodies`（`std::vector<std::string>`）：按 `ChartBody` 顺序收集
     升殿条目，每条为星曜单字简称、空格、宿名，如 `木 井`；
   - `dian_text`：`dian_bodies` 以 ` · ` 连接；无升殿或计算失败时为空。
2. `make_chart_view_model` 对 `chart.bodies` 的每颗星调用三参数
   `dignity_set(body, palace, position.mansion.mansion)`；含
   `DignityState::Dian` 的星曜按 `ChartBody` 顺序加入 `dian_bodies`。任一
   查表失败时三字段留空，不使排盘失败，也不影响既有页面文本或
   `BodyRow::dignity`（仍只显示六状态）。
3. `main.cpp` 的只读 LAP 新增 `state.dian`（摘要）与 `state.dian_list`
   （条目以 ` · ` 连接）；七政视图不可用或计算失败时为空；既有状态、
   页面、盘种、布局、绘制和截图不变。
4. 不新增领域 API、不修改 `Chart`、`dignity_set` 两/三参数语义或
   `BodyRow::dignity`；只做应用侧筛选与文本格式化。

## 验证

- `app_test`：对七政示例视图遍历 `view->chart.bodies` 独立调用三参数
  `dignity_set(body, palace, mansion)`，按 `ChartBody` 顺序拼装条目、连接
  文本与摘要（`升殿 N 曜`/`无升殿`），逐字段核对 `dian_bodies`、
  `dian_text` 与 `dian_summary`；专项 `qizheng.app` 通过。
- 真实 LAP（启动 7.91 秒）读取 `state.dian` 为 `升殿 1 曜`，
  `state.dian_list` 为 `木 井`。
- 验证结果：三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接
  0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 七政视图模型新增升殿汇总与只读 LAP 两个状态；`BodyRow::dignity` 与
  页面显示不变；升殿的图形展示留待人工配合。
- 查表失败时三字段留空，LAP 状态为空；不影响排盘与其他视图字段。
- 不改动领域层、星历、数据或依赖，也不新增页面控件。

## 来源与边界

- “殿”的判定与宫支表状态沿用
  [ADR-0197](../adr/0197-qizheng-ascend-dignity.md)，两参数/三参数
  `dignity_set` 与 `DignityState` 语义不变；
- 应用语义视图与只读 LAP 做法沿用
  [ADR-0440](0440-app-wuxing-relations-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
