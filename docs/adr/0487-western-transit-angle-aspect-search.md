# ADR-0487：西洋流年星体对本命角点的精确相位搜索

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `TransitAngleAspectEvent` 与
  `find_transit_angle_aspects(provider, natal, transit_body, start_jd_tdb,
  end_jd_tdb, options = {})`；`src/western.cpp` 实现；
  `tests/western_test.cpp` 与 `tests/chart_jpl_test.cpp` 增加测试；不改
  `Chart`、既有流年相位 API、应用视图、LAP、页面或盘种
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、数据
  文件、依赖或页面
- 承接：[ADR-0050](0050-western-transit-range-search.md) 的流年相位范围
  搜索、`TransitSearchOptions` 与根搜索，以及
  [ADR-0482](0482-western-chart-point-aspects.md) 的角度参与黄经相位

## 背景

`find_transit_aspects` 仅搜索流年星体对本命十曜的精确相位；本命上升与
中天（`Chart::angles`）只能通过 `build_transit_chart` 的某时刻快照或
`chart_point_aspects` 单时刻相位得知，缺口清单指出流年星体对本命上升/
中天的精确相位范围搜索缺失。本轮在既有流年搜索模式上补齐该查询，不
引入新的容许度口径，也不读取本命其余宫头。

## 决定

1. 新增 `TransitAngleAspectEvent`：`jd_tdb`、`transit_body`、`angle`
   （`ChartPoint`，仅 `Ascendant` 与 `Midheaven`）、`kind`、
   `exact_angle_deg`、`transit_longitude_deg`、`separation_deg`、`orb_deg`。
2. 新增 `find_transit_angle_aspects`，复用 `TransitSearchOptions`
   （`step_days` 默认 `0.5`、须为正且不超过 `1.0` 天；`max_events` 默认
   `1024`、须为正；`aspect_orbs` 默认五项主相位，次相位字段显式赋值非负
   后加入）、同一 `kAspects`/`AspectOrbs` 目标生成与根搜索：目标为上升/
   中天固定黄经，0°/180° 各一个目标、其余已启用相位各两个带符号目标；
   不按容许度截断，`orb_deg` 为根求解残差。
3. 只读取 `Chart::angles` 的上升与中天黄经（须有限），不读取本命十曜、
   十二宫头、`Chart::aspects` 或速度；流年体只支持 `kBodyOrder` 十曜。
   事件在 `[start_jd_tdb, end_jd_tdb]` 内按 `jd_tdb` 升序返回，同一时刻
   按 `angle` 枚举序再按 `kind` 排序，同一 `angle`/`kind` 在 `1e-5`
   天内去重，逆行多次过境分别列出。
4. 非法 `step_days`（含大于 `1.0`）、`max_events = 0`、倒置或非有限区间、
   非法容许度、流年体不支持、上升/中天非有限、provider 失败或非有限
   黄经、事件数超过 `max_events` 时返回带 `transit angle search` 上下文
   的错误（超限为 `transit angle search exceeded max_events`）。
5. 不新增流年对十二宫头其余宫头、流年自身角度/宫位、流年星体之间相位、
   按容许度筛选、`Chart::angles` 之外的宫头、应用视图、LAP 状态或页面；
   不改变既有 `find_transit_aspects` 行为。

## 边界

不调用 `build_transit_chart`，不生成 `Chart`，不修改 `Chart`；每次采样
与事件时刻独立调用 provider 的 `apparent_geocentric_ecliptic`；错误带
`transit angle search` 上下文。不新增星历、数据或依赖。

## 验证

- 桩 provider：30 天太阳对本命上升刑相与中天冲相各一条，时间与线性
  黄经预测一致且升序；`step_days = 0.25` 一致；零长度区间为空；启用
  `semi_sextile_deg = 2.0` 不改变该窗口事件数；零步长、步长超限、
  `max_events` 超限、流年体不支持、倒置区间、负容许度、非有限上升/
  中天与 provider 失败返回错误；`qizheng.western` 2.16 秒通过。
- 真实 DE440s：400 天太阳搜索逐事件以 provider 独立重算流年黄经、
  与本命角黄经的最短角距及根残差（阈值 `1e-4°`），事件覆盖上升与中天、
  升序且无重复；启用 `semi_sextile_deg = 2.0` 后出现半六合事件；零
  步长、步长超限、倒置区间、`Body::Earth`、负容许度、非有限上升与
  `max_events = 1` 返回错误；`qizheng.chart_jpl` 4.31 秒通过。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
