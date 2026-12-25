# ADR-0095：关系盘跨盘相位筛选

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：关系盘视图支持相位分组与单星体筛选；应用
  新增顶部“相位筛选”按钮与固定面板；默认筛选行为不变；领域、应用、
  真实 LAP 与三张截图验证通过
- 范围：`app/src/western_view_model.hpp/.cpp`、
  `app/src/western_page.cpp`、`app/src/shell.hpp/.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/WESTERN.md`、`docs/JAVA-RENDERING.md`、
  `README.md`、`AGENTS.md`；不改关系盘领域判定、星历、宫位或其他盘种
- 承接：[ADR-0035](0035-western-relationship-domain.md)、
  [ADR-0039](0039-app-western-relationship-chart.md)、
  [ADR-0042](0042-app-relationship-partner-cusps.md)、
  [ADR-0046](0046-app-relationship-wheel-partner-cusps.md)

## 背景

关系盘右侧“跨盘相位（N）”表与圆盘中心连线会列出第一盘十曜对第二盘
十曜的全部跨盘主要相位，示例盘有 37 条；需要逐条查找某个星体或只看
合冲刑时，列表较长。本轮增加应用层浏览筛选，不改变关系盘的计算、
互落宫位、宫头叠加或宫制。

## 决定

1. 视图模型新增筛选类型：
   - `RelationshipAspectGroup`：`All`、`Hard`（合相、冲相、刑相）、
     `Soft`（六合、拱相）。分组只按相位类型归类，不作吉凶或“硬/软”
     评价；
   - `RelationshipFilter`：`aspect_group` 与可选 `body`；`body` 匹配
     跨盘相位任一侧，空表示不限星体；
   - `make_western_relationship_view_model` 增加带默认值的 `filter`
     参数；默认 `All`/空星体保持原有输出。
2. 筛选只作用于 `relationship_aspects` 与 `relationship_lines`：
   - 互落宫位表 `relationship_table`、第二盘十曜、两盘宫头/升中、
     `relationship_rows` 与说明均不筛选；
   - 视图 `relationship_filter_label` 记录已提交筛选，例如
     `合冲刑`、`日`、`合冲刑 · 月`；未筛选时为空；
   - 页面标题改为“跨盘相位（N · 筛选 …）”，标题中的 N 与当前表行数
     一致；`relationship_aspects.size()` 同时决定圆盘中心连线数量。
3. 应用交互：
   - 仅关系盘页顶部显示“相位筛选”按钮，位于“参考地点”之后；
     非关系盘页不创建该按钮或面板；
   - 固定面板 540×310，含相位分组三段、`全部 + 十曜` 共 11 段、
     “应用”“取消”；打开时用已提交筛选预填；面板与盘种菜单、
     时间/地点、第二盘、参考地点、日期搜索面板互斥；
   - 选择只修改草稿；点击“应用”或按回车后由主程序重建关系盘，
     失败时保留旧视图并在面板显示错误；点击“取消”或按 Esc 关闭面板
     并丢弃草稿；
   - 主盘或第二盘更新后，已提交筛选继续作用于重建后的关系盘。
4. LAP 增加：
   - 对象：`topbar.relationship_filter`；
     `relationship_filter.aspect.all/hard/soft`；
     `relationship_filter.body.all/sun/moon/mercury/venus/mars/jupiter/saturn/uranus/neptune/pluto`；
     `relationship_filter.apply`、`relationship_filter.close`；
   - 状态：`state.relationship_filter_open`、
     `state.relationship_filter_aspect`、`state.relationship_filter_body`、
     `state.relationship_filter_label`、`state.relationship_aspect_count`、
     `state.relationship_aspects`；
   - 现有 `state.relationship` 的五行信息和第二盘升中/宫头状态不扩充。
5. 不做：多星体同时选择、逐项相位类型勾选、文本搜索框、保存筛选到
   配置文件/命令行、影响互落宫位或宫头显示、在筛选结果上计算吉凶分数。

## 验证

- `qizheng.app`：筛选构建器核对默认标签为空、四种分组/星体组合的
  条数与标签、互落宫位与第二盘升中不变；shell 测试核对打开预填、
  分段选择、草稿、应用/回车请求、Esc、与时间/地点面板互斥、切换盘种
  关闭面板；
- 真实 LAP：初始示例盘 37 条跨盘相位；选择“合冲刑”后 24 条且标题带
  “筛选 合冲刑”；再选“日”后 4 条；第二盘改为 2011-06-01 后筛选保留；
  清除筛选恢复全部 38 条；核对对象/状态、截图与筛选前后圆盘连线；
- 重拍 `qizheng-western-relationship-2025.png`（新增顶部按钮），新增
  `qizheng-western-relationship-filter-panel-2025.png` 与
  `qizheng-western-relationship-filter-2025.png`；其他盘种截图不变；
- 默认构建 18/18、应用构建 19/19、严格警告构建零警告；链接与图片尺寸
  检查通过。

## 后果

- 关系盘跨盘相位表、标题与中心连线可按相位分组或单星体收窄，互落
  宫位、两盘升中/宫头与说明仍完整显示；
- 默认无筛选输出与旧实现一致，不改变领域公共 API、宫位或其他盘种；
- LAP 新增筛选对象与状态，真实测试脚本扩展为两轮筛选、第二盘更新
  后保留与清除筛选的回归；
- Java 渲染对齐不因本次筛选改变：筛选是应用浏览能力，不复制 Java
  资源，不改变圆盘圈层或星格/神煞显示。

## 未实现

- 多星体同时选择、星体与相位类型的“或”组合；
- 按容许度或具体相位类型逐项过滤；
- 文本搜索、按宫位/宫主筛选；
- 把筛选写入启动参数、配置文件或跨会话恢复；
- 关系盘互落宫位表、中心相位的软硬配色或相位强弱评价。
