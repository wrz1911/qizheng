# ADR-0458：西洋主限固定恒星至四角点

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western_stars.hpp` 新增
  `PrimaryDirectionFromStar`、`PrimaryDirectionFromStarSet` 与
  `primary_directions_from_fixed_stars(provider, chart, options = {},
  star_options = {})`；`src/ephemeris/western_stars.cpp` 实现；
  `tests/chart_jpl_test.cpp` 增加真实 DE440s 验证；不修改 `Chart`、
  既有主限 API（含 `primary_directions_to_fixed_stars`）、盘种、界面或
  LAP
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0202](0202-western-primary-direction-arcs.md) 的四角点弧
  定义（RA/δ、斜升差、OA/OD、`1e-9°` 零弧、直接/逆向互补与时间键映射）、
  [ADR-0317](0317-western-primary-direction-fixed-stars.md) 的十曜至恒星
  主限与 `FixedStarPositionOptions`，以及 [ADR-0192](0192-western-fixed-stars.md)
  等固定恒星视位置

## 背景

已有主限方向族覆盖十曜至四角点、行星至行星、平行/反平行、十曜至
十二宫头、七赫尔墨斯点、四辅助点、映点、宫头映点、六月球虚点、十曜至
六十固定恒星、本命中点与扩展中点；固定恒星作为方向点只出现在
「十曜至固定恒星」，恒星自身作为主星到四角点没有 API。本轮补齐这一
方向族，复用恒星视位置与四角点主限公式，不改成组的 Placidus 比例
半日弧（十曜至恒星使用的公式）。

## 决定

1. 新增 `PrimaryDirectionFromStar`（`star`、`target`、直接/逆向弧、
   `direct_years`/`converse_years`、`direct_jd_tdb`/`converse_jd_tdb`）与
   `PrimaryDirectionFromStarSet`（本命 TDB、`ramc_deg`、
   `arc_deg_per_year`、`year_days`、`frame`、`directions`）。
2. `primary_directions_from_fixed_stars(provider, chart, options = {},
   star_options = {})` 只读取本命 TDB、地球定向的 GAST 与真黄赤交角、
   地理经纬度与各恒星的 `fixed_star_position`；不读取十曜、宫头、速度或
   `Chart::aspects`，不调用 `primary_directions` 或
   `primary_directions_to_fixed_stars`，不修改 `Chart`。属于
   `Qizheng::Ephemeris`。
3. 对 `FixedStar` 目录 60 颗星逐颗取 `fixed_star_position`：`InMundo`
   直接使用位置的日期真赤道 `right_ascension_deg`/`declination_deg`；
   `InZodiaco` 只用真黄经、黄纬视为 0，并按本命真黄赤交角换算 RA/δ。
   由 `AD = asin(tan φ tan δ)`、`OA = RA − AD`、`OD = RA + AD` 与
   `RAMC` 求四角弧：中天 `RA − RAMC`、天底 `RA − (RAMC + 180°)`、上升
   `OA − (RAMC + 90°)`、下降 `OD − (RAMC + 270°)`，归一到 `[0,360)`，
   `1e-9°` 内视为 0；直接/逆向非精确时互补为 360°；年数与符号 TDB 按
   `PrimaryDirectionOptions` 的时间键（Ptolemy/Naibod/Cardan 与显式
   速率）与 `year_days` 映射。
4. 在本命纬度不能升落（`tan φ tan δ` 超出 `[-1,1]`）或天球极/半天弧
   退化的恒星跳过，不产生条目；结果按 `FixedStar` 目录顺序、每个恒星内
   按目标枚举顺序（中天、天底、上升、下降），最多 240 条。选项非法、
   本命 TDB/GAST/交角/地点非有限、恒星坐标非有限或 `fixed_star_position`
   失败时返回带 `primary directions from fixed stars` 上下文的错误；结果
   非有限时报错。
5. 不包含十曜至恒星（另由 `primary_directions_to_fixed_stars` 提供）、
   恒星之间、恒星至其他方向点、其他主限体系、解释文本、页面或 LAP。

## 理由

恒星至四角点与 ADR-0202 的十曜至四角点属于同一「星体/点到角点」几何，
只是坐标来源换成固定恒星；直接复用 RA/δ 与斜升差定义可保持一致的时间键
与弧语义。十曜至恒星使用的 Placidus 比例半日弧是另一类关系，不应混入。

## 验证

- 真实 DE440s（`qizheng.chart_jpl` 4.23 秒）：`PrimaryDirectionFromStarSet`
  的本命 TDB、RAMC（GAST + 经度）、默认 1°/年、365.2422 天/年、
  `InMundo` 与领域一致；按 `fixed_star_position` 的 RA/δ 独立重算每颗星
  的 AD/OA/OD、四条四角弧、年数与符号日期，逐条核对恒星与目标顺序及
  跳过规则；`InZodiaco` 用真黄经+0 黄纬独立重算核对；恒星的十曜黄纬为
  NaN 时 `InMundo` 仍成功（不读十曜黄纬）；零速率与非有限本命 TDB 返回
  错误；
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接 0 缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 来源与边界

- 四角点主限弧的球面公式、斜升差与符号日期口径沿用 ADR-0202；固定
  恒星视位置的自行/光行差/岁差章动口径沿用 ADR-0192 等；本轮不引入
  新的第三方表格、字符串、代码或数据。
- 不实现 Regiomontanus 等其他体系、恒星之间方向、恒星至平行/反平行或
  其他方向点；不改应用页面与 LAP 视图。
