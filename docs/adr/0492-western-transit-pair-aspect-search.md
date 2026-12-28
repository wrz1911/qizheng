# ADR-0492：西洋流年星体之间的精确相位搜索

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `TransitPairAspectEvent` 与
  `find_transit_pair_aspects(provider, first_body, second_body,
  start_jd_tdb, end_jd_tdb, options = {})`；`src/western.cpp` 实现；
  `tests/western_test.cpp` 与 `tests/chart_jpl_test.cpp` 增加测试；不改
  `Chart`、既有流年相位 API、应用视图、LAP、页面或盘种
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、数据
  文件、依赖或页面
- 承接：[ADR-0050](0050-western-transit-range-search.md) 的流年范围搜索
  与 `TransitSearchOptions`，以及
  [ADR-0487](0487-western-transit-angle-aspect-search.md)/
  [ADR-0490](0490-western-transit-house-cusp-aspect-search.md) 的流年固定
  黄经目标搜索模式（目标生成、根搜索、排序与去重）

## 背景

`find_transit_aspects`、`find_transit_angle_aspects` 与
`find_transit_house_cusp_aspects` 都搜索流年星体对本命十曜、上升/中天或
十二宫头的相位；缺口清单仍列“流年星体之间的相位”。本轮新增两颗流年
星体之间的精确相位范围搜索，按相对黄经求根，不读取本命盘。

## 决定

1. 新增 `TransitPairAspectEvent`：`jd_tdb`、`first_body`、`second_body`、
   `kind`、`exact_angle_deg`、`first_longitude_deg`、
   `second_longitude_deg`、`separation_deg`、`orb_deg`。
2. 新增 `find_transit_pair_aspects`，复用 `TransitSearchOptions`
   （`step_days` 默认 `0.5`、须为正且不超过 `1.0` 天；`max_events` 默认
   `1024`、须为正；`aspect_orbs` 默认五项主相位，次相位字段显式赋值非负
   后加入）与根搜索：对 `first_body - second_body` 的相对黄经按已启用
   相位生成目标，0°/180° 各一个目标、其余角度各两个带符号目标；相对
   黄经按每个采样点 `std::remainder(lon_first - lon_second, 360)` 的差
   展开，区间内跨越目标整数圈时二分细化；不按容许度截断，`orb_deg` 为
   根求解残差。
3. 两颗星都只支持 `kBodyOrder` 十曜且须不同；不读取本命盘、`Chart`、
   角度或宫头。事件按 `jd_tdb` 升序、同一时刻按 `kind` 排序，同一
   `kind` 在 `1e-5` 天内去重，逆行回摆多次过境分别列出；`separation_deg`
   为双向归一化黄经的最短角距。
4. 错误带 `transit pair search` 上下文：非有限区间、倒置、`step_days`
   非正或大于 `1.0`、`max_events = 0`、容许度非法、不受支持或相同星体、
   provider 失败或非有限黄经、相对黄经单步达到 180°、事件数超过
   `max_events`（`transit pair search exceeded max_events`）。
5. 不新增对本命星体/角点/宫头的相位（分别由既有流年 API 提供）、流年
   自身角度/宫位、按容许度筛选、应用视图、LAP 状态或页面；不改既有
   API 行为。

## 边界

不生成或修改 `Chart`，不调用 `build_transit_chart`；每次采样与事件时刻
独立调用 provider；不新增星历、数据或依赖。

## 验证

- 桩 provider（太阳 42°、0.95°/日；月亮 193°、13.2°/日；30 天）：8 个
  精确事件（按时间顺序为冲相、拱相、刑相、六合、合相、六合、刑相、拱相），
  逐条核对时间、双向黄经、角距与残差；启用半六合后 10 条并含 2 条半六合；
  0.25 天步长一致、零长度区间为空，以及步长上限、零步长、`max_events`、
  倒置区间、不支持的星体、同体、负容许度与 provider 失败；
  `qizheng.western` 2.17 秒通过。
- 真实 DE440s（太阳—月亮 60 天）：逐事件独立重算双向黄经、角距与根残差
  （阈值 `1e-4°`），核对升序、同一时刻按 `kind` 排序且无重复；启用
  `semi_sextile_deg = 2.0` 后出现半六合事件；零步长、步长超限、倒置区间、
  同体、`Body::Earth`、负容许度、`max_events = 1` 与 provider 失败返回
  错误；`qizheng.chart_jpl` 4.32 秒通过。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
