# ADR-0367：应用围困干预（Porphyry 第三星光线）视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternEnclosureInterventionViewModel`，并在 `WesternViewModel` 中
  追加 `std::optional<WesternEnclosureInterventionViewModel>
  enclosure_interventions`；新增
  `make_western_enclosure_intervention_view_model(chart, options)`（默认
  `EnclosureInterventionOptions{}`：夹持星对为凶星火星/土星，干预容许度
  7°）；`app/src/western_view_model.cpp` 调用
  `enclosure_interventions(chart, options)`，经 `aspect_name` 生成目标、
  干预星、相位中文名、光线落点黄经、有向偏移与绝对偏差文本；
  `app/src/main.cpp` 在本命视图初始构建与每次重建后填充该字段，并新增
  只读 LAP 状态 `state.enclosure_interventions` 与
  `state.enclosure_interventions_list`；不改变页面、盘种、菜单、布局、
  绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0235](0235-western-enclosure-interventions.md) 的围困干预
  领域 API（`enclosure_interventions(chart, options)`：按 Porphyry 传统
  “第三颗星向目标中间度数投射光线”规则，干预星以合/六合/刑/拱/冲五
  主要相位的光线落入目标两侧 `orb_deg`（默认 7°）区间；`pair` 默认
  火/土，可选金/木；不判定围困本身、不限定干预星为吉星、不评分、不
  调用星历），以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “古典
  参数”节围困干预已有独立领域 API 而未接入应用的现状

## 背景

围困干预领域 API 已由 ADR-0235 提供：`enclosure_interventions(chart,
options)` 对每颗目标（`pair` 夹持星之外的五颗古典行星）与每颗干预星
（除目标与两颗夹持星之外的古典行星）检查五主要相位，把光线落点、
从目标到落点的有向偏移与绝对偏差记为一次干预；只读取 `Chart::bodies`
中七古典行星的归一化黄经，不读取 `Chart::aspects`、速度、宫头、角度、
地点或地球定向，不调用星历。应用侧已有 al-Biruni 围合与光线围困等
语义视图，但围困干预仍无应用视图或 LAP；本轮沿用既有语义接入做法，
只做该视图及只读 LAP 状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternEnclosureInterventionViewModel`：
   `summary`、`entries`（按领域顺序的条目文本）与 `entries_text`
   （以 ` · ` 连接）；`WesternViewModel` 追加可选
   `enclosure_interventions`。
2. 新增 `make_western_enclosure_intervention_view_model(chart, options)`：
   以默认 `EnclosureInterventionOptions{}`（`pair` 凶星、`orb_deg` 7°）
   调用 `enclosure_interventions(chart, options)`，生成条目
   `太阳 水星 合相 干预 落点 237.485° 偏移 -1.437° 容许 1.437°`
   （目标、干预星、相位中文名、`干预`、落点黄经、从目标到落点的有向
   偏移与绝对偏差，均三位小数；偏移正为前方、负为后方）；摘要为
   `围困干预 N 条 · 凶星`（或 `· 吉星`）；失败时返回带
   `enclosure intervention view` 上下文的错误。不依赖星历 provider、
   不修改 `Chart`、不改变既有视图字段。
3. 主程序在本命视图初始构建与每次重建后写入
   `WesternViewModel::enclosure_interventions`（失败打印
   `围困干预视图失败: …`）；只供只读 LAP 语义状态与测试使用。
4. LAP 新增只读 `state.enclosure_interventions`（摘要）与
   `state.enclosure_interventions_list`（条目连接文本）；本命视图缺失
   或失败时为空。
5. 本视图不含围困判定（由夹宫、吉星围合、光线围攻、al-Biruni 围合与
   光线围困视图提供）、遏制（ADR-0236）、围攻虐待（ADR-0237）、
   入相/出相、评分、干预星吉凶筛选或页面；不改页面、盘种、布局、绘制
   或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用
  `enclosure_interventions(chart)`，核对 `summary`、逐条条目文本与
  `entries_text`；负 `orb_deg` 返回错误。
- 真实 LAP 读取 `state.enclosure_interventions` = `围困干预 6 条 · 凶星`
  （太阳/水星/木星之间的合相与拱相干预，首条
  `太阳 水星 合相 干预 落点 237.485° 偏移 -1.437° 容许 1.437°`）与
  `state.enclosure_interventions_list` 6 条；启动到读取完成约 8.00 秒。
- 应用测试专项 8.12 秒通过；三套构建、CTest 与文档校验按里程碑流程
  执行。

## 后果

- 应用可经 LAP 读取本命七古典行星的围困干预目标、干预星、相位、
  落点黄经、有向偏移与绝对偏差；每次本命视图重建计算一次（只读黄经，
  不调用星历），不进入每帧绘制；真实星历下启动到读取完成约 8.00 秒。
- 页面、盘种、视觉与截图不变；本视图不含围困判定、遏制、围攻虐待、
  入相/出相、评分或页面。

## 来源与边界

- 围困干预的目标/干预星集合、五主要相位、容许度、取小规则与排序沿用
  [ADR-0235](0235-western-enclosure-interventions.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0366](0366-app-al-biruni-ray-besiegement-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
