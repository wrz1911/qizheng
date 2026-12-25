# ADR-0034：应用接入西洋次限推运单轮盘

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：`qizheng.app` 增加“推运”盘种；盘种菜单扩为
  六项；输入面板仍为 540×610、七个字段，原“流年时刻”升级为流年/推运
  共享“目标时刻”；推运单轮页面、视图模型、LAP/CLI 与真实 LAP 抓图
  均已接入。
- 范围：应用盘种/菜单、输入目标时刻、推运视图与单轮页面、LAP/CLI；
  依赖 [ADR-0033](0033-western-secondary-progression.md) 的次限推运时间键
- 承接：[ADR-0018](0018-in-app-time-location-input.md)、
  [ADR-0031](0031-western-transit-domain.md)、
  [ADR-0032](0032-app-western-transit-chart.md)、
  [ADR-0033](0033-western-secondary-progression.md)
- 后续：[ADR-0044](0044-western-converse-progression.md) 让应用以
  `allow_converse=true` 支持目标早于本命的逆向次限推运；目标早于本命
  不再使推运页不可用，负年龄显示“（逆向）”。
- 后续：[ADR-0049](0049-app-progression-double-wheel.md) 把推运页扩为
  本命/推运双轮与推运→本命相位；推运时刻重建宫位/角度的口径保留，
  原“不显示本命内圈或本命→推运相位”的表述只代表当时状态。
- 说明：推运是独立盘种，不是流年或本命页的显示模式；每个盘种仍保持单一
  整页浅色、信息常显，不增加主题或摘要/完整切换。

## 背景

ADR-0033 已提供 `western::secondary_progression_moment`，但应用仍只有
七政四余、西洋本命、太阳返照、太阴返照与流年五个盘种。推运页还需要：

- 一个目标日期输入；推运的目标是“要推运到哪一天”，不同于本命时刻；
- 一个单轮推运盘：在推运时刻按本命地点和宫制重新计算十曜、宫位、
  上升/中天与相位；
- 可读的本命/目标/推运 UT1 时间与年龄，以及错误边界。

应用已有一个供流年使用的“目标时刻”文本框。Java 版 `TransitDialog`
同样用一个日期字段服务多个时间类技术；公开 API 也把推运日期视为真实
世界日期。因此本轮把原“流年时刻”升级为流年/推运共享的“目标时刻”，
不增加第八个字段，面板保持 540×610。

## 决定

1. `ChartKind` 增加 `WesternProgression`，中文标签“推运”，LAP/CLI 标识
   `progression`；菜单顺序为七政四余、西洋占星、太阳返照、太阴返照、
   流年、推运。`--chart-kind progression` 与中文“推运”使用同一解析。
2. 输入面板第七个字段改为“流年/推运目标时刻（仅流年/推运盘；留空取
   星盘时刻）”；`ChartInputDraft/Current/Parsed` 的字段统一改名为
   `target_time*`。该时刻使用与星盘时刻相同的格式和 UTC/UT1 基准，
   流年盘把它作为流年时刻，推运盘把它作为推运目标日期。格式/换算错误
   统一显示“目标时刻格式无效：…”/“目标时刻换算失败：…”，保持面板
   打开。
3. LAP 对应改名为 `input.target_time`、`state.target_time_text` 与焦点
   `target_time`；`chart_menu.progression` 与 `state.progression` 为新增
   节点。`state.chart_kind` 的稳定标识增加 `progression`。启动时目标
   留空，流年与推运都取星盘时刻。
4. 视图模型新增 `make_western_progression_view_model(provider,
   natal_request, optional<WesternTargetMoment> target)`：
   - 目标为空时取星盘时刻（年龄 0、推运盘等于本命盘）；非空时用
     `secondary_progression_moment` 求推进 TDB 与年龄；目标早于本命时
     返回错误，推运页显示不可用说明；
   - 用 `tt_jd_from_tdb`/`ut1_jd_from_tdb` 把推进 TDB 换算为 TT/UT1，
     以本命地点与现有宫制构造 `ChartRequest`，调用 `build_chart` 重建
     完整单轮推运盘（十曜、行星速度/逆行、宫位、上升/中天、相位）；
   - 标题为“推运”，副标题为“次限推运 · 宫制”；左侧“推运”块显示
     本命、目标、推运 UT1 民用时与年龄（三位小数年）；目标留空时追加
     “说明 目标时刻留空，取星盘时刻”；
   - 页脚同时列出本命、目标、推运 TDB 与推运 UT1/TT；
   - 目标年龄 0 且目标留空时，推进请求沿用本命的 UT1/TT，使推运盘与
     本命盘完全一致。
5. 推运页复用西洋单轮布局：标题/左侧信息分别为“推运盘面”“推运十二宫
   宫头”“说明”“推运”，右侧为“推运十曜”与“推运相位”；说明写明
   “次限：1 天 = 1 回归年（365.2422 天）”及“推运盘按推运时刻与出生
   地点重算宫位、角度”。本轮只显示推运盘自身的相位表，不显示本命
   内圈/推运双轮或本命→推运相位。
6. LAP 验证使用流年/推运共享的 `input.target_time`：推运盘从默认年龄 0
   开始，填写目标日期后更新 `state.progression` 的本命/目标/推运 UT1
   与年龄；非法格式保持面板；目标早于本命时推运视图为空、推运页显示
   不可用；清空后恢复年龄 0。真实快照核对单轮推运盘、推运信息行与
   页脚。

## 后果

- 应用现在有六个盘种：七政四余、西洋本命、太阳返照、太阴返照、流年、
  推运；输入面板仍为七个文本字段、540×610，不因新增推运而增高；
- 流年与推运共享一个目标时刻，切换盘种时目标值保留；流年目标可早于
  星盘时刻，推运目标早于星盘时刻则推运页不可用；
- 推运盘为单轮，不显示本命内圈、本命→推运相位或本命相位；需要本命
  信息时使用西洋本命页；
- 本轮不实现逆向推运、主限、太阳弧角、推运日期范围搜索或推运与
  本命双轮；这些保留后续 ADR；
- 原有 `input.transit_time`/`state.transit_time_text` 由共享目标字段
  的 `input.target_time`/`state.target_time_text` 取代；相关 LAP 文档与
  测试同步更新。

## 参考

- [WESTERN.md](../WESTERN.md)、[APP.md](../APP.md)、[LAP.md](../LAP.md)、
  [ADR-0033](0033-western-secondary-progression.md)、
  [ADR-0032](0032-app-western-transit-chart.md)；
- [shell.hpp](../../app/src/shell.hpp)、[shell.cpp](../../app/src/shell.cpp)、
  [chart_input.hpp](../../app/src/chart_input.hpp)、
  [chart_input.cpp](../../app/src/chart_input.cpp)、
  [western_view_model.hpp](../../app/src/western_view_model.hpp)、
  [western_view_model.cpp](../../app/src/western_view_model.cpp)、
  [western_page.cpp](../../app/src/western_page.cpp)、
  [main.cpp](../../app/src/main.cpp)、[app_test.cpp](../../app/tests/app_test.cpp)；
- Java 版次限推运类型与单轮模式语义（仅查阅，不复制）：
  [ChartMode.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/ChartMode.java)、
  [TransitDialog.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/moira/TransitDialog.java)。
