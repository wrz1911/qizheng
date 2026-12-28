# ADR-0460：西洋主限固定恒星之间（Placidus 比例半日弧）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western_stars.hpp` 新增
  `PrimaryDirectionStarPair`、`PrimaryDirectionStarPairSet` 与
  `primary_directions_between_fixed_stars(provider, chart, options = {},
  star_options = {})`；`src/ephemeris/western_stars.cpp` 实现；
  `tests/chart_jpl_test.cpp` 增加真实 DE440s 验证；不修改 `Chart`、既有
  主限 API（十曜至恒星、恒星至四角点等）、盘种、界面或 LAP
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0317](0317-western-primary-direction-fixed-stars.md) 的
  Placidus 比例半日弧与 `FixedStarPositionOptions`、
  [ADR-0264](0264-western-primary-direction-between-bodies.md) 的
  有序 significator/promissor 与正逆弧公式、
  [ADR-0202](0202-western-primary-direction-arcs.md) 的时间键/`year_days`
  映射，以及 [ADR-0458](0458-western-primary-direction-from-fixed-stars.md)
  的恒星位置口径

## 背景

已有主限方向族覆盖十曜至六十固定恒星（十曜为星体、恒星为方向点，
ADR-0317）、十曜至四角点（ADR-0202）与恒星至四角点（ADR-0458），但
固定恒星两两之间没有主限弧 API。恒星对与星体对同属 Placidus 比例半日弧
关系，可直接复用既有半日弧/子午距公式与有序对约定。

## 决定

1. 新增 `PrimaryDirectionStarPair`（`significator`、`promissor`、正逆弧、
   `direct_years`/`converse_years`、`direct_jd_tdb`/`converse_jd_tdb`）与
   `PrimaryDirectionStarPairSet`（本命 TDB、`ramc_deg`、选项回显、`frame`、
   `directions`）；函数 `primary_directions_between_fixed_stars(provider,
   chart, options = {}, star_options = {})` 属于 `Qizheng::Ephemeris`。
2. 对每颗 `FixedStar` 取 `fixed_star_position`：`InMundo` 直接使用位置的
   日期真赤道 `right_ascension_deg`/`declination_deg`；`InZodiaco` 只用
   真黄经、黄纬视为 0，并按本命真黄赤交角换算 RA/δ。按
   `AD = asin(tan φ tan δ)` 求日/夜半弧，`H = RAMC − RA` 归一到
   `(-180°, 180°]`；`|H| < DSA` 取地平线上 `SA=DSA`、`MD=|H|`，否则取
   地平线下 `SA=NSA`、`MD=180° − |H|`（`|H| = DSA` 按地平线下）；半弧
   `≤ 1e-9` 或非有限、`MD` 超出 `[0, SA]` 1e-9 以上的恒星跳过。
3. 对每对有序 `(significator, promissor)`（`significator != promissor`）：
   `direct_arc_deg = |MD_p − SA_p × MD_s / SA_s|`、
   `converse_arc_deg = |MD_s − SA_s × MD_p / SA_p|`；两弧在 `[0,180]`，
   `1e-9°` 内视为 0，直接/逆向通常不互补；`direct_years` 非负、
   `converse_years` 非正，年数与符号 TDB 按 `PrimaryDirectionOptions` 的
   时间键（Ptolemy/Naibod/Cardan 与显式速率）与 `year_days` 映射。
4. 结果按 `FixedStar` 目录顺序先 significator 再 promissor、跳过同一
   恒星，最多 `60 × 59 = 3540` 条；在本命纬度不能升落（`tan φ tan δ`
   超出 `[-1,1]`）或天球极/半天弧/子午距退化的恒星不参与任何配对。选项
   非法、本命 TDB/GAST/真黄赤交角/地点非有限、恒星坐标非有限或
   `fixed_star_position` 失败时返回带
   `primary directions between fixed stars` 上下文的错误；结果非有限时
   报错。
5. 只读取本命 TDB、GAST、真黄赤交角、地理经纬度与各恒星的
   `fixed_star_position`，不读取十曜、宫头、速度或 `Chart::aspects`，不
   调用其他主限 API，不修改 `Chart`。不包含十曜至恒星、恒星至四角点、
   恒星至其他方向点、其他主限体系、解释文本、页面或 LAP。

## 理由

恒星两两主限与星体两两主限同属比例半日弧几何；采用有序对因为
significator/promissor 交换后正逆弧不同（与 ADR-0264 一致）。恒星的
可用性以本命纬度可升落为条件，跳过不可用恒星可避免让单个远南/远北恒星
拖垮整个 60 星星表；其余非法输入显式报错。

## 验证

- 真实 DE440s（`qizheng.chart_jpl` 4.36 秒）：核对
  `PrimaryDirectionStarPairSet` 的本命 TDB、RAMC（GAST + 经度）、默认
  1°/年、365.2422 天/年、`InMundo`；按 `fixed_star_position` 的 RA/δ 独立
  重算每颗星的 AD、DSA/NSA、H、SA/MD，并逐对重算正逆弧、年数与符号日期，
  核对 significator/promissor 顺序与跳过规则；`InZodiaco` 用真黄经+0 黄纬
  独立重算；十曜黄纬为 NaN 时 `InMundo` 仍成功；零速率与非有限本命 TDB
  返回错误；
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接 0 缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 来源与边界

- Placidus 比例半日弧、正逆弧与时间键口径沿用 ADR-0264、ADR-0317 与
  ADR-0202；固定恒星视位置口径沿用 ADR-0192 等与 ADR-0458；
- 本轮不引入第三方表格、字符串、代码或数据；不实现 Regiomontanus 等
  其他体系、恒星至宫头/平行/其他方向点或恒星环/页面。
