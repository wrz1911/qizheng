# ADR-0440：应用七政五行生克与命宫恩用仇难语义视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/view_model.hpp` 的
  `ChartViewModel` 追加 `wuxing_summary`、`wuxing_relations`（4 条）与
  `wuxing_text`；`app/src/view_model.cpp` 的 `make_chart_view_model`
  调用 `life_palace_wuxing_relations(chart.life.palace)` 并配合
  `life_palace_wuxing`、`wuxing_relation_name`、`chart_body_name` 填充
  （失败留空，不影响排盘）；`app/src/main.cpp` 新增只读 LAP
  `state.wuxing_relations` 与 `state.wuxing_relations_list`；不改变页面、
  盘种、菜单、布局、绘制或截图
- 范围：`app/src/view_model.hpp`、`app/src/view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域算法、星历、数据文件或依赖
- 承接：[ADR-0196](0196-qizheng-wuxing-life-palace-relations.md) 的
  `wuxing_generates`/`wuxing_overcomes`、`chart_body_wuxing`、
  `life_palace_wuxing` 与 `life_palace_wuxing_relations`，以及
  [ADR-0439](0439-app-life-self-view-lap-state.md) 的七政应用语义视图与
  只读 LAP 接入模式

## 背景

七政领域已有五行生克与命宫恩用仇难 API（ADR-0196）：`life_palace_wuxing`
给命宫五行（午、未为太阳/太阴位返回空值），`life_palace_wuxing_relations`
按命宫给恩（生我）、用（我生）、仇（我克）、难（克我）四类星曜集合，普通
十宫按宫五行与本命五曜四余生克求取，午/未宫按太阳/太阴专表。应用与 LAP
此前未使用这些结果，缺口文档也记“五行生克与命宫恩用仇难待接入页面”。

## 决定

1. `ChartViewModel` 追加三个字段：
   - `wuxing_summary`：`命宫 宫支 五行 · 恩 … · 用 … · 仇 … · 难 …`，
     如示例盘 `命宫 申 水 · 恩 金 · 用 木、炁 · 仇 火、罗 · 难 土、计`；
     命宫为午/未时五行项记作 `太阳`/`太阴`；
   - `wuxing_relations`（`std::array<std::string, 4>`）：按
     `WuXingRelation` 顺序（恩、用、仇、难）的完整文本；每条为关系名、
     空格及按 `ChartBody` 顺序以 `、` 连接的星曜单字简称；
   - `wuxing_text`：四条 `wuxing_relations` 以 ` · ` 连接。
2. `make_chart_view_model` 在 `build_chart` 后调用
   `life_palace_wuxing_relations(chart.life.palace)`；失败（无效宫支）时
   三字段留空，不使排盘失败，也不影响既有页面文本（五行标签等）与其他
   视图字段。
3. `main.cpp` 的只读 LAP 新增 `state.wuxing_relations`（摘要）与
   `state.wuxing_relations_list`（四条以 ` · ` 连接）；七政视图不可用或
   计算失败时为空；既有状态、页面、盘种、布局、绘制和截图不变。
4. 不新增领域 API、不修改 `Chart`、`wuxing_generates`/`wuxing_overcomes`
   或既有命宫恩难表；只做视图文本格式化（关系名、星曜单字简称与命宫
   五行/太阳/太阴显示）。

## 验证

- `app_test`：对七政示例视图独立调用
  `life_palace_wuxing_relations(view->chart.life.palace)`，遍历
  `kChartBodyCount` 与 `WuXingRelation` 顺序拼装四条文本与摘要，核对
  `wuxing_relations`、`wuxing_text` 与 `wuxing_summary`；专项
  `qizheng.app` 通过。
- 真实 LAP（启动 8.03 秒）读取 `state.wuxing_relations` 为
  `命宫 申 水 · 恩 金 · 用 木、炁 · 仇 火、罗 · 难 土、计`，
  `state.wuxing_relations_list` 为
  `恩 金 · 用 木、炁 · 仇 火、罗 · 难 土、计`。
- 验证结果：三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接
  0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 七政视图模型新增五行恩用仇难汇总文本与只读 LAP 两个状态；页面显示
  与既有字段不变，图形展示留待人工配合。
- `life_palace_wuxing_relations` 失败时三字段留空，LAP 状态为空；不影响
  排盘与其他视图字段。
- 不改动领域层、星历、数据或依赖，也不新增页面控件。

## 来源与边界

- 五行相生/相克、命宫五行与恩用仇难四类星曜集合沿用
  [ADR-0196](0196-qizheng-wuxing-life-palace-relations.md) 的公开口径与本仓库实现；
- 应用语义视图与只读 LAP 做法沿用
  [ADR-0439](0439-app-life-self-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
