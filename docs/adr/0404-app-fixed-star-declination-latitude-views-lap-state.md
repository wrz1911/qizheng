# ADR-0404：应用固定恒星赤纬/黄纬平行反平行视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternFixedStarDeclinationAspectViewModel`、
  `WesternFixedStarLatitudeAspectViewModel`、
  `WesternFixedStarPairDeclinationAspectViewModel`、
  `WesternFixedStarPairLatitudeAspectViewModel`（各含 `summary`、
  `aspects`、`aspects_text`）；`WesternViewModel` 追加
  `fixed_star_declination_aspects`、`fixed_star_latitude_aspects`、
  `fixed_star_pair_declination_aspects`、
  `fixed_star_pair_latitude_aspects` 四个可选字段；
  `app/src/western_view_model.cpp` 新增
  `make_western_fixed_star_declination_aspect_view_model(provider, chart,
  options = {})`、`make_western_fixed_star_latitude_aspect_view_model`、
  `make_western_fixed_star_pair_declination_aspect_view_model(provider,
  jd_tdb, options = {})` 与
  `make_western_fixed_star_pair_latitude_aspect_view_model`；
  `app/src/main.cpp` 在本命视图初始构建与每次重建后填充四个字段，并新增
  8 个只读 LAP 状态（四组摘要与逐条列表）；不改变页面、盘种、菜单、
  布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0269](0269-western-fixed-star-declination-aspects.md) 的
  固定恒星与锚点赤纬平行/反平行、[ADR-0270](0270-western-fixed-star-pair-declination-aspects.md)
  的恒星之间赤纬、[ADR-0279](0279-western-fixed-star-latitude-aspects.md)
  的固定恒星黄纬平行/反平行（恒星与锚点、恒星之间）领域 API，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 20 域“恒星”的现状

## 背景

固定恒星赤纬/黄纬平行反平行的四个领域 API 已由 ADR-0269、ADR-0270 与
ADR-0279 提供，但应用没有对应语义视图与只读 LAP 状态。本轮沿用前几轮
只读语义视图做法，把这四组结果接入 `WesternViewModel` 与 LAP 状态，不
改变界面视觉、既有恒星黄经相位视图或盘面。

## 决定

- 新增四个视图结构（各 `summary`、`aspects`、`aspects_text`）与四个
  视图函数：
  - `make_western_fixed_star_declination_aspect_view_model(provider,
    chart, options = {})` 以默认
    `FixedStarDeclinationAspectOptions`（`orb_deg=1.2°`）调用
    `fixed_star_declination_aspects(provider, chart, options)`；
  - `make_western_fixed_star_latitude_aspect_view_model(provider, chart,
    options = {})` 以默认 `FixedStarLatitudeAspectOptions`
    （`orb_deg=1.2°`）调用 `fixed_star_latitude_aspects`；
  - `make_western_fixed_star_pair_declination_aspect_view_model(provider,
    jd_tdb, options = {})` 以默认
    `FixedStarPairDeclinationAspectOptions`（`orb_deg=1.2°`）调用
    `fixed_star_pair_declination_aspects`；
  - `make_western_fixed_star_pair_latitude_aspect_view_model(provider,
    jd_tdb, options = {})` 以默认
    `FixedStarPairLatitudeAspectOptions`（`orb_deg=1.2°`）调用
    `fixed_star_pair_latitude_aspects`。
