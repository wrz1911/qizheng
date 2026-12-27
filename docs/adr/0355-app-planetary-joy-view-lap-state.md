# ADR-0355：应用行星喜乐宫视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternPlanetaryJoyViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternPlanetaryJoyViewModel> planetary_joys`；新增
  `make_western_planetary_joy_view_model(chart)`；
  `app/src/western_view_model.cpp` 调用 `planetary_joys(chart)` 并经
  `classical_ruler_name` 生成七古典行星的传统喜乐宫、实际落宫与判定
  文本；`app/src/main.cpp` 在本命视图初始构建与每次重建后填充该字段，
  并新增只读 LAP 状态 `state.planetary_joys` 与
  `state.planetary_joys_list`；不改变页面、盘种、菜单、布局、绘制或
  截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0219](0219-western-planetary-joys-and-sect.md) 的行星喜乐宫
  领域 API（`planetary_joys(chart)`：传统喜乐表 日 9、月 3、水 1、金 5、
  火 6、木 11、土 12；实际落宫由 `Chart::houses` 与行星黄经经
  `house_of_longitude` 判定），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “古典尊贵”节喜乐宫已有
  独立领域 API 而未接入应用的现状

## 背景

行星喜乐宫领域 API 已由 ADR-0219 提供：`planetary_joys(chart)` 对七古典
行星（日、月、水、金、火、木、土）返回传统喜乐宫号、按本命宫头判定的
实际落宫与是否在喜乐宫；不读取速度、黄纬、角度、地点、地球定向或相位，
不调用星历。应用侧已有其他古典参数语义视图，但喜乐宫仍无应用视图或
LAP；本轮沿用既有语义接入做法，只做喜乐宫视图及只读 LAP 状态，不改变
界面视觉。

## 决定

1. 在应用视图模型新增 `WesternPlanetaryJoyViewModel`（`summary`、
   `bodies`、`bodies_text`），并在 `WesternViewModel` 中追加可选
   `planetary_joys`；新增
   `make_western_planetary_joy_view_model(chart)`。
2. 计算口径：
   - 调用 `planetary_joys(chart)`；
   - `bodies` 按日、月、水、金、火、木、土顺序保存每条
     `星体中文名 喜乐宫 N宫 实际 M宫 在喜乐宫/不在喜乐宫`（喜乐宫号与
     实际落宫来自领域结果）；
   - `summary` 为 `7 古典行星 · K 颗在喜乐宫`（K 为在喜乐宫的星体数）；
   - `bodies_text` 以 ` · ` 连接；缺七古典行星黄经或宫头非有限时返回
     带 `planetary joy view` 上下文的错误。
3. `app/src/main.cpp` 在本命视图初始构建与每次重建后调用上述函数并
   填充 `WesternViewModel::planetary_joys`；LAP 新增只读
   `state.planetary_joys`（摘要）与 `state.planetary_joys_list`（七古典
   行星文本）；不改页面、盘种、布局、绘制或截图。
4. 真实 LAP 读取（默认测试盘）：`state.planetary_joys` 为
   `7 古典行星 · 1 颗在喜乐宫`；`state.planetary_joys_list` 为 7 条
   （首条 `太阳 喜乐宫 9宫 实际 3宫 不在喜乐宫`，木星为 `木星 喜乐宫
   11宫 实际 11宫 在喜乐宫`）；启动到读取约 7.71 秒。
5. 验证：`app/tests/app_test.cpp` 在本命盘上独立调用
   `planetary_joys(chart)` 核对 `summary`、7 条星体文本与
   `bodies_text`；宫头含 NaN 返回错误；三套构建零告警，CTest 19/19、
   20/20、20/20，文档相对链接扫描 0 缺失，`git diff --check` 与 LAP
   冒烟通过。

## 后果

- 应用可经 LAP 读取本命七古典行星的喜乐宫号、实际落宫与是否在喜乐宫；
  每次本命视图重建计算一次（只用七曜黄经与宫头，不调用星历），不进入
  每帧绘制；真实星历下启动到读取完成约 7.71 秒。
- 页面、盘种、视觉与截图不变；本视图不含其他喜乐表差异、昼夜宗派、
  hayz、相位或页面。

## 来源与边界

- 喜乐宫表、实际落宫判定与七古典行星顺序沿用
  [ADR-0219](0219-western-planetary-joys-and-sect.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0354](0354-app-house-almuten-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
