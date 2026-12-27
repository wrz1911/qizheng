# ADR-0261：西洋 Parans 纬度带（与经度无关）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `ParanLatitudeBand`、
  `ParanLatitudeBandSet` 与 `paran_latitude_bands(chart, options)`；
  位于 `qizheng::western` 核心库；不修改 `Chart`、既有 `parans`、星历、
  盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0214](0214-western-parans.md) 的后续说明；不新增
  星历、数据文件、依赖或页面
- 后续扩展：[ADR-0263](0263-western-paran-latitude-proximities.md) 追加
  按地点纬度/容差筛选纬带的 `paran_latitude_proximities`；本 ADR 的纯
  纬线语义不变
- 承接：[ADR-0214](0214-western-parans.md) 的本命时刻 Parans 角线交点、
  [ADR-0257](0257-map-projection.md) 的地图投影，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 23 域“ACG/幸运地图”的
  “与经度无关的 Parans 纬度带”缺口
- 决定：新增独立的纬线接口，只返回“星对 + 角型 + 纬度”，纬度只由赤经差
  与赤纬决定，不读取 GAST、不返回经度

## 背景

[ADR-0214](0214-western-parans.md) 实现了“本命时刻同时成角”的角线交点：
每个 `Paran` 同时包含纬度与经度，并用 GAST 把交点固定在本命时刻的地球
固定坐标上。公开资料也把 Parans 描述为整条纬线（horizontal band）：在某个
纬度上，存在某个地方视恒星时使两颗星同时位于各自角型；求解时经度（地方
视恒星时中的 GAST 部分）被消去，只剩纬度。这种“纬度带”与固定本命时刻
的交点不是同一个输出：前者表示整圈经度，后者是本命时刻的一个或两个交点。
两者纬度集合一致，但前者不需要 GAST，也不输出经度。

缺口清单因此记录“与经度无关的 Parans 纬度带”。本轮不改变 `parans` 的
既有语义，新增一个只返回纬线的独立接口。

## 决定

1. 新增 `ParanLatitudeBand`：`first_body`/`first_kind`、
   `second_body`/`second_kind` 与 `latitude_deg`；星体按 `Body` 枚举顺序
   `first_body < second_body`；至少一个角型是地平角（上升/下降）；另一个
   可以是地平角或子午角（中天/天底）。
2. 新增 `ParanLatitudeBandSet`：保存 `true_obliquity_deg`、
   `max_abs_latitude_deg` 与 `bands`；`bands` 按纬度、星体枚举、角型枚举
   顺序排列（无经度参与）。
3. 新增 `paran_latitude_bands(chart, options)`，复用 `ParanOptions`：
   `max_abs_latitude_deg` 默认 `89°`，须有限且在 `(0, 90)` 内；只返回
   `|latitude| <= max_abs_latitude_deg` 的纬线。
4. 只读取十曜视黄经/黄纬与真黄赤交角求日期真赤道视 RA/δ；不读取 GAST、
   地点、上升/中天、宫头、速度或 GMST，也不调用星历、不修改 `Chart`。
   因此把 GAST 设为非有限值仍可成功计算（`parans` 则要求 GAST 有限）。
5. 角型组合与求法与 `parans` 相同：地平角×子午角的纬度由地平星时角
   `H = RA_B（或 RA_B + 180） - RA_A` 与高度为零方程求合法根，地平星在
   `H < 0` 时记上升、`H > 0` 时记下降；地平角×地平角由两颗星的赤道单位
   向量叉积求两个对跖纬度，再按各自时角符号定上升/下降。地平高度固定为
   几何 0°，不处理折射。由于经度被消去，这些纬度与 GAST 无关。
6. 退化情形与 `parans` 一致：相同/对跖星体、天球极（`|δ| = 90`）、地平体
   恰在子午圈（`H = 0°` 或 `180°`）不产生纬度带；地平星赤纬为 0 且
   `|H| = 90°` 时同样跳过。
7. 要求十曜齐全、黄经/黄纬有限且黄纬在 `[-90, 90]`、真黄赤交角在
   `(0, 90)`；选项、缺曜、非有限/越界输入返回带
   `paran latitude bands` 上下文的错误。
8. 不包含城市库/名称、地图底图或页面、出生地邻域/容许度筛选、时间窗、
   恒星/虚点/中点参与、时区/地形/折射修正；既有 `parans`、占星地理线、
   地方空间线、地点最近距离与地图投影不变。

## 验证

- 桩测试（太阳 RA 0°/δ 30°、月亮 RA 90°/δ 30° 等）：
  - Sun–Moon 共 6 条纬度带：地平×子午四条均在 0°（Sun Desc+Moon MC、
    Sun Asc+Moon IC、Sun MC+Moon Asc、Sun IC+Moon Desc），地平×地平两条在
    `±asin(sqrt(3/5)) ≈ ±50.7684795°`（Sun Asc+Moon Desc 与
    Sun Desc+Moon Asc）；
  - 每条纬度带与 `parans` 的同星对/同角型事件纬度一一对应，数量相等；
  - 纬度上限 30° 时 Sun–Moon 只剩四条 0° 带；
  - 把 GAST、上升/中天、GMST、地点、宫头与速度设为非有限后仍得到相同
    纬度带；错误路径覆盖非法纬度上限、缺曜、非有限黄经/黄纬、黄纬越界
    与非法真黄赤交角。
- 真实 DE440s：
  - 核对 `paran_latitude_bands` 与 `parans` 的星对/角型/纬度多重集一致、
    数量相等，字段与排序正确，纬度上限 60° 过滤生效；
  - 把 GAST 设为非有限后 `paran_latitude_bands` 成功且结果不变，而
    `parans` 按既有约定返回错误。
- 三套构建零警告、CTest（18/18、19/19、19/19）与 LAP 冒烟通过；
  Markdown 链接与 `git diff --check` 通过；应用界面与截图未改动。

## 后果

- 第 23 域“ACG/幸运地图”新增与经度无关的 Parans 纬度带；地点纬度
  筛选由 ADR-0263 的 `paran_latitude_proximities` 另设接口提供；仍为
  “部分”，因为城市库/名称、地图底图与页面、时间窗、恒星/虚点/中点
  地理线或时区/地形/折射修正未实现；25 域总体计数不变；
- 既有 `parans` 的本命时刻角线交点语义、`Chart` 与所有默认调用不变；
  新接口不要求 GAST，也不输出经度。

## 来源与边界

纬线定义（“Paran lines are latitudes…a whole parallel of latitude，longitude
在条件中消去”）参考
[Paran Lines: Latitude-Based Planetary Connections](https://kerykeion.net/content/learn-astrology/astrocartography-paran-lines)
与
[Astrocartography — Paran Lines](https://cosmosdaily.co/studies/parans-astrocartography)
的公开说明；RA/δ、时角与球面几何沿用 Meeus 标准球面天文学与本仓库
[ADR-0214](0214-western-parans.md) 的既有换算。本仓库按公开定义自行
设计接口与求法，不复制第三方代码、数据表、字符串表或软件资源；与
`parans` 固定本命时刻交点的关系是项目内一致性约定，不声称是所有商业
软件纬度带实现的唯一版本。
