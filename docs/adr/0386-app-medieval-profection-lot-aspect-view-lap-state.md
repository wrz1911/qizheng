# ADR-0386：应用中世纪小限福点/精神点精确相位搜索视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternMedievalProfectionLotAspectViewModel`，并在 `WesternViewModel`
  中追加 `std::optional<WesternMedievalProfectionLotAspectViewModel>
  medieval_profection_lot_aspects`；新增
  `make_western_medieval_profection_lot_aspect_view_model(chart,
  options)`（默认 `MedievalProfectionAspectOptions{}`：365.2422 天/年、
  上限 100 岁、本命上升起、顺行）；`app/src/western_view_model.cpp`
  调用 `medieval_profection_lot_aspects(chart, options)`，经 `lot_name`、
  `aspect_name` 生成年龄、目标点、相位名与推进黄经文本；`app/src/
  main.cpp` 在本命视图初始构建与每次重建后填充该字段，并新增只读 LAP
  状态 `state.medieval_profection_lot_aspects` 与
  `state.medieval_profection_lot_aspects_list`；不改变页面、盘种、菜单、
  布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0243](0243-western-medieval-profection-lot-aspects.md) 的
  中世纪小限福点/精神点精确相位搜索领域 API（`medieval_profection_lot_aspects(chart,
  options)`：复用 `MedievalProfectionAspectOptions`；目标为
  `part_of_fortune` 求得的福点与镜像精神点（`2×上升−福点`）；对两目标
  与合/六合/刑/拱/冲五主相位解析求
  `origin ± 30 × age ≡ lot ± exact (mod 360)`，返回
  `[0, max_age_years]` 内全部事件，按年龄升序、再按 `lot` 与
  `aspect` 枚举序；事件含 `lot`、`aspect`、`age_years`、`jd_tdb` 与
  `progressed_longitude_deg`；需要太阳/月亮、上升、地球定向、真黄赤
  交角与地点；不调用星历、不修改 `Chart`）、
  [ADR-0384](0384-app-medieval-profection-angle-aspect-view-lap-state.md)
  与 [ADR-0385](0385-app-medieval-profection-aspect-view-lap-state.md) 已
  接入的角点/行星星体目标搜索视图，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 福点/精神点精确相位搜索
  未接入应用的现状

## 背景

中世纪小限福点/精神点精确相位搜索领域 API 已由 ADR-0243 提供：在连续
度数小限下解析求推进点与福点、精神点的五主相位年龄与 TDB 时刻。应用
侧已有连续度数小限、整盘旋转点、上升/中天与行星星体目标搜索视图，但
福点/精神点目标搜索仍无应用视图或 LAP；本轮沿用既有语义接入做法，只做
该视图及只读 LAP 状态，不改变界面视觉。应用沿用默认搜索选项（本命
上升起、顺行、上限 100 岁），不新增界面输入。

## 决定

- 新增 `WesternMedievalProfectionLotAspectViewModel`，含 `summary`、
  `entries`、`entries_text`，并作为可选字段
  `medieval_profection_lot_aspects` 追加到 `WesternViewModel`，不改动
  既有字段与主盘显示。
- 新增 `make_western_medieval_profection_lot_aspect_view_model(chart,
  options)`，默认 `MedievalProfectionAspectOptions{}`；条目按领域顺序
  （年龄升序、再按点与相位枚举序），格式如 `年龄 0.259 岁 精神点 合相
  推进 155.858°`（年龄与推进黄经三位小数）；`summary` 如 `小限福点相位
  134 条 · 年龄 0.259–99.741 岁`（无条目时为 `小限福点相位 0 条`）；
  `entries_text` 以 ` · ` 连接。计算失败时返回带
  `medieval profection lot aspect view` 上下文的错误。
- 主程序在本命视图初始构建与每次重建后调用并写入该字段，供只读 LAP
  状态与测试使用；新增 `state.medieval_profection_lot_aspects`（摘要）与
  `state.medieval_profection_lot_aspects_list`（条目连接文本）。
- 本视图不加入其他赫尔墨斯五点、星体/角度目标或其他时间键，不改动小限
  API、锚点、相位计算或既有视图，不新增领域 API、星历或数据文件。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用
  `medieval_profection_lot_aspects(chart)`，按 `lot_name`、
  `aspect_name` 与三位小数逐条拼期望，核对 `entries`、`entries_text` 与
  `summary`（含条数与年龄范围）；把 `max_age_years` 设为 `0.0` 核对
  错误路径。专项 `ctest -R 'qizheng.app$'` 通过约 8.26 秒。
- 真实 LAP：启动到读取状态约 8.03 秒，
  `state.medieval_profection_lot_aspects` 为 `小限福点相位 134 条 ·
  年龄 0.259–99.741 岁`，`state.medieval_profection_lot_aspects_list`
  为 134 条（首条 `年龄 0.259 岁 精神点 合相 推进 155.858°`，次条 `年龄
  1.741 岁 福点 六合 推进 200.300°`）。
- 三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描无
  缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命中世纪小限福点/精神点精确相位搜索语义文本；
  每次本命视图重建计算一次（需要太阳/月亮、上升、地球定向、真黄赤交角
  与地点，不调用星历），不进入每帧绘制；真实星历下启动到读取完成约
  8.03 秒。
- 页面、盘种、视觉与截图不变；本视图不含其他五点（七赫尔墨斯点见
  ADR-0244 领域 API，未接入）、星体/角度目标或页面。

## 来源与边界

- 福点/精神点精确相位搜索的推进口径、五主相位、解析解、排序与输入前提
  沿用 [ADR-0243](0243-western-medieval-profection-lot-aspects.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md)、
  [ADR-0326](0326-app-medieval-profection-view-lap-state.md) 与
  [ADR-0384](0384-app-medieval-profection-angle-aspect-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
