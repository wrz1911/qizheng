# ADR-0032：应用接入西洋流年双轮盘

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：`qizheng.app` 增加“流年”盘种；菜单扩为
  七政四余、西洋占星、太阳返照、太阴返照、流年五项；输入面板扩为
  540×610、七个文本字段（新增“流年时刻”）；双轮页面、视图模型、
  LAP/CLI 与真实快照均已接入。
- 范围：应用盘种/菜单、输入面板、流年视图与双轮页面、LAP/CLI；
  依赖 [ADR-0031](0031-western-transit-domain.md) 的流年叠盘领域
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0018](0018-in-app-time-location-input.md)、
  [ADR-0030](0030-app-western-return-charts.md)、
  [ADR-0031](0031-western-transit-domain.md)
- 说明：新增的是盘种（流年）而非盘内显示模式；流年页仍是单一整页浅色
  盘面，不增加主题、摘要或显示切换。

> 后续：[ADR-0034](0034-app-western-progression-chart.md) 把本 ADR 的
> 第七字段“流年时刻”升级为流年/推运共享的“目标时刻”，LAP 节点由
> `input.transit_time`/`state.transit_time_text`/焦点 `transit_time`
> 改名为 `input.target_time`/`state.target_time_text`/焦点
> `target_time`；盘种菜单同时扩为六项（新增“推运”）。本 ADR 描述的行为、字段语义与错误文案以“目标时刻”为准。

## 背景

ADR-0031 已提供 `western::build_transit_chart`，但应用仍只有七政四余、
西洋本命、太阳返照与太阴返照。流年页需要：

- 用户可选择的流年盘种；
- 一个流年时刻，使流年十曜叠加在本命盘上；
- 同时显示内圈本命与外圈流年、流年本命落宫、流年→本命相位，以及
  可读的流年时刻信息。

应用已有 `盘种` 菜单和固定输入面板；本轮复用它们。Java 版的流年类型是
dual ring mode 的起点；本项目采用其双轮流年语义，但流年十曜、相位与
星体位置仍使用本仓库代码与现有 JPL 星历，未复制 Java 实现、资源或表。

## 决定

1. `ChartKind` 增加 `WesternTransit`，中文标签“流年”，LAP/CLI 标识
   `transit`；菜单顺序为七政四余、西洋占星、太阳返照、太阴返照、流年。
   `--chart-kind transit` 与 `chart.set_kind` 使用同一解析；`--chart-kind`
   也接受中文“流年”。
2. 输入面板增加第七个文本字段“流年时刻（仅流年盘；留空取星盘时刻）”，
   使用与星盘时刻相同的 `YYYY-MM-DDTHH:MM:SS` 格式和 UTC/UT1 基准。
   面板高度 540×548 → 540×610；宫制、昼夜、提示与按钮相应下移。
   `ChartInputDraft/Current/Parsed` 增加流年时刻字段；空值合法，表示
   流年时刻取星盘时刻。格式错误显示“流年时刻格式无效：…”，换算错误
   显示“流年时刻换算失败：…”，两者都保持面板打开。
3. 视图模型新增 `make_western_transit_view_model(provider, natal_request,
   optional<WesternTransitMoment>)`：
   - 流年时刻为空时使用本命 JD（TDB/UT1/TT）；非空时使用面板换算出的
     TDB/UT1/TT；
   - 以本命请求构建本命盘，再以流年 TDB 调用
     `western::build_transit_chart`；标题为“流年”，副标题为
     “流年盘 · 宫制”；
   - 右侧十曜表使用流年十曜，宫位列显示流年星体落入的本命宫位；
     右侧相位表使用流年→本命相位，文本形如
     `流日→日 六合 61.5°/1.5°`；
   - 左栏“流年”块显示本命与流年的 UT1 民用时；流年时刻留空时追加
     “说明 流年时刻留空，取星盘时刻”；
   - 页脚同时列出本命与流年的 TDB/UT1/TT。
4. 流年页面在本命盘参照系上绘制双轮：星座、宫头和上升/中天仍取本命盘；
   内圈为本命十曜，外圈为流年十曜；中心只画流年→本命相位连线；
   左栏标题相应为“本命盘面”“本命十二宫宫头”，并说明内圈/外圈与
   相位口径。中心线不画零长度自合相；相位表仍完整列出该条记录。
   流年相位超过 48 条时相位表改为三列并压缩行高，保证全部相位在
   页脚上方显示，不折叠或截断。
5. 本轮不计算流年时刻自身的上升/中天与宫头，不在流年页显示本命自身
   相位表，不做流年日期范围搜索或流年星体之间的相位。本命自身的十曜表、
   本命相位表仍留在西洋本命页。
6. LAP 增加 `chart_menu.transit`、`input.transit_time`、
   `state.transit_time_text`、`state.transit` 与 `input_focus` 的
   `transit_time`；`state.chart_kind` 为五个稳定标识。不新增
   `--transit-time` 命令行选项；流年时刻由面板填写，启动时留空取
   星盘时刻。
7. 应用提交时与七政、本命、返照视图一起重建流年视图；流年排盘失败时
   保留其他盘种并显示流年不可用说明。切换盘种不改变已提交的时间、
   地点、宫制、返照目标或流年时刻。

## 后果

- 应用有五个盘种页面；流年页以本命宫头为参照系，双轮展示本命与流年
  十曜，右侧展示流年十曜与流年→本命相位；
- 流年默认与星盘时刻相同，可用面板“流年时刻”指定其他时刻；面板高度
  610 在默认 1620×880 与最小 1280×720 窗口中仍位于顶栏下方；
- 流年页不显示本命自身相位表，也不显示流年自身的上升/中天/宫位；
  需要完整本命相位时使用西洋本命页；
- 日期范围搜索、流年星体间相位和流年角度仍待后续；这些限制不影响
  ADR-0031 已实现的流年星体、本命落宫与流年→本命相位。

## 参考

- [WESTERN.md](../WESTERN.md)、[APP.md](../APP.md)、[LAP.md](../LAP.md)、
  [ADR-0031](0031-western-transit-domain.md)；
- [shell.hpp](../../app/src/shell.hpp)、[shell.cpp](../../app/src/shell.cpp)、
  [chart_input.hpp](../../app/src/chart_input.hpp)、
  [chart_input.cpp](../../app/src/chart_input.cpp)、
  [western_view_model.hpp](../../app/src/western_view_model.hpp)、
  [western_view_model.cpp](../../app/src/western_view_model.cpp)、
  [western_page.cpp](../../app/src/western_page.cpp)、
  [main.cpp](../../app/src/main.cpp)、[app_test.cpp](../../app/tests/app_test.cpp)；
- Java 版流年类型与双轮语义参考（仅查阅，不复制）：
  [ChartMode.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/ChartMode.java)、
  [TransitDialog.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/moira/TransitDialog.java)。
