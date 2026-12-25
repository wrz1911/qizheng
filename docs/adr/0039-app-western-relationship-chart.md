# ADR-0039：应用接入西洋关系盘

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：`qizheng.app` 增加“关系盘”盘种；盘种菜单扩为
  八项；关系盘视图模型、双轮关系页面、LAP 对象与真实快照均已接入；
  第二盘沿用 ADR-0038 的输入面板与启动参数覆盖值。
- 范围：应用盘种/菜单、关系盘视图与页面、LAP/CLI；依赖
  [ADR-0035](0035-western-relationship-domain.md) 的关系盘领域与
  [ADR-0038](0038-app-partner-input-panel.md) 的第二盘输入
- 承接：[ADR-0035](0035-western-relationship-domain.md)、
  [ADR-0036](0036-western-composite-domain.md)、
  [ADR-0037](0037-app-western-composite-chart.md)、
  [ADR-0038](0038-app-partner-input-panel.md)
- 说明：关系盘是独立盘种，不是组合盘或流年页的显示模式；仍保持每盘
  单一整页浅色、信息常显，不增加显示模式或主题切换。

## 背景

ADR-0035 已实现 `western::build_relationship_chart`：由两张已建本命盘给出
双方星曜互落对方宫位（`other_house`）与 base→partner 跨盘主要相位。
ADR-0038 又提供了第二盘输入面板与覆盖值模型，但关系盘还没有应用页面。
本轮把关系盘接入应用：

- 需要一个双轮页面：内圈第一盘、外圈第二盘，并在圆盘中心画跨盘相位；
- 需要同时显示双方十曜互落对方宫位的关系，以及跨盘相位表；
- 第一盘与第二盘的时间、地点与宫制分别复用现有输入与“第二盘”面板，
  未覆盖字段继续随第一盘变化。

## 决定

1. `ChartKind` 增加 `WesternRelationship`，中文标签“关系盘”，LAP/CLI 标识
   `relationship`（`--chart-kind` 另接受 `synastry`、中文“合盘”）；菜单
   顺序为七政四余、西洋占星、太阳返照、太阴返照、流年、推运、组合盘、
   关系盘。`chart_menu.relationship` 为第 8 项。
2. 新增 `make_western_relationship_view_model(provider, base_request,
   partner_request)`：
   - 分别用 `make_western_view_model` 建两张盘，再调用
     `western::build_relationship_chart`；
   - 视图的 `Chart` 容器仍为第一盘（用于圆盘内圈、宫头、上升/中天与第一盘
     信息），`relationship_bodies` 为第二盘十曜（`house` 为落入第一盘的
     宫位），`relationship_table` 为十行互落宫位表（曜、第一盘星/落第二盘
     宫位、第二盘星/落第一盘宫位），`relationship_aspects` 为
     “第一盘→第二盘”格式化的跨盘相位，`relationship_lines` 保留连线所需
     的星体对与相位类型；
   - 标题“关系盘”，副标题“跨盘关系 · 宫制”，右侧显示两盘简短坐标；
   - `relationship_rows` 依次为第一盘 UT1、第二盘 UT1、地点一、地点二与
     “说明 跨盘相位与互落宫位”；页脚列出两盘 TDB/UT1。
3. 关系盘页复用双轮圆盘框架（与流年双轮同样的内外圈布局），但语义为
   两盘关系：
   - 圆盘内圈为第一盘十曜、外圈为第二盘十曜；宫头、上升/中天与星座仍取
     第一盘；中心线为第一盘→第二盘跨盘相位，零长度不画线；
   - 左栏标题为“关系盘面”“第一盘十二宫宫头”“说明”“关系”；说明写明
     内圈第一盘/外圈第二盘、宫头取第一盘、中心线为跨盘相位、右侧表列
     双方互落对方宫位、相位表给出角距/容许度；
   - 右侧上方为“关系十曜”互落宫位表（曜、第一盘·落对方宫、第二盘·落
     对方宫），下方为“跨盘相位（N）”表；超过 48 条时相位表改三列；
   - 关系盘不显示各自本命盘内相位、组合中点盘、比较盘并排数据或关系
     相位搜索表。
4. 第二盘输入由顶部“第二盘”面板或 `--partner-*` 启动参数给出；未覆盖的
   时刻/坐标随第一盘当前值变化，显式覆盖值独立保存。修改第二盘面板或
   第一盘面板都会同时重建组合盘与关系盘视图；只修改第二盘时也重建两者
   （均使用同一第二盘覆盖值）。关系盘不可用（任一盘构建失败、宫制在
   极区不可定义等）时页面显示不可用说明，其他盘种不受影响。
5. LAP 新增 `state.relationship`（关系信息行）；`state.chart_kind` 增加
   `relationship`，菜单动作支持 `chart_menu.relationship`（第 8 项）。
   `chart.set_kind` 与 `--chart-kind` 共用关系盘解析。第二盘面板的
   `partner_input.*`/`state.partner_*` 同时服务组合盘与关系盘。
6. 测试：
   - `qizheng.app`：桩 provider 核对关系盘视图标题/副标题、五行关系信息、
     互落宫位表（双方星曜的文字与 `other_house`）、第二盘外圈十曜、
     跨盘相位表/连线数、页脚，以及非法第二盘失败；菜单扩为八项并核对
     点击“关系盘”切换；
   - 真实 LAP：从 `--chart-kind western` 经菜单点击 `chart_menu.relationship`
     进入关系盘，核对 `state.chart_kind`、标签与 `state.relationship` 两盘
     UT1/地点/说明；通过第二盘面板修改第二盘时间后关系盘与组合盘同时更新；
     清空第二盘时间后关系盘时间跟随第一盘；真实快照核对双轮关系页、
     互落宫位表与跨盘相位表；重拍八盘种菜单。

## 后果

- 应用现在有八个盘种；关系盘与组合盘共用第二盘输入与覆盖值模型，
  两个页面可分别从“盘种”菜单进入。
- 关系盘页面以第一盘宫头作圆盘宫位，第一盘星曜的“落对方宫位”在右侧
  关系表中显示；第二盘宫头不单独显示，只作为第二盘星曜落在第一盘宫位
  的依据。该选择避免在同页再绘制一套宫头，后续若需要可增加显式的第二盘
  宫头/角度展示。
- 尚未实现关系盘的本命→关系相位以外的过滤/搜索、组合中天重算宫头、
  比较盘页面、第二盘面板对 JD 覆盖的直接清除、关系盘日期搜索或双盘
  能力扩展；这些保留后续 ADR。
- 八盘种菜单与 LAP 关系盘状态、截图、文档同步更新；第一盘面板与第二盘
  面板尺寸不变（540×610、540×310）。

## 参考

- [APP.md](../APP.md)、[LAP.md](../LAP.md)、[WESTERN.md](../WESTERN.md)、
  [README.md](../../README.md)、[AGENTS.md](../../AGENTS.md)；
- [shell.hpp](../../app/src/shell.hpp)、[shell.cpp](../../app/src/shell.cpp)、
  [western_view_model.hpp](../../app/src/western_view_model.hpp)、
  [western_view_model.cpp](../../app/src/western_view_model.cpp)、
  [western_page.cpp](../../app/src/western_page.cpp)、
  [main.cpp](../../app/src/main.cpp)、[app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0035](0035-western-relationship-domain.md)、
  [ADR-0038](0038-app-partner-input-panel.md)。
