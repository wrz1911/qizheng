# ADR-0263：西洋 Parans 纬度带出生地筛选

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `ParanLatitudeProximityOptions`、
  `ParanLatitudeProximity`、`ParanLatitudePlaceProximity`、
  `ParanLatitudeProximitySet` 与 `paran_latitude_proximities(chart, places,
  options)`；位于 `qizheng::western` 核心库；不修改 `Chart`、既有
  `parans`/`paran_latitude_bands`、星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0261](0261-western-parans-latitude-bands.md) 的后续
  说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0261](0261-western-parans-latitude-bands.md) 的与经度无关
  Parans 纬度带、[ADR-0253](0253-western-astrocartography-place-proximities.md)
  的地理线地点最近距离，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 23 域“ACG/幸运地图”的
  “出生地邻域/容许度筛选”缺口
- 决定：在调用方地点列表与纬度带之间增加显式纬度容许度筛选，返回每个
  地点的命中带、距离、最近点与带索引；不引入城市库、地图或时间窗

## 背景

[ADR-0261](0261-western-parans-latitude-bands.md) 已提供与经度无关的
Parans 纬度带：每条带是“星对 + 角型 + 纬度”，对整圈经度成立。
[ADR-0253](0253-western-astrocartography-place-proximities.md) 已有地点
到 40 条地理线采样折线的最近距离，但纬度带尚不能按地点筛选。公开资料
通常把 Parans 视为一条纬度带，并说其影响在约 1°–2° 纬度范围内；这个
“带宽”是调用方的解释容许度，而不是纬度带本身的精确几何。本 ADR 把
容许度做成显式选项，按地点纬度与带纬度之差筛选，不把它混入纬度带的
定义。

## 决定

1. 新增 `ParanLatitudeProximityOptions`：
   - `ParanOptions bands{}`：与 `paran_latitude_bands` 相同的选项
     （`max_abs_latitude_deg` 默认 89°）；
   - `double orb_deg = 1.0`：地点纬度到带纬度的容许差，默认 1°；须
     有限且在 `[0, 180)` 内。
2. 新增 `ParanLatitudeProximity`（一个地点到一条带的匹配）：
   - `band`：命中的 `ParanLatitudeBand`；
   - `distance_deg`：地点到整条纬线的最小球面角距，等于
     `|band.latitude_deg - location.latitude_deg|`（沿子午线）；
   - `nearest_point`：纬线上距地点最近的点，纬度取带纬度、经度取地点
     经度；
   - `band_index`：该带在 `paran_latitude_bands` 结果中的下标。
3. 新增 `ParanLatitudePlaceProximity`：`location` 与 `matches`；每个地点
   的 `matches` 按 `distance_deg` 升序，距离相同时保持 `paran_latitude_bands`
   的纬度/星体/角型顺序。
4. 新增 `ParanLatitudeProximitySet`：`true_obliquity_deg`、
   `max_abs_latitude_deg`、`orb_deg`、`band_count` 与 `places`；`places`
   与输入地点同序，`band_count` 是参与匹配的纬度带总数。
5. 新增 `paran_latitude_proximities(chart, places, options)`：
   - 先校验每个地点纬度有限且严格在 `(-90, 90)`、经度有限（与
     `astrocartography_proximities` 一致）；`places` 为空时仍校验 `Chart`
     与选项并返回空 `places`；
   - 纬度带由 `paran_latitude_bands(chart, options.bands)` 生成；只匹配
     `|band.latitude_deg - place.latitude_deg| <= orb_deg`（边界包含，浮点
     容差 1e-12）的带；
   - 不读取 GAST、星历或 `Chart` 的地点/时间/角度/宫头/速度，不修改
     `Chart`；不要求 `orientation.gast_deg` 有限；
   - 地点自身错误以 `paran latitude proximities` 开头；纬度带/图表错误
     转为 `paran latitude proximities: <原错误>`。
6. 不包含城市名称/城市库、地图投影或底图、页面/LAP、时间窗、恒星/虚点/
   中点参与、折射或时区修正；既有 `parans`、`paran_latitude_bands`、
   地理线最近距离等不变。

## 验证

- 桩盘（太阳/月亮 RA 0°/90°、δ 30°/30° 等）：
  - 赤道地点 0°/30°E、容许度 1°：核对回显（真黄赤交角、上限 89°、
    容差 1°、`band_count`）、地点原样回显、命中带数量等于
    `|band.latitude_deg| <= 1°` 的带数、每条匹配的 `distance_deg`、
    `nearest_point`（带纬度、地点经度）与源带一致、命中带按距离升序、
    Sun–Moon 的 0° 四条带全部命中；
  - 地点在 `+asin(sqrt(3/5))` 时命中 Sun Asc + Moon Desc 带；
  - 地点纬度 −1°、容差 1° 时命中 0° 带（边界包含）；
  - 空列表返回空 `places` 且 `band_count` 正确；多地点保持输入顺序；
  - 错误：负/180°/非有限容差、坏 `bands` 选项、地点纬度 ±90°/95°/非
    有限、经度非有限；负容差错误的上下文为
    `paran latitude proximities`。
- 真实 DE440s：
  - 三个地点（本命地点、0°/0°、30°/100°）与容差 1.5° 下逐地点核对
    命中带数量、距离、最近点、带索引、未知带字段与排序；
  - 把 GAST 设为非有限后结果不变（本筛选不依赖 GAST）；空列表仍返回
    `band_count`；负容差、坏 `bands` 选项与极点地点返回错误。
- 三套构建零警告、CTest（18/18、19/19、19/19）与 LAP 冒烟通过；
  Markdown 链接与 `git diff --check` 通过；应用界面与截图未改动。

## 后果

- 第 23 域仍为“部分”：Parans 纬度带的出生地筛选由本 ADR 提供；仍缺
  城市库/名称、地图底图与页面/LAP、时间窗、恒星/虚点/中点地理线或时区/
  地形/折射修正；25 域总体计数不变；
- 既有 `parans` 的 (纬度, 经度) 交点语义、`paran_latitude_bands` 的纯
  纬线语义与 `Chart` 不变；新接口不要求 GAST。

## 来源与边界

“Parans 为整条纬线、影响范围约 1°–2° 纬度”的公开说明参考
[Paran Lines: Latitude-Based Planetary Connections](https://kerykeion.net/content/learn-astrology/astrocartography-paran-lines)
与
[Astrocartography — Paran Lines](https://cosmosdaily.co/studies/parans-astrocartography)；
1° 默认容差是本仓库的显式默认值，不是所有资料的唯一规定。球面纬线最小
距离等于纬度差（最远点同经度）是标准球面几何。本仓库按公开定义自行
设计接口，不复制其代码、数据表、字符串表或软件资源。
