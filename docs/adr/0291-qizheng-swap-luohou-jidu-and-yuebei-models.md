# ADR-0291：七政罗睺/计都南北互换与月孛真/平远地点选项

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`ChartOptions` 追加 `bool swap_luohou_jidu`
  与 `YuebeiModel yuebei_model`；新增 `YuebeiModel { MeanApogee,
  TrueApogee }`；`build_chart` 按这两个选项求罗睺/计都方向与月孛远地点；
  不新增星历、数据文件、依赖或页面，不修改应用界面或 LAP
- 范围：`include/qizheng/chart.hpp`、`src/chart.cpp`、
  `tests/chart_test.cpp`、`docs/CHART.md`、`docs/THIRD-PARTY-GAP.md`、
  `README.md`、`AGENTS.md`
- 承接：[ADR-0002](0002-four-remainders.md) 的四余口径（其中明确未实现
  “计都/罗睺南北互换”与瞬时远地点月孛）、
  [ADR-0290](0290-qizheng-jidu-mean-apogee-model.md) 的计都远地点模型，
  以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 3 节
  “计都取月远地点等流派开关”
- 决定：新增显式的 `swap_luohou_jidu`（默认 false）与 `YuebeiModel`
  （默认 `MeanApogee`）；`swap_luohou_jidu` 只交换罗睺与计都，月孛模型
  独立于 `jidu_model` 与互换选项；默认结果不变

## 背景

ADR-0002 采用“计都为升交点（真/平可选）、罗睺为其对宫、月孛取月球
平均远地点”的默认口径，并明确未实现“计都/罗睺南北互换”以及“月孛
瞬时/真远地点”的流派选项。ADR-0290 补齐了“计都取月远地点”模型；
缺少的其余两个流派开关只涉及已由 provider 提供的交点与远地点黄经，
不需要新星历或数据，可以在 `ChartOptions` 上显式补齐。

## 决定

1. 在 `qizheng/chart.hpp` 新增：
   - `enum class YuebeiModel { MeanApogee, TrueApogee };`（默认
     `MeanApogee` 与 ADR-0002 一致）；
   - `ChartOptions::swap_luohou_jidu`（默认 `false`）：`false` 时按
     `jidu_model` 所得点作为计都、罗睺为其对宫；`true` 时罗睺取该点、
     计都为其对宫；只交换罗睺与计都，不影响月孛、紫气；
   - `ChartOptions::yuebei_model`（默认 `MeanApogee`）：`MeanApogee` 取
     `LunarPoints::mean_apogee_deg`（原口径），`TrueApogee` 取
     `LunarPoints::true_apogee_deg`（月球瞬时/密切远地点）。它独立于
     `jidu_model` 与互换选项：`jidu_model == MeanApogee` 时计都仍取平均
     远地点，月孛由 `yuebei_model` 单独决定（默认下二者同度）。
2. `build_chart`：
   - 校验 `yuebei_model` 为已知枚举值（99 等非法值返回
     `unsupported Yuebei model`）；`swap_luohou_jidu` 为 bool，无需校验；
   - 按上述规则计算罗睺、计都、月孛黄经，再经 `position_from_longitude`
     求宿度与宫支；其余十曜、紫气、命宫命度、身宫、限运均不变；
   - 默认 `TrueNode` + `swap=false` + `MeanApogee` 的输出与 ADR-0002
     完全一致。
3. 应用与接口：应用视图模型不提供这两个新选项的界面控件，也不修改
   footer、页面、LAP 字段或视觉；调用方可经 `ChartOptions` 显式使用。
4. 测试（`tests/chart_test.cpp`，桩 provider）：
   - `swap_luohou_jidu = true`（默认 `TrueNode`）：罗睺 = `kTrueNode`、
     计都 = `kTrueNode − 180°`、月孛 = `kMeanApogee`；
   - `yuebei_model = TrueApogee`：月孛 = `kTrueApogee`（桩的
     `true_apogee_deg = 0°`），罗睺/计都仍为默认真交点方向；
   - 组合 `MeanApogee + swap + TrueApogee`：罗睺 = `kMeanApogee`、
     计都 = `kMeanApogee − 180°`、月孛 = `kTrueApogee`；
   - 非法 `YuebeiModel(99)` 返回错误；既有真/平/远地点计都与非法
     `JiduModel` 测试继续通过。
5. 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档相对
   链接扫描无缺失，`git diff --check` 通过。

## 后果

- 七政四余的历史流派选项从“真/平交点 + 月远地点计都”扩展到“南北
  互换与月孛真/平远地点”；默认结果与既有 ADR 保持，开关必须显式传入。
- 未实现：年界化九限等其他远地点/交点变体、月孛以外四余的流派选项、
  应用选择器与 LAP 状态接入。
- `ChartOptions` 布局与 `chart.hpp` 公共枚举随之扩展（源码兼容）。

## 来源与边界

四余定义、默认方向与月孛平均远地点沿用
[ADR-0002](0002-four-remainders.md)；“计都/罗睺南北互换”与“月孛真远
地点”为 ADR-0002 与缺口清单记录的公开历史流派口径，`true_apogee_deg`
已由既有月球点模型（ADR-0220）提供；本实现只改变四余黄经取值与校验，
不复制第三方代码、数据表或字符串。
