# ADR-0317：西洋主限十曜至六十固定恒星

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`include/qizheng/western_stars.hpp` 新增
  `PrimaryDirectionStar`、`PrimaryDirectionStarSet` 与
  `primary_directions_to_fixed_stars(provider, chart, options,
  star_options)`；`src/ephemeris/western_stars.cpp` 复用
  `primary_directions`、`fixed_star_position` 与非角宫头的比例半日弧
  公式；`tests/chart_jpl_test.cpp` 增加真实 DE440s 独立重算；复用
  `PrimaryDirectionOptions` 与 `FixedStarPositionOptions`；不修改
  `Chart`、既有主限 API、星历、盘种、界面或 LAP
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0192](0192-western-fixed-stars.md) 的固定恒星目录与视位置
  （BSC5 子集）、[ADR-0286](0286-western-fixed-star-solar-deflection.md) 的
  `FixedStarPositionOptions`、[ADR-0310](0310-western-primary-direction-house-cusps.md) 的
  非角宫头比例半日弧、[ADR-0314](0314-western-primary-direction-hermetic-lots.md)
  至 [ADR-0316](0316-western-primary-direction-lunar-points.md) 的方向点
  接入方式，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 24 域
  “其他方向点（恒星、交点/莉莉丝/近地点/中点等）未做”
- 决定：新增“十曜至六十固定恒星”的窄主限分支：恒星位置取
  `fixed_star_position`（BSC5 子集、含自行/光行差/岁差章动、可选太阳
  引力偏折），`InMundo` 用恒星的视黄经与视黄纬、`InZodiaco` 只用视
  黄经（黄纬视为 0）；按 Placidus 比例半日弧求直接/逆向弧。在本命纬度
  不能升落（`tan φ tan δ` 超出 `[-1,1]`）或半天弧退化的恒星跳过；每条
  的 `body`→`star` 顺序固定，结果最多 600 条（`10 × 可升落恒星数`）。
  中点、阿拉伯点、七赫尔墨斯点、辅助点、交点/莉莉丝/近地点作为方向点、
  其他体系不作本轮范围

## 背景

主限方向点已覆盖四角、十二宫头、七赫尔墨斯点（ADR-0314）、四辅助点
（ADR-0315）与六月球虚点（ADR-0316）；第 24 域仍记“其他方向点（恒星、
交点/莉莉丝/近地点/中点等）”。六十固定恒星（BSC5 子集）已由
ADR-0192 以 `fixed_star_position` 提供日期真赤道/真黄道视位置，含
自行、光行差、岁差与章动，并可关闭太阳引力偏折；另有独立测试。
把固定恒星接入主限方向是“恒星方向点”的最小可验证扩展：恒星给出完整
黄经/黄纬（InMundo）或黄经（InZodiaco），沿用 ADR-0310 的非角宫头
比例半日弧公式，不新增天文物或第三方数据。由于部分恒星在给定本命纬度
永远不升起（例如北京约 40°N 的 Achernar），半天弧不存在，无主限弧可
求，按本仓库“不能升落的目标跳过”口径处理（类比 ADR-0309 的等效黄道
度数跳过规则）。

## 决定

1. 新增类型与函数（位于 `western_stars.hpp`，实现属于
   `qizheng_ephemeris`）：
   - `PrimaryDirectionStar`：`body`、`star`、`direct_arc_deg`、
     `converse_arc_deg`、`direct_years`、`converse_years`、
     `direct_jd_tdb`、`converse_jd_tdb`；
   - `PrimaryDirectionStarSet`：`natal_jd_tdb`、`ramc_deg`、
     `arc_deg_per_year`、`year_days`、`frame`、`directions`；
   - `primary_directions_to_fixed_stars(provider, chart, options,
     star_options)`。
2. 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、
   `InMundo`）与 `FixedStarPositionOptions`（默认 `solar_deflection =
   true`）。
