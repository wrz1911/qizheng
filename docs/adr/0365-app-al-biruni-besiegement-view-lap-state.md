# ADR-0365：应用 al-Biruni 围合（星座层面身体围困）视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternAlBiruniBesiegementViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternAlBiruniBesiegementViewModel>
  al_biruni_besiegements`；新增
  `make_western_al_biruni_besiegement_view_model(chart, options)`（默认
  `AlBiruniBesiegementOptions{}`：夹持星对为凶星火星/土星）；
  `app/src/western_view_model.cpp` 调用
  `al_biruni_besiegements(chart, options)`，生成目标、围困类型
  （`同星座`/`相邻星座`）、前后夹持星与角距文本；`app/src/main.cpp`
  在本命视图初始构建与每次重建后填充该字段，并新增只读 LAP 状态
  `state.al_biruni_besiegements` 与
  `state.al_biruni_besiegements_list`；不改变页面、盘种、菜单、布局、
  绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0233](0233-western-al-biruni-besiegement.md) 的 al-Biruni
  围合领域 API（`al_biruni_besiegements(chart, options)`：按 al-Biruni
  《占星学入门》§500 的公开转述，星座层面的身体围困——`SameSign` 为
  三颗行星同星座且目标黄经严格居中，`NeighbouringSigns` 为目标与两颗
  夹持星分别位于三个相邻星座；夹持星对由 `pair` 选择，默认凶星火星/
  土星，可选吉星金星/木星；不评分、不调用星历），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “古典参数”节 al-Biruni
  围合已有独立领域 API 而未接入应用的现状

## 背景

al-Biruni 围合领域 API 已由 ADR-0233 提供：`al_biruni_besiegements(chart,
options)` 只读取 `Chart::bodies` 中七古典行星的归一化黄经，不读取
`Chart::aspects`、速度、宫头、角度、地点或地球定向，不调用星历。应用侧
已有夹宫、吉星围合与 Sahl 光线围攻等古典参数语义视图，但 al-Biruni 围合
仍无应用视图或 LAP；本轮沿用既有语义接入做法，只做该视图及只读 LAP
状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternAlBiruniBesiegementViewModel`：`summary`、
   `entries`（按领域顺序的条目文本）与 `entries_text`（以 ` · ` 连接）；
   `WesternViewModel` 追加可选 `al_biruni_besiegements`。
2. 新增 `make_western_al_biruni_besiegement_view_model(chart, options)`：
   以默认 `AlBiruniBesiegementOptions{}`（`pair` 为凶星）调用
   `al_biruni_besiegements(chart, options)`，生成条目
   `太阳 同星座 后 火星 12.345° 前 土星 11.000°`（目标、`同星座`/
   `相邻星座`、前后夹持星与各自角距三位小数）；摘要为
   `al-Biruni 围困 N 条 · 凶星`（或 `· 吉星`）；失败时返回带
   `al-Biruni besiegement view` 上下文的错误。不依赖星历 provider、
   不修改 `Chart`、不改变既有视图字段。
3. 主程序在本命视图初始构建与每次重建后写入
   `WesternViewModel::al_biruni_besiegements`（失败打印
   `al-Biruni 围合视图失败: …`）；只供只读 LAP 语义状态与测试使用。
4. LAP 新增只读 `state.al_biruni_besiegements`（摘要）与
   `state.al_biruni_besiegements_list`（条目连接文本）；本命视图缺失或
   失败时为空。
5. 本视图不含 al-Biruni 光线围困（ADR-0234）、围困干预、遏制、围攻虐待、
   救应/解除、距离容差、偶然尊贵或页面；不改页面、盘种、布局、绘制或
   截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用
  `al_biruni_besiegements(chart)`，核对 `summary`、逐条条目文本与
  `entries_text`；非法 `pair` 枚举值返回错误。
- 真实 LAP 读取 `state.al_biruni_besiegements` =
  `al-Biruni 围困 0 条 · 凶星` 与 `state.al_biruni_besiegements_list`
  空列表；启动到读取完成约 7.88 秒。
- 应用测试专项 8.23 秒通过；三套构建、CTest 与文档校验按里程碑流程
  执行。

## 后果

- 应用可经 LAP 读取本命七古典行星的 al-Biruni 星座层面身体围困目标、
  类型、夹持星与角距；每次本命视图重建计算一次（只读黄经，不调用
  星历），不进入每帧绘制；真实星历下启动到读取完成约 7.88 秒。
- 页面、盘种、视觉与截图不变；本视图不含光线围困、围困干预、遏制、
  围攻虐待、救应/解除、距离容差、偶然尊贵或页面。

## 来源与边界

- al-Biruni 围合的目标/夹持星对、`SameSign`/`NeighbouringSigns` 判定、
  角距与排序沿用
  [ADR-0233](0233-western-al-biruni-besiegement.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0364](0364-app-ray-besiegement-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
