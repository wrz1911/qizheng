# ADR-0238：西洋中世纪小限精确相位搜索

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `MedievalProfectionAspectOptions`、
  `MedievalProfectionAspect` 与 `medieval_profection_aspects`；位于
  `qizheng::western` 核心库；不修改 `medieval_profection_at`、`profection_at`、
  `Chart`、星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、相关 ADR 的后续说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0198](0198-western-medieval-profections.md) 的中世纪连续
  度数小限
- 决定：沿用 `medieval_profection_at` 的 30°/年连续推进口径，解析求
  推进点与本命七古典行星五个托勒密主相位的精确相位年龄与 TDB 时刻；
  不引入容许度、非解析搜索或其他起点体系

## 背景

[ADR-0198](0198-western-medieval-profections.md) 实现了中世纪连续度数
小限的推进位置与年主，并明确不实现“推进点与本命星体的精确相位搜索”。
该 ADR 同时说明：此法主要用于确定连续推进与某个本命星体/点的精确相位
时刻；本轮先实现推进位置与年主。调用方虽然可用 `shift_deg` 旋转黄经
再手动求相位，但没有直接的事件搜索。

本轮在该口径上补精确相位搜索：推进点默认取本命上升（或显式起点），
每年按 30°（`Converse` 为 −30°/年）线性推进，因此与某颗本命行星的
精确相位可以解析求解，不必时间步进或数值求根。只搜索七古典行星的
五主相位；上升/中天、虚点、中点与其他时间键不在本轮范围。

## 决定

1. 新增 `MedievalProfectionAspectOptions`：
   - `year_days` 默认 365.2422，须有限且为正；
   - `max_age_years` 默认 100，须有限、为正且不超过 10000；
   - `origin_longitude_deg` 可选；给出时须有限，否则需要本命上升点
     有限作为起点；
   - `direction` 复用 `ProfectionDirection`（默认 `Direct`，可选
     `Converse`）。
2. 新增 `MedievalProfectionAspect`：
   - `body`：本命七古典行星；
   - `aspect`：`Conjunction`/`Sextile`/`Square`/`Trine`/`Opposition`；
   - `age_years`：精确相位年龄（年，可为 0）；
   - `jd_tdb`：`chart.request.jd_tdb + age_years × year_days`；
   - `progressed_longitude_deg`：该处推进黄经目标 `normalize(planet ± exact_angle)`。
3. 新增 `medieval_profection_aspects(chart, options)`：
   - 起点默认本命上升点（或显式 `origin_longitude_deg`），归一到
     `[0, 360)`；直接方向推进 `origin + 30 × age`，`Converse` 为
     `origin − 30 × age`；
   - 对每颗本命七古典行星与五个主相位（合/冲的两个方向相同只取一次，
     六合/刑/拱各取 `planet ± exact` 两个方向），解析求
     `normalize(±(target − origin)) = base`，年龄为
     `(base + 360k) / 30`（`k ≥ 0`）；
   - 返回 `[0, max_age_years]` 内全部事件；结果按 `age_years` 升序、
     年龄相同时按 `body` 再按 `aspect` 的枚举序排列；
   - 只读取 `chart.request.jd_tdb`、本命七古典黄经与（未给起点时的）
     上升点；不要求宫头、中天、速度、相位表、地点或地球定向，不调用
     星历、不修改 `Chart`；
   - 错误：`year_days` 非正/非有限；`max_age_years` 非正/非有限/超过
     10000；`direction` 非法；`origin_longitude_deg` 非有限；未给起点且
     上升点非有限；`natal jd_tdb` 非有限；七古典黄经非有限或缺少七古典；
     生成的事件时间非有限。错误带 `medieval profection aspects` 上下文。
4. 不评分、不修改 `medieval_profection_at`；不包含整宫小限年/月/日序号、
   上升/中天或其他点的相位、其他时间键、容许度非零的相位搜索、盘面
   或 LAP。

## 验证

- 桩测试覆盖（起点 0°、顺行）：
  - Sun 60°：合相 age 2（落点 60°）、六合 age 4（落点 120°）与 age 0
    （落点 0°）；Moon 0°：合相 age 0、刑 age 3（90°）；Venus 150°：
    冲 age 11（330°）；Mars 180°：拱 age 10（300°）；Saturn 240°：
    六合 age 6（180°）；每个事件的 `jd_tdb = natal + age × 365.2422`；
  - 结果按年龄、再按 body、aspect 枚举序排列；
  - `Converse` 时 Sun 合相为 age 10；显式起点 60° 时 Sun 合相为 age 0；
  - `max_age_years` 11.99 不含 age 12、12.0 含 age 12；
  - 速度/黄纬/中天/宫头/外行星非有限不影响结果；缺上升、非有限本命
    时刻、缺古典、非有限黄经、零/非有限年长、零年龄上限、10000.5 与
    非法方向、非有限起点返回错误；
- 真实 DE440s 对真实本命盘调用搜索，检查非空、排序、body/aspect 范围
  与 `jd_tdb` 公式；对每个事件调用 `medieval_profection_at` 核对
  `progressed_longitude_deg` 与事件落点一致（模 360）；`Converse` 非空；
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 来源

- 中世纪连续度数小限的 30°/年速率、年主星保留与推进相位用途沿用
  [ADR-0198](0198-western-medieval-profections.md) 所列公开来源
  （[从星座小限到度数小限](https://sectastrology.com/degree_profections/)、
  [Profections API](https://astrology-api.io/p/profections)、
  [Persian Degree-Based Profections](https://sevenstarsastrology.com/astrological-predictive-techniques-5-persian-degree-based-style-profections/)）；
- 本仓库按 ADR-0198 的既有推进口径与自身 `Chart` 黄经独立解析计算，
  不复制其代码、数据表、字符串表或资源；不包含上升/中天或虚点相位、
  其他起点体系、其他时间键、整宫序号或界面/LAP 接入。

## 后续

- 整盘旋转点列表由
  [ADR-0239](0239-western-medieval-profection-points.md) 的
  `medieval_profection_points` 提供；本 ADR 的精确相位搜索规则不变。
- 上升/中天目标的精确相位搜索由
  [ADR-0240](0240-western-medieval-profection-angle-aspects.md) 的
  `medieval_profection_angle_aspects` 提供；本 ADR 的星体目标规则不变。
- 福点/精神点目标的精确相位搜索由
  [ADR-0243](0243-western-medieval-profection-lot-aspects.md) 的
  `medieval_profection_lot_aspects` 提供；本 ADR 的星体目标规则不变。
