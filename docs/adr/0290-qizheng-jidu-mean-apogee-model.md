# ADR-0290：七政计都取月远地点流派（`JiduModel::MeanApogee`）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`JiduModel` 末尾追加 `MeanApogee`；
  `build_chart` 接受该值并把计都取为月球平均远地点（与月孛同度）、
  罗睺取其对宫；应用视图模型 footer 的计都文本追加“月远地点”；
  不新增星历、数据文件、依赖或页面
- 范围：`include/qizheng/chart.hpp`、`src/chart.cpp`、
  `app/src/view_model.cpp`、`tests/chart_test.cpp`、`docs/CHART.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`
- 承接：[ADR-0002](0002-four-remainders.md) 的四余口径（其中明确
  不实现“计都取月远地点（与月孛同度）”的历史流派）以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 3 节“计都取月远地点等
  流派开关 | 未实现”
- 决定：`JiduModel` 末尾追加 `MeanApogee`；该流派下计都 =
  `LunarPoints::mean_apogee_deg`（月孛也取该值，二者同度），罗睺 =
  计都对宫（+180°）；默认 `TrueNode` 与既有 `MeanNode` 结果不变

## 背景

七政四余中罗睺、计都为月球轨道与黄道的两个交点，月孛为月球轨道远地点
（ADR-0002）。历史流派中另有“计都取月远地点”的选项：Moira 的公开行为
说明其提供平均交点、计都取月远地点等选项；ADR-0002 采用“计都为升交点、
罗睺为其对宫”的默认方向，并在边界中写明“不实现计都取月远地点（与月孛
同度）的历史流派”。缺口清单第 3 节因此仍把“计都取月远地点等流派开关”
列为未实现。

本轮按该历史流派的字面口径补齐一个显式枚举值：计都取月平均远地点
（与月孛同度），罗睺为其对宫。它不改变默认，也不改变平均/真交点的
既有选项。

## 决定

1. 在 `qizheng/chart.hpp` 的 `JiduModel` 末尾追加 `MeanApogee`（不改
   既有 `TrueNode`/`MeanNode` 的枚举值与顺序）。
2. `build_chart`：
   - 校验允许 `TrueNode`、`MeanNode` 与 `MeanApogee` 三个值；
   - `MeanApogee` 时计都 = `lunar->mean_apogee_deg`，罗睺 = 计都 + 180°
     （归一到 `[0,360)`）；月孛仍取 `lunar->mean_apogee_deg`（与计都
     同度）；
   - 其余四余（紫气）与十曜、宫位、命身、限运路径不变；`ChartOptions`
     默认为 `TrueNode`。
3. 应用视图模型 `app/src/view_model.cpp` 的 footer 计都标签按模型给出
   “真交点”“平均交点”或“月远地点”；仅改文本内容，不改布局、颜色、
   页面或 LAP 字段。
4. 测试（`tests/chart_test.cpp`）：用桩 provider 以 `kJd`、时支戌、
   `JiduModel::MeanApogee` 构建，核对计都 = `kMeanApogee`、罗睺 =
   `kMeanApogee − 180°`、月孛 = `kMeanApogee`（同度），并保持既有
   `TrueNode`/`MeanNode` 与非法枚举（99）错误路径；
   三套构建、CTest、LAP 冒烟、文档链接与 `git diff --check` 全部通过。
5. 边界：不实现“真远地点”变体（月孛仍取平均远地点，与 ADR-0002 一致）、
   “计都/罗睺南北互换”、其他四余流派或月孛真近地点/真远地点切换；
   不修改默认四余、星历归约、其他盘种、界面布局或 LAP 语义。

## 后果

- 同一时刻的罗睺/计都会随 `JiduModel` 三值不同：默认真交点、平均交点、
  月远地点（与月孛同度）；应用 footer 会显示相应计都标签。
- 该流派是显式选项，不使用隐藏全局偏好；默认行为与 ADR-0002 一致。
- 未来如需“真远地点”“南北互换”等流派，应另立枚举/选项并补充定义与
  回归样本，不修改既有枚举值的含义。

## 来源与边界

四余定义、月孛取平均远地点与默认方向沿用
[ADR-0002](0002-four-remainders.md) 的公开行为说明与项目决定；
“计都取月远地点（与月孛同度）”是 ADR-0002 与缺口清单中已记录的公开
流派字面口径；本实现只改变计都/罗睺的黄经取值与显示标签，不复制第三方
代码、数据表或字符串。
