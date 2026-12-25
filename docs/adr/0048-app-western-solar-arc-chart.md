# ADR-0048：应用接入西洋太阳弧角双轮盘

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：`ChartKind` 增加 `WesternSolarArc`，盘种菜单扩为
  九项（太阳弧角，LAP/CLI 标识 `solar-arc`）；视图模型
  `make_western_solar_arc_view_model` 与双轮页面已实现；输入面板第七字段
  改为流年/推运/太阳弧共享目标时刻；LAP 增加 `chart_menu.solar_arc` 与
  `state.solar_arc`；`qizheng.app`、真实 LAP 与截图验证通过。
- 范围：应用盘种枚举/菜单、视图模型、圆盘与表格绘制、输入字段标签、LAP
  与文档；不改太阳弧领域公式、次限推运/流年/返照/关系/组合盘语义，不增加
  面板字段或显示模式
- 承接：[ADR-0047](0047-western-solar-arc.md)、
  [ADR-0032](0032-app-western-transit-chart.md)、
  [ADR-0039](0039-app-western-relationship-chart.md)
- 说明：太阳弧角是第 9 个盘种；它复用次限压缩率与共享目标时刻，但不重算
  推进时刻的整张盘，而是按“本命黄经 + 太阳弧”画方向十曜。

## 背景

ADR-0047 已实现太阳弧角方向领域（`build_solar_arc_chart`），但应用尚未
接入。Java 版 `ChartMode` 中太阳弧角（`SOLAR_ARC_MODE`）与流年、主限同属
双轮模式，不是次限推运那样的单轮模式；内圈本命、外圈方向、宫位按本命
宫头。项目现有流年页已采用同样的双轮框架，因此太阳弧角可直接复用共享
目标时刻、双轮圆盘与右侧相位/十曜表格，不需要新的面板。

## 决定

1. 盘种与入口：
   - `ChartKind` 追加 `WesternSolarArc`，标签“太阳弧角”，稳定标识
     `solar-arc`，菜单顺序追加到第 9 项（位于关系盘之后）；
   - 命令行 `--chart-kind` 接受 `solar-arc`/`solar_arc`/`solararc` 与
     “太阳弧”“太阳弧角”；LAP 菜单对象为 `chart_menu.solar_arc`；
   - 顶部盘种按钮与命中矩形由 `kChartKindCount` 自动扩展为九项。
2. 共享目标时刻：输入面板保持 540×610、七个字段，第七字段标签改为
   “流年/推运/太阳弧目标时刻（留空取星盘时刻）”；仍由 UTC/UT1 基准与
   同一解析/校验函数处理。留空表示目标取星盘时刻（太阳弧 0、方向十曜
   等于本命十曜）；非空时把其 TDB 传给领域函数。目标早于本命时太阳弧
   视图构建失败，该页显示不可用；不提供逆向太阳弧。
3. 视图模型 `make_western_solar_arc_view_model(provider, natal_request,
   target)`：
   - 先以 `make_western_view_model` 建本命视图并保留其 `Chart`（内圈、
     宫头、角度与宫位均为本命）；再用 `western::build_solar_arc_chart`
     求方向；
   - 标题“太阳弧角”、副标题“太阳弧方向 · 宫制”；`solar_arc_bodies`
     按 `kBodyOrder` 保存方向十曜（黄经/星座度数/本命宫位，速度固定
     “—”、逆行 false）；`solar_arc_aspects` 文本以“弧”开头（如
     “弧月→日 冲相 179.5°/0.5°”），`solar_arc_lines` 保留方向→本命
     连线星体对与相位类型；
   - `solar_arc_rows` 依次为“本命/目标/推进 UT1 民用时、年龄（三位小数
     年）、太阳弧（三位小数度）”，目标留空时追加“说明 目标时刻留空，
     取星盘时刻”；`solar_arc_deg` 保存数值弧；
   - 推进 UT1/TT 由领域返回的推进 TDB 显式换算；年龄为 0 时沿用本命
     UT1/TT；页脚按本命/目标/推进 TDB 与推进 UT1/TT 显示。
