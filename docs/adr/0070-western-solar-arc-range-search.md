# ADR-0070：西洋太阳弧相位范围搜索领域

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `SolarArcSearchOptions`、
  `SolarArcAspectEvent` 与 `find_solar_arc_aspects`；桩与真实 DE440s
  测试通过。应用层太阳弧搜索面板已由
  [ADR-0071](0071-app-solar-arc-range-search.md) 接入。
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`；不改现有
  太阳弧盘、流年/推运搜索、盘种菜单或应用布局
- 承接：[ADR-0047](0047-western-solar-arc.md)、
  [ADR-0050](0050-western-transit-range-search.md)、
  [ADR-0068](0068-western-progression-range-search.md)
- 说明：Java 版太阳弧搜索通过推进太阳到达目标黄经来求时刻，本次只
  核对这一行为与输出语义；本仓库沿用自家精确相位搜索，不复制 Java
  源码、属性表或资源。

## 背景

应用已有太阳弧方向盘、流年搜索与次限推运搜索；Java 的西洋搜索菜单
还包含太阳弧搜索。太阳弧方向由同一太阳弧统一前进本命十曜，不能直接
套用“某个推运星体按自身速度移动”的次限搜索。

## 决定

1. 选项与事件：
   - `SolarArcSearchOptions`：`sample_days`（目标日期采样步长，默认
     10.0）、`max_events`（默认 1024）、`days_per_year`（默认 1.0）与
     `year_days`（默认 365.2422）；压缩率与 `SolarArcOptions` 相同；
   - 目标范围不得早于本命，不提供逆向太阳弧搜索（与现有太阳弧盘一致）；
   - `SolarArcAspectEvent`：目标 TDB、推进 TDB、年龄年数、方向星体、
     本命星体、相位类型、精确相位角、方向黄经、太阳弧、实际角距与残差。
2. 计算复用：
   - 固定方向星体 k 后，对每个本命星体 i 与五项主要相位，太阳弧需要
     `arc = natal_i ± aspect − natal_k`；对应推进太阳目标黄经为
     `natal_sun + arc`；
   - 把合成盘的十曜黄经设为
     `natal_i + natal_sun − natal_k`，再调用 `find_transit_aspects`
     在推进 TDB 范围搜索太阳；这样合成目标恰好覆盖上述推进太阳目标；
   - 将返回的推进时刻反算为目标日期/年龄，并由推进太阳黄经求
     `arc = normalize(progression_sun − natal_sun)`，方向黄经为
     `normalize(natal_k + arc)`；角距与残差按方向黄经和原 natal_i 复核；
   - 只支持单个 `kBodyOrder` 十曜作为方向星体；目标采样步长换算为推进
     步长后须为正且不超过 1 天；不按容许度截断，不包含主限、次限、
     方向星体自身宫位/角度或方向星体之间的相位；
   - 与次限搜索相同，目标日期由推进根反算，误差按
     `year_days / days_per_year` 放大；桩测试使用 1e-3 天目标容差，
     真实星历逐事件核对推进黄经、角距与残差。

## 验证

- `qizheng.western`：
  - 桩 provider 核对本命后 10–12 年方向太阳→本命海王六合（约 11.579 年、
    弧 11°、方向黄经 53°）；方向月亮在 30–31 年与本命太阳冲相（约
    30.526 年、弧 29°、方向黄经 222°），验证非太阳方向体映射；
  - 自定义压缩率 0.5 天/360 天得到约 23.158 年、弧 11°的事件；
  - 目标早于本命、日期倒置、非有限目标、零/过大采样步长、事件上限、
    非法方向体、非有限本命时刻/黄经与 provider 失败均报错；
- `qizheng.chart_jpl`：真实 DE440s 在本命后 1–30 年内搜索方向太阳
  相位，逐事件核对目标范围、目标/推进 TDB、年龄、太阳弧、方向黄经、
  角距、精确角与残差；
- 默认构建 `ctest` 18/18、应用构建 19/19、严格警告构建 19/19 且无
  警告；Markdown 链接与 `git diff --check` 通过。

## 来源与边界

- Java 参照：`MenuFolder.addSearchMenu` 的 `search_solar_arc` 与
  `ChartData.computeTransitData` 的 `SOLAR_ARC_MODE` 分支；
- 本仓库实现：`secondary_progression_moment`、`find_transit_aspects`
  与 `build_solar_arc_chart` 的既有公式；
- 未实现内容：应用太阳弧搜索面板、主限搜索、多方向星体一次搜索、
  按容许度过滤、方向星体之间的相位、逆向太阳弧。

## 后果

- 太阳弧搜索具备独立领域 API，可在后续接入应用搜索面板，而不改变
  太阳弧盘本身的单时刻语义；
- 复用流年精确相位搜索与太阳弧公式，不新增第二套相位定义；事件目标
  日期精度限制与次限搜索一致；
- 现有太阳弧盘、流年/推运搜索与其他盘种行为不变。
