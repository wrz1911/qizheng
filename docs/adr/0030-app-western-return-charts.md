# ADR-0030：应用接入西洋太阳/太阴返照盘

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：`qizheng.app` 的盘种菜单新增太阳返照、太阴返照；
  输入面板新增“返照目标时刻”第六字段并增高到 548；返照盘页面、视图
  模型、LAP/CLI 与真实快照均已接入。
- 范围：应用盘种/菜单、输入面板、返照视图与页面、LAP/CLI；依赖
  [ADR-0029](0029-western-return-moments.md) 的返照时刻与时间换算
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0018](0018-in-app-time-location-input.md)、
  [ADR-0029](0029-western-return-moments.md)
- 说明：新增的是盘种（太阳返照/太阴返照）而非盘内显示模式；每个盘种
  仍是单一整页浅色盘面，不增加主题或摘要/完整切换。
- 后续：[ADR-0032](0032-app-western-transit-chart.md) 将盘种菜单扩为五项、
  输入面板扩为七字段并加入流年双轮页；本 ADR 的返照字段与口径不变。

## 背景

ADR-0029 已提供 `western::find_return` 与 `ut1_jd_from_tdb`，但应用仍
只显示七政四余与西洋本命盘。返照盘还需要：

- 用户可选择的返照盘种类（太阳/太阴）；
- 一个目标时刻来指定要查看哪一年的太阳返照或哪一月的太阴返照；
- 返照图、本命/返照时间的可读显示与验证路径。

应用已有 `盘种` 菜单（libliui `MenuButton`+`Menu`）和固定“时间/地点”
输入面板；本轮复用它们，不新建页面框架或自定义菜单。

## 决定

1. `ChartKind` 增加 `WesternSolarReturn`（太阳返照）与
   `WesternLunarReturn`（太阴返照）。盘种菜单固定顺序为：
   七政四余、西洋占星、太阳返照、太阴返照；LAP/CLI 标识为
   `qizheng`、`western`、`solar-return`、`lunar-return`。`--chart-kind`
   接受这些标识与中文名；`chart.set_kind` 使用同一解析。
2. 输入面板增加第六个文本框“返照目标时刻（仅返照盘；留空取下一返照）”，
   使用与星盘时刻相同的 `YYYY-MM-DDTHH:MM:SS` 格式和 UTC/UT1 基准；
   面板高度 540×486 → 540×548，宫制/昼夜、提示与按钮相应下移。
   `ChartInputDraft/Current/Parsed` 增加返照目标字段；格式错误显示
   “返照目标时刻格式无效：…”，换算错误显示“返照目标换算失败：…”，
   两者都保持面板打开。目标留空为合法，表示取本命时刻后的下一次
   返照（太阳约 365.24 天、太阴约 27.32 天）。
3. 视图层新增 `make_western_return_view_model(provider, natal_request,
   body, optional target_jd_tdb)`：
   - 用当前星盘时刻作为本命时刻与本命黄经；`target` 为空时取本命加
     平均太阳年/恒星月，目标前后搜索 3 天，恰在下一返照附近；
   - 目标非空时按用户输入的目标，前后搜索 30 天；找不到返照时该返照
     页面不可用（页面上有“目标前后 30 天内需有返照”的提示）；
   - 用 `find_return` 得返照 TDB，再用 `tt_jd_from_tdb`/`ut1_jd_from_tdb`
     得 TT/UT1，构造 `western::ChartRequest` 并通过本命视图构建器生成
     返照图；
   - 标题为“太阳返照”或“太阴返照”，副标题“返照盘 · 宫制”；在该
     页面左栏“说明”下方增加“返照”块，显示本命、返照、目标（均为
     UT1 民用时）与“相差”天数，目标留空时再加“说明 目标留空，取下一返照”。
4. 时间层新增 `civil_from_ut1_jd` 供返照信息显示：UT1 儒略日经 tyme
   转为民用时（秒取整到最近整数秒），非有限或年份超出 1..3000 返回错误。
   它不是 UTC 转换，也不处理闰秒；返照行中的时间明确标注“UT1”。
5. 两个返照盘在启动时按默认“下一返照”构建；时间/地点面板应用后与
   本命盘一起重建。切换盘种不改变已提交的时间/地点/目标。七政四余
   键盘快捷键只在七政盘种生效；返照盘没有额外页内快捷键。
6. LAP 增加 `chart_menu.solar_return`、`chart_menu.lunar_return`、
   `input.return_target`、`state.return_target_text`、
   `state.solar_return`、`state.lunar_return` 与 `input_focus` 的
   `return_target`；`state.chart_kind` 使用四项稳定标识。
   不新增 `--return-target` 命令行选项；目标由面板填写，CLI 启动的返照盘
   使用默认下一返照。
7. 本轮不实现流年、推运、合盘等其余西洋盘种；不改变返照时刻算法或已有
   七政四余界面。

## 后果

- 应用可在四种盘种间切换；选择返照盘后立即显示默认下一返照，填写目标
  后显示指定目标附近的返照盘；
- 返照页面复用本命盘的轮盘、表格与说明，只增加标题和“返照”信息块；
  正常本命盘与七政四余页面不显示返照信息行；
- 面板更高（548 逻辑像素），在默认 1620×880 与最小 1280×720 窗口中
  仍位于顶栏下方；
- 用户提供的目标必须在返照前后 30 天内；这不是任意日期的下一返照搜索。
  若需要“目标年份任意日期都取最近返照”，应由后续 ADR 明确放宽搜索
  月数/窗口后再改；
- 返照信息把本命/返照/目标统一显示为 UT1 民用时，同时页脚仍保留
  TDB/UT1/TT 儒略日；UTC 民用时的正式显示仍需时间层提供反向 UTC 转换。

## 参考

- [WESTERN.md](../WESTERN.md)、[APP.md](../APP.md)、[LAP.md](../LAP.md)；
- [shell.hpp](../../app/src/shell.hpp)、[shell.cpp](../../app/src/shell.cpp)、
  [western_view_model.hpp](../../app/src/western_view_model.hpp)、
  [western_view_model.cpp](../../app/src/western_view_model.cpp)、
  [western_page.cpp](../../app/src/western_page.cpp)、
  [chart_input.cpp](../../app/src/chart_input.cpp)、
  [main.cpp](../../app/src/main.cpp)、
  [time.hpp](../../include/qizheng/time.hpp)、
  [time.cpp](../../src/ephemeris/time.cpp)、
  [app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0018](0018-in-app-time-location-input.md)、
  [ADR-0029](0029-western-return-moments.md)。
