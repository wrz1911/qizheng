# ADR-0366：应用 al-Biruni 光线围困（六合/刑同相夹持）视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternAlBiruniRayBesiegementViewModel`，并在 `WesternViewModel` 中
  追加 `std::optional<WesternAlBiruniRayBesiegementViewModel>
  al_biruni_ray_besiegements`；新增
  `make_western_al_biruni_ray_besiegement_view_model(chart, options)`
  （默认 `AlBiruniRayBesiegementOptions{}`：夹持星对为凶星火星/土星，
  六合容许度 6°、刑容许度 7°）；`app/src/western_view_model.cpp` 调用
  `al_biruni_ray_besiegements(chart, options)`，生成目标、相位中文名、
  前/后夹持星与有向黄经差文本；`app/src/main.cpp` 在本命视图初始构建
  与每次重建后填充该字段，并新增只读 LAP 状态
  `state.al_biruni_ray_besiegements` 与
  `state.al_biruni_ray_besiegements_list`；不改变页面、盘种、菜单、
  布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0234](0234-western-al-biruni-ray-besiegement.md) 的
  al-Biruni 光线围困领域 API（`al_biruni_ray_besiegements(chart,
  options)`：按 al-Biruni《占星学入门》§500 的公开转述，目标前方与后方
  各有一颗夹持星以同一六合或刑成相；`options.pair` 默认火/土，可选金/木；
  六合、刑容许度默认 6°/7°，须有限、非负且分别小于 60°/90°；不要求
  同星座或最近邻，不检查入相/出相，不调用星历），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “古典参数”节 al-Biruni
  光线围困已有独立领域 API 而未接入应用的现状

## 背景

al-Biruni 光线围困领域 API 已由 ADR-0234 提供：
`al_biruni_ray_besiegements(chart, options)` 只读取 `Chart::bodies` 中
七古典行星的归一化黄经，不读取 `Chart::aspects`、速度、宫头、角度、
地点或地球定向，不调用星历。应用侧已有 al-Biruni 星座层面身体围困语义
视图，但 al-Biruni 光线围困仍无应用视图或 LAP；本轮沿用既有语义接入
做法，只做该视图及只读 LAP 状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternAlBiruniRayBesiegementViewModel`：
   `summary`、`entries`（按领域顺序的条目文本）与 `entries_text`
   （以 ` · ` 连接）；`WesternViewModel` 追加可选
   `al_biruni_ray_besiegements`。
2. 新增 `make_western_al_biruni_ray_besiegement_view_model(chart,
   options)`：以默认 `AlBiruniRayBesiegementOptions{}` 调用
   `al_biruni_ray_besiegements(chart, options)`，生成条目
   `太阳 六合 前 火星 5.221° 后 土星 4.456°`（目标、相位中文名、
   前/后夹持星与各自有向黄经差三位小数）；摘要为
   `al-Biruni 光线围困 N 条 · 凶星`（或 `· 吉星`）；失败时返回带
   `al-Biruni ray besiegement view` 上下文的错误。不依赖星历 provider、
   不修改 `Chart`、不改变既有视图字段。
3. 主程序在本命视图初始构建与每次重建后写入
   `WesternViewModel::al_biruni_ray_besiegements`（失败打印
   `al-Biruni 光线围困视图失败: …`）；只供只读 LAP 语义状态与测试
   使用。
4. LAP 新增只读 `state.al_biruni_ray_besiegements`（摘要）与
   `state.al_biruni_ray_besiegements_list`（条目连接文本）；本命视图
   缺失或失败时为空。
5. 本视图不含星座层面身体围困（另见 ADR-0365）、Sahl 光线围攻、
   围困干预、遏制、围攻虐待、入相/出相、救应/解除或页面；不改页面、
   盘种、布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用
  `al_biruni_ray_besiegements(chart)`，核对 `summary`、逐条条目文本与
  `entries_text`；负 `sextile_deg` 返回错误。
- 真实 LAP 读取 `state.al_biruni_ray_besiegements` =
  `al-Biruni 光线围困 0 条 · 凶星` 与
  `state.al_biruni_ray_besiegements_list` 空列表；启动到读取完成约
  7.97 秒。
- 应用测试专项 8.25 秒通过；三套构建、CTest 与文档校验按里程碑流程
  执行。

## 后果

- 应用可经 LAP 读取本命七古典行星的 al-Biruni 光线围困目标、相位、
  前/后夹持星与有向黄经差；每次本命视图重建计算一次（只读黄经，不调用
  星历），不进入每帧绘制；真实星历下启动到读取完成约 7.97 秒。
- 页面、盘种、视觉与截图不变；本视图不含身体围困、Sahl 口径、入相/
  出相、围困干预、遏制、围攻虐待、救应/解除或页面。

## 来源与边界

- al-Biruni 光线围困的目标/夹持星对、同相位判定、容许度、取小规则与
  排序沿用
  [ADR-0234](0234-western-al-biruni-ray-besiegement.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0365](0365-app-al-biruni-besiegement-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
