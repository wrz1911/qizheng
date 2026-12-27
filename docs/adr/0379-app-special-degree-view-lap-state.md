# ADR-0379：应用古典特殊度数视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternSpecialDegreeViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternSpecialDegreeViewModel> special_degrees`；新增
  `make_western_special_degree_view_model(chart)`；`app/src/
  western_view_model.cpp` 调用 `special_degree_positions(chart)`，生成
  十曜、上升与中天的源黄经、星座名、星座内度数与 `陷度`/`慢病`/`增福`
  标记文本；`app/src/main.cpp` 在本命视图初始构建与每次重建后填充该
  字段，并新增只读 LAP 状态 `state.special_degrees` 与
  `state.special_degrees_list`；不改变页面、盘种、菜单、布局、绘制或
  截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0190](0190-western-special-degrees.md) 的古典特殊度数领域
  API（`special_degree_positions(chart)` 按十曜、上升、中天顺序返回
  十二锚点的 `SpecialDegreeInfo`：归一化源黄经、星座/星座内度数、0-based
  整数度序号，以及 Lilly 陷度（deep or pitted）、慢病（lame or
  deficient，亦称 Azimene）与增福（increasing fortune）三类可同时命中的
  布尔标记；只查表，不调用星历、不读取黄纬/宫头/地点/相位/地球定向），
  以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 特殊度数领域 API 未
  接入应用的现状

## 背景

古典特殊度数领域 API 已由 ADR-0190 提供：
`special_degree_positions(chart)` 返回 `SpecialDegreeSet`，`positions`
顺序同 `AntiscionSet`（十曜、上升、中天），每条含锚点与
`SpecialDegreeInfo`；单点查询 `special_degree_at(longitude_deg)` 可独立
查表。应用侧已有映点、赤纬、宫头与尊贵等语义视图，但特殊度数仍无应用
视图或 LAP；本轮沿用既有语义接入做法，只做该视图及只读 LAP 状态，不
改变界面视觉。

## 决定

- 新增 `WesternSpecialDegreeViewModel`，含 `summary`、`entries`、
  `entries_text`，并作为可选字段 `special_degrees` 追加到
  `WesternViewModel`，不改动既有字段与主盘显示。
- 新增 `make_western_special_degree_view_model(chart)`，调用
  `special_degree_positions(chart)`；失败时返回带 `special degree view`
  上下文的错误。条目文本如 `太阳 黄经 238.922° 天蝎 28.922° 无`（锚点、
  源黄经、星座名、星座内度数；黄经与度数三位小数；命中标记按
  `陷度`/`慢病`/`增福` 顺序以空格分隔，未命中任一类别时以 `无`
  表示）；`summary` 如 `特殊度数 12 点`；`entries_text` 以 ` · ` 连接。
- 主程序在本命视图初始构建与每次重建后调用并写入该字段，供只读 LAP
  状态与测试使用；新增 `state.special_degrees`（摘要）与
  `state.special_degrees_list`（条目连接文本）。
- 本视图不判断解释文本、吉凶或落宫，不改动锚点、宫头、相位计算或既有
  视图，不新增领域 API、星历或数据文件。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用
  `special_degree_positions(chart)`，用 `chart_point_name`、
  `zodiac_sign_name` 与三位小数逐条拼期望，核对 `entries`、
  `entries_text` 与 `summary`；并把上升点黄经设为 NaN 核对错误路径。
  专项 `ctest -R 'qizheng.app$'` 通过约 8.28 秒。
- 真实 LAP：启动到读取状态约 7.88 秒，`state.special_degrees` 为
  `特殊度数 12 点`，`state.special_degrees_list` 为 12 条（首条 `太阳
  黄经 238.922° 天蝎 28.922° 无`；另如 `月亮 黄经 246.701° 射手
  6.701° 陷度 慢病`）。
- 三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描无
  缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命十二锚点的古典特殊度数语义文本；每次本命视图
  重建计算一次（只查表，不调用星历），不进入每帧绘制；真实星历下启动
  到读取完成约 7.88 秒。
- 页面、盘种、视觉与截图不变；本视图不含解释文本、吉凶、落宫或页面。

## 来源与边界

- 特殊度数的三类表、0-based 度序号、星座换算与锚点顺序沿用
  [ADR-0190](0190-western-special-degrees.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0378](0378-app-house-cusp-antiscion-aspect-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