3. 每颗恒星位置取 `fixed_star_position(provider, star,
   chart.request.jd_tdb, star_options)`：`InMundo` 用其
   `ecliptic_longitude_deg`/`ecliptic_latitude_deg`；`InZodiaco` 只用
   `ecliptic_longitude_deg`（黄纬 0）。十曜按 `options.frame` 取实际
   黄纬或 0。
4. 每颗星与每颗恒星按既有 Placidus 比例半日弧几何求 `AD`、`DSA/NSA`、
   `H = signed(RAMC − RA)` 与 `MD`；
   `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
   `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`。
5. 在本命纬度 `tan φ tan δ` 超出 `[-1,1]`、天球极或半天弧退化（无法
   升落）的恒星跳过，不产生条目；其余结果按 `body`（`kBodyOrder`）→
   `star`（`FixedStar` 目录顺序）排列，最多 `kBodyCount × kFixedStarCount`
   = 600 条；两条弧在 `[0,180]`，通常不互补，1e-9° 内视为 0；
   `direct_years` 非负、`converse_years` 非正（精确时均为 0），日期
   `natal_jd_tdb + years × year_days`。
6. 校验：先调用 `primary_directions(chart, options)`，继承选项、本命
   时刻、GAST、真黄赤交角、地点、十曜坐标与可升落前提；再对 60 颗恒星
   调用 `fixed_star_position`，继承恒星、时间、provider 与其选项前提
   （如太阳引力偏折）；两类错误带 `primary directions to fixed stars`
   上下文返回。十曜的半天弧不可计算时带星名报错；不能升落的恒星的跳过
   不报错。不读取速度、`Chart::aspects` 或 GMST，不修改 `Chart`、
   既有主限 API、盘种或界面。
7. 不包含：中点、其他阿拉伯点（177 项全表）、七赫尔墨斯点、四辅助点、
   交点/莉莉丝/近地点作为方向点、其他方向点（四角、十二宫头、七赫
   尔墨斯点、四辅助点、六月球虚点与固定恒星之外）、其他时间键、解释
   文本、页面或 LAP。

## 验证

- 真实 DE440s（`tests/chart_jpl_test.cpp`）：以北京本命，使用
  `fixed_star_position` 求 60 颗恒星位置，独立按 RA/δ、DSA/NSA、H、MD
  与比例半日弧重算每条 `body`→`star` 的直接/逆向弧、年数与 TDB；按
  本命纬度能否升落筛选恒星并核对条数 = `10 × 可升落恒星数`；
  `InZodiaco` 把全部十曜黄纬设为 NaN 并按黄纬 0 重算（恒星只取黄经），
  `InMundo` 对十曜黄纬 NaN 报错；核对表头（本命 TDB、RAMC、速率、
  年长、`frame`）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 主限方向点扩展到六十固定恒星；由于需要恒星视位置，本函数位于
  `qizheng_ephemeris`，仅链接 `Qizheng::Core` 时不可用；应用暂无页面、
  盘种、LAP 或截图。
- 不能升落的恒星被跳过而非报错，结果条数依赖本命纬度；调用方若需
  固定条数应按返回星表筛选。

## 来源与边界

- 六十固定恒星目录、BSC5 来源与位置口径沿用
  [ADR-0192](0192-western-fixed-stars.md)；太阳引力偏折选项沿用
  [ADR-0286](0286-western-fixed-star-solar-deflection.md)；
- 非角宫头的 Placidus 比例半日弧公式沿用
  [ADR-0310](0310-western-primary-direction-house-cusps.md)；
- 方向点的接入方式沿用
  [ADR-0314](0314-western-primary-direction-hermetic-lots.md) 至
  [ADR-0316](0316-western-primary-direction-lunar-points.md)；
- 本仓库只采用公开数学关系自行实现与验证，不复制第三方代码、表格、
  示例数据或字符串；本轮不新增外部数据或来源。
