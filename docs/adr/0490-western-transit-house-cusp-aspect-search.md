# ADR-0490：西洋流年星体对本命十二宫头的精确相位搜索

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `TransitHouseCuspAspectEvent` 与
  `find_transit_house_cusp_aspects(provider, natal, transit_body,
  start_jd_tdb, end_jd_tdb, options = {})`；`src/western.cpp` 实现；
  `tests/western_test.cpp` 与 `tests/chart_jpl_test.cpp` 增加测试；不改
  `Chart`、既有流年相位 API、应用视图、LAP、页面或盘种
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、数据
  文件、依赖或页面
- 承接：[ADR-0487](0487-western-transit-angle-aspect-search.md) 的流年
  角度搜索（`TransitSearchOptions`、目标生成、根搜索、排序/去重与错误
  上下文风格）、[ADR-0050](0050-western-transit-range-search.md) 的流年
  范围搜索，以及 [ADR-0484](0484-western-house-cusp-aspects.md) 的宫头
  黄经口径

## 背景

ADR-0487 只覆盖本命上升/中天（`Chart::angles`）；缺口清单仍列流年星体
对本命十二宫头的相位。本轮新增按 `Chart::houses.cusp_longitudes_deg` 的
十二宫头目标搜索，与角度 API 独立：不读取 `Chart::angles`，整宫制等
宫制下宫头与上升/中天可以不同；当第 1/10 宫头恰等于上升/中天时，结果
与角度 API 的对应事件一致（测试交叉核对）。

## 决定

1. 新增 `TransitHouseCuspAspectEvent`：`jd_tdb`、`transit_body`、`house`
   （1..12）、`kind`、`exact_angle_deg`、`transit_longitude_deg`、
   `separation_deg`、`orb_deg`。
2. 新增 `find_transit_house_cusp_aspects`，复用 `TransitSearchOptions`
   （`step_days` 默认 `0.5`、须为正且不超过 `1.0` 天；`max_events` 默认
   `1024`、须为正；`aspect_orbs` 默认五项主相位，次相位字段显式赋值非负
   后加入）与同一 `kAspects`/`AspectOrbs` 目标生成及根搜索：目标为十二
   宫头固定黄经，0°/180° 各一个目标、其余已启用相位各两个带符号目标；
   不按容许度截断，`orb_deg` 为根求解残差。
3. 只读取 `Chart::houses.cusp_longitudes_deg[0..11]`（须有限），不读取
   `Chart::angles`、本命十曜、`Chart::aspects` 或速度；流年体只支持
   `kBodyOrder` 十曜。事件在 `[start_jd_tdb, end_jd_tdb]` 内按 `jd_tdb`
   升序返回，同一时刻按 `house`（1..12）再按 `kind` 排序，同一
   `house`/`kind` 在 `1e-5` 天内去重，逆行多次过境分别列出。
4. 非法 `step_days`（含大于 `1.0`）、`max_events = 0`、倒置或非有限区间、
   非法容许度、流年体不支持、宫头非有限、provider 失败或非有限黄经、
   事件数超过 `max_events` 时返回带 `transit house cusp search` 上下文
   的错误（超限为 `transit house cusp search exceeded max_events`）。
5. 不新增流年对 `Chart::angles` 的搜索（由 ADR-0487 提供）、流年自身
   角度/宫位、流年星体之间相位、按容许度筛选、应用视图、LAP 状态或
   页面；不改既有 `find_transit_aspects`/`find_transit_angle_aspects`
   行为。

## 边界

不调用 `build_transit_chart`，不生成或修改 `Chart`；每次采样与事件时刻
独立调用 provider 的 `apparent_geocentric_ecliptic`；错误带
`transit house cusp search` 上下文。不新增星历、数据或依赖。

## 验证

- `tests/western_test.cpp` 桩 provider（北京 2025 Placidus 宫头）：30 天
  太阳得到 10 个精确事件，按 `jd_tdb`→`house`→`kind` 为第 3 宫头合相、
  第 9 宫头冲相、第 6 宫头六合、第 12 宫头拱相、第 1/7 宫头刑相、第 4
  宫头合相、第 10 宫头冲相、第 2 宫头六合、第 8 宫头拱相；逐条核对时间、
  黄经、角距与残差；与 `find_transit_angle_aspects` 的上升（第 1 宫头）
  刑相、中天（第 10 宫头）冲相交叉一致；启用半六合后 11 条并出现第 5
  宫头半六合；0.25 天步长、零长度区间、步长超限、`max_events`、不支持
  的流年体、倒置区间、负容许度、非有限宫头与 provider 失败；
  `qizheng.western` 2.17 秒通过。
- `tests/chart_jpl_test.cpp` 真实 DE440s：400 天太阳搜索逐事件独立重算
  流年黄经、与宫头黄经的角距及根残差（阈值 `1e-4°`），覆盖十二宫头、
  升序且同一时刻按 `house`→`kind` 排序无重复；启用 `semi_sextile_deg =
  2.0` 后出现半六合事件；与角度搜索的上升/中天事件交叉一致；零步长、
  步长超限、倒置区间、`Body::Earth`、负容许度、非有限宫头与
  `max_events = 1` 返回错误；`qizheng.chart_jpl` 4.47 秒通过。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
