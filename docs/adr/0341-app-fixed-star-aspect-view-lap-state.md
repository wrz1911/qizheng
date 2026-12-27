# ADR-0341：应用固定恒星黄经相位视图及只读 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternFixedStarAspectViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternFixedStarAspectViewModel> fixed_star_aspects`；
  新增 `make_western_fixed_star_aspect_view_model(provider, chart,
  options)`；`app/src/western_view_model.cpp` 调用
  `fixed_star_aspects(provider, chart, options)` 并经
  `fixed_star_name`/`aspect_name`/`chart_point_name` 生成文本；
  `app/src/main.cpp` 在本命视图初始构建与每次重建后填充该字段，并新增
  只读 LAP 状态 `state.fixed_star_aspects` 与
  `state.fixed_star_aspects_list`；`app/tests/app_test.cpp` 增加桩
  provider 测试；不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0207](0207-western-fixed-star-aspects.md) 的固定恒星与
  十曜、上升、中天最佳黄经相位领域 API（默认 `AspectOrbs` 五项主相位
  容许度，次相位仅在显式赋值时参与，位于 `qizheng_ephemeris`），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 20 域“恒星相位尚未
  接入应用”的现状

## 背景

固定恒星与十曜、上升、中天的黄经相位领域 API 已由 ADR-0207 提供：
`fixed_star_aspects(provider, chart, options)` 对 60 颗 BSC5 子集恒星
与 12 个锚点（十曜、上升、中天）的每一对，在所有已启用相位中取角距
误差最小且不超过 `AspectOrbs` 容许度的一条，每对至多一条，按恒星枚举
序、再按锚点枚举序排列；默认五项主相位，次相位仅在显式赋值时参与。
应用侧已有固定恒星视位置（ADR-0330）、每日升落（ADR-0339）与偕日合
（ADR-0340）视图，但黄经相位仍无应用视图，LAP 无法读取；第 20 域记为
尚未接入。本轮沿用既有语义接入做法，只做固定恒星黄经相位视图及只读
LAP 状态，不改变界面视觉；入相/出相（ADR-0285）、合相接触（ADR-0207）、
恒星之间相位（ADR-0208）与升落/偕日仍由各自领域 API 提供。

## 决定

1. 在应用视图模型新增 `WesternFixedStarAspectViewModel`，并在
   `WesternViewModel` 中追加可选 `fixed_star_aspects` 字段；其他盘种
   或失败时为空。
2. 新增 `make_western_fixed_star_aspect_view_model(provider, chart,
   options)`：调用 `fixed_star_aspects(provider, chart, options)`；`options`
   默认 `FixedStarAspectOptions`（默认 `AspectOrbs` 五项主相位容许度）；
   每条文本为
   `Achernar 拱相 金星 分离 118.054° 容许 1.946°`（恒星英文名、相位
   中文名、锚点中文名、实际角距与容许度三位小数）。
3. `summary` 为 `60 颗固定恒星 · 12 锚点 · N 条黄经相位`；
   `aspects_text` 以 ` · ` 连接；计算失败时返回带
   `fixed star aspect view` 上下文的错误，不静默跳过。
4. 主程序在本命视图初始构建与每次输入重建后以本命盘调用上述函数并
   写入 `WesternViewModel::fixed_star_aspects`；不新增页面、相位选择
   或选项 UI。
5. LAP 新增两个只读语义状态：`state.fixed_star_aspects`（`summary`）与
   `state.fixed_star_aspects_list`（`aspects_text`）；视图不可用时为空；
   只读，不改变页面、盘种、布局或绘制。

## 验证

- `app/tests/app_test.cpp` 以桩 provider 独立调用 `fixed_star_aspects`，
  核对 `summary`、逐条文本（恒星英文名、相位中文名、锚点中文名、实际
  角距与容许度）与 `aspects_text`；核对 `conjunction_deg = -1.0` 的
  非法选项返回错误。
- 真实 LAP 读取 `state.fixed_star_aspects` 得
  `60 颗固定恒星 · 12 锚点 · 229 条黄经相位`；
  `state.fixed_star_aspects_list` 得 229 条（首条 `Achernar 拱相 金星
  分离 118.054° 容许 1.946°`，随后 `Achernar 刑相 火星 分离 93.761°
  容许 3.761°` 等）；真实星历下启动到读取完成约 3.4 秒。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命 60 颗固定恒星与 12 个锚点的最佳黄经相位、
  实际角距与容许度；每次本命视图重建多调用一次 `fixed_star_aspects`
  （60 次恒星视位置与锚点相位匹配），只在视图重建时发生，不进入每帧
  绘制；真实星历下启动到读取完成约 3.4 秒。
- 页面、盘种、视觉与截图不变；入相/出相、合相接触、恒星之间相位、
  恒星环与页面未接入；本视图只判断黄经相位，不含黄纬、落宫或解释
  文本。

## 来源与边界

- 固定恒星黄经相位的定义、`AspectOrbs` 容许度、最佳相位选取与排序、
  错误校验沿用 [ADR-0207](0207-western-fixed-star-aspects.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