4. 页面绘制：
   - 圆盘为双轮：内圈本命、外圈太阳弧方向十曜；星座、宫头、上升/中天、
     宫数与落宫参照均取本命盘；中心只画方向十曜→本命十曜相位（零长度
     自合相不画线）；不画方向自身宫头/角度或方向星体之间相位；
   - 左侧复用“本命盘面/本命十二宫宫头/说明”并新增“太阳弧”信息块；
     说明写明内圈本命、外圈方向、宫位按本命、太阳弧=推进太阳−本命太阳
     （次限压缩）、方向=本命黄经+太阳弧且不重算速度；
   - 右侧为“太阳弧十曜”（本命宫位、速度“—”）与“太阳弧相位”（方向→
     本命，实际角距/容许度；超过 48 条改三列并压缩行高）；
   - 太阳弧不可用时显示“太阳弧盘当前不可用，请检查目标时刻、地点与宫制。”
5. LAP/状态：
   - 新增 `chart_menu.solar_arc` 菜单对象；`state.solar_arc` 按行拼接
     （`本命 UT1 … · 目标 UT1 … · 推进 UT1 … · 年龄 … 年 · 太阳弧 …°`，
     目标留空时追加说明）；不可用时为空；
   - `chart.set_kind` 接受 `solar-arc`；状态 `chart_kind` 为其稳定标识，
     `chart_kind_label` 为“太阳弧角”。
6. 测试：
   - `qizheng.app` 核对 9 项菜单标签/选中标志与第 9 项点击切换；太阳弧
     空目标（标题/副标题、弧 0、方向十曜与本命一致、相位与领域条数一致、
     说明）、30 年目标（年龄 30.000、太阳弧 28.500°、方向十曜黄经/本命
     宫位/速度“—”、相位与领域对照）以及目标早于本命/非有限目标失败；
   - 真实 LAP：以 `solar-arc` 启动、九项菜单含 `chart_menu.solar_arc`、
     初始 `state.solar_arc`、共享目标 2055-08-01 后目标/推进/年龄/太阳弧、
     目标格式错误、目标早于本命时不可用与清空恢复默认，并抓取九项菜单与
     双轮太阳弧页截图。

## 后果

- 应用现有九个盘种；盘种菜单与菜单截图更新为九项。流年、推运、返照、
  组合盘与关系盘页面的布局/数据不变；输入面板只改第七字段标签，不含
  新字段或新浮层。
- 太阳弧页显示方向自身的星座度数与本命宫位，但方向的速度、方向自身
  宫位/角度与方向星体间相位仍不在领域与界面范围；不提供日期范围搜索、
  相位过滤或逆向太阳弧。后续若扩展这些能力，应另立 ADR 并同步领域与
  页面。
- README、APP、WESTERN、LAP 与 AGENTS 的边界、测试与 LAP 对象同步更新；
  旧 ADR 只保留其当时状态的描述。

## 参考

- [APP.md](../APP.md)、[LAP.md](../LAP.md)、[WESTERN.md](../WESTERN.md)、
  [README.md](../../README.md)、[AGENTS.md](../../AGENTS.md)；
- [shell.hpp](../../app/src/shell.hpp)、[shell.cpp](../../app/src/shell.cpp)、
  [main.cpp](../../app/src/main.cpp)、
  [western_view_model.hpp](../../app/src/western_view_model.hpp)、
  [western_view_model.cpp](../../app/src/western_view_model.cpp)、
  [western_page.cpp](../../app/src/western_page.cpp)、
  [app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0047](0047-western-solar-arc.md)、
  [ADR-0032](0032-app-western-transit-chart.md)、
  [ADR-0039](0039-app-western-relationship-chart.md)。