- 恒星与锚点视图的摘要为 `60 颗固定恒星 · 12 锚点 · 容许 1.200° ·
  N 条赤纬平行反平行`（黄纬视图为 `N 条黄纬平行反平行`）；逐条文本为
  `Acubens 平行 上升 恒星赤纬 11.757° 锚点赤纬 12.141° 偏差 0.383°`
  （黄纬为 `恒星黄纬`/`锚点黄纬`）。恒星之间视图的摘要为
  `60 颗固定恒星 · 容许 1.200° · N 对赤纬平行反平行`（黄纬为
  `N 对黄纬平行反平行`）；逐条文本为
  `Achernar 反平行 Megrez 赤纬 -57.107°/56.885° 偏差 0.222°`（黄纬为
  `黄纬 …/…`）。文本按领域顺序、以 ` · ` 连接；错误分别加
  `fixed star declination aspect view`、
  `fixed star latitude aspect view`、
  `fixed star pair declination aspect view`、
  `fixed star pair latitude aspect view` 前缀；不修改 `Chart` 或既有
  视图、盘种、页面。
- `app/src/main.cpp` 在本命视图初始构建与每次重建后调用四个视图函数，
  写入四个可选字段；LAP 新增只读
  `state.fixed_star_declination_aspects`/`_list`、
  `state.fixed_star_latitude_aspects`/`_list`、
  `state.fixed_star_pair_declination_aspects`/`_list`、
  `state.fixed_star_pair_latitude_aspects`/`_list`。不改变页面、盘种、
  布局、绘制或截图；不含更多恒星、宫头之间入相出相、视差/透视加速、
  落宫或页面。

## 验证

- `app/tests/app_test.cpp` 以桩 provider 与 `orb_deg=30.0` 的四个选项
  独立调用 `fixed_star_declination_aspects`、
  `fixed_star_latitude_aspects`、
  `fixed_star_pair_declination_aspects`、
  `fixed_star_pair_latitude_aspects`，按恒星英文名、平行/反平行、锚点
  中文名、两侧赤纬/黄纬与偏差三位小数独立拼装逐条文本，核对四个视图的
  `aspects`、`aspects_text` 与 `summary`；pair 黄纬与恒星赤纬视图对
  `orb_deg=-1.0` 返回错误；`ctest -R 'qizheng.app$'` 通过约 8.30 秒。
- 真实 LAP（默认测试盘本命 UT1 2025-11-21 00:00:00）：初始
  `state.fixed_star_declination_aspects` 为 `60 颗固定恒星 · 12 锚点 ·
  容许 1.200° · 30 条赤纬平行反平行`（首条 `Acubens 平行 上升 恒星赤纬
  11.757° 锚点赤纬 12.141° 偏差 0.383°`）、
  `state.fixed_star_latitude_aspects` 为 `60 颗固定恒星 · 12 锚点 · 容许
  1.200° · 24 条黄纬平行反平行`（首条 `Acubens 平行 月亮 恒星黄纬
  -5.078° 锚点黄纬 -4.947° 偏差 0.131°`）、
  `state.fixed_star_pair_declination_aspects` 为 `60 颗固定恒星 · 容许
  1.200° · 74 对赤纬平行反平行`（首条 `Achernar 反平行 Megrez 赤纬
  -57.107°/56.885° 偏差 0.222°`）、
  `state.fixed_star_pair_latitude_aspects` 为 `60 颗固定恒星 · 容许
  1.200° · 59 对黄纬平行反平行`（首条 `Achernar 反平行 Deneb 黄纬
  -59.384°/59.910° 偏差 0.526°`）；通过“时间/地点”面板把星盘时刻改为
  UTC 2025-12-01 12:00:00 后，各列表更新且黄纬（恒星与锚点）变为 26 条；
  启动到读取约 7.85 秒。
- 页面、盘种、视觉与截图不变。

## 来源与边界

- 赤纬/黄纬平行反平行的判定、默认容许度、顺序与输入前提沿用
  [ADR-0269](0269-western-fixed-star-declination-aspects.md)、
  [ADR-0270](0270-western-fixed-star-pair-declination-aspects.md) 与
  [ADR-0279](0279-western-fixed-star-latitude-aspects.md)；
- 应用只读语义视图与 LAP 状态做法沿用
  [ADR-0330](0330-app-fixed-star-position-view-lap-state.md) 等恒星视图与
  [ADR-0403](0403-app-phased-aspects-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
