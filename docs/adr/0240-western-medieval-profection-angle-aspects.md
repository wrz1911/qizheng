# ADR-0240：西洋中世纪小限上升与中天精确相位搜索

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `MedievalProfectionAngleAspect` 与
  `medieval_profection_angle_aspects`；位于 `qizheng::western` 核心库；
  不修改 `medieval_profection_at`、`medieval_profection_aspects`、
  `medieval_profection_points`、`Chart`、星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、相关 ADR 的后续说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0198](0198-western-medieval-profections.md) 的中世纪连续
  度数小限与 [ADR-0238](0238-western-medieval-profection-aspects.md) 的
  精确相位搜索
- 决定：沿用 ADR-0238 的解析口径，把目标从本命七古典行星扩展到本命
  上升点与中天；复用同一选项结构，不引入新时间键、容许度或搜索

## 背景

[ADR-0238](0238-western-medieval-profection-aspects.md) 实现了连续度数
小限推进点与本命七古典行星五主相位的精确相位搜索，并明确“上升/中天
或其他点的相位”不在该轮范围。连续度数小限的常见用法是把推进上升与
本命盘上的点成相定时，上升与中天作为本命盘的基本角点，自然属于该类
目标。

本轮只把目标集从七古典行星扩展到本命上升与中天：推进与求解方式完全
沿用 ADR-0238，因此不需要容许度、步进或数值求根，也不涉及虚点、中点
或其他本命点。

## 决定

1. 新增 `MedievalProfectionAngleAspect`：
   - `point`：被相位目标，只取 `ChartPoint::Ascendant` 或
     `ChartPoint::Midheaven`；
   - `aspect`：`Conjunction`/`Sextile`/`Square`/`Trine`/`Opposition`；
   - `age_years`：达成精确相位的年龄（年，可为 0）；
   - `jd_tdb`：`chart.request.jd_tdb + age_years × year_days`；
   - `progressed_longitude_deg`：该处推进黄经目标
     `normalize(angle ± exact_angle)`。
2. 复用 `MedievalProfectionAspectOptions`：
   - `year_days` 默认 365.2422，须有限且为正；
   - `max_age_years` 默认 100，须有限、为正且不超过 10000；
   - `origin_longitude_deg` 可选，给出时须有限；未给出时起点取本命
     上升点；起点仍按每年 30° 连续推进（`Converse` 为 −30°/年）；
   - `direction` 复用 `ProfectionDirection`。
3. 新增 `medieval_profection_angle_aspects(chart, options)`：
   - 对每个目标（先上升、后中天）与五个主相位，解析求
     `origin ± 30 × age ≡ target ± exact_angle (mod 360)`；合/冲只取
     一次，六合/刑/拱取正反双向；
   - 返回 `[0, max_age_years]` 内全部事件，按 `age_years` 升序、再按
     `point` 与 `aspect` 的枚举序排列；
   - 只读取 `chart.request.jd_tdb`、`chart.angles.ascendant_deg` 与
     `chart.angles.midheaven_deg`；不要求七古典行星、宫头、速度、黄纬、
     相位表、地点或地球定向，不调用星历、不修改 `Chart`；
   - 错误：`year_days` 非正/非有限；`max_age_years` 非正/非有限/超过
     10000；`direction` 非法；`origin_longitude_deg` 非有限；未给起点且
     上升非有限；本命时刻非有限；上升或中天非有限（两处都是目标，显式
     起点不豁免）；生成的事件时间非有限。错误带
     `medieval profection angle aspects` 上下文。
4. 不包含星体目标、其他虚点（福点、交点、莉莉丝、近地点、宿命点）、
   中点、其他时间键、容许度非零的相位搜索、整宫小限序号或盘面/LAP。

## 验证

- 桩测试（本命上升 0°、中天 90°、`max_age_years=12`）：
  - 顺行 18 个事件逐项核对年龄、`point`、`aspect`、
    `progressed_longitude_deg` 与 `jd_tdb`，覆盖上升合相（0、12 岁）、
    六合（2、10 岁）、刑（3、9 岁）、拱（4、8 岁）、冲（6 岁），以及
    中天合相（3 岁）、六合（1、5 岁）、刑（0、6、12 岁）、拱（7、11 岁）、
    冲（9 岁），并核对按年龄、`point`、`aspect` 的排序；
  - `Converse` 事件数相同，上升刑 3 岁落 270°、中天合相 9 岁落 90°；
  - 显式起点 60°：中天合相 1 岁落 90°、上升合相 10 岁落 0°；
  - 十曜黄经/黄纬/速度、宫头、地球定向与地点全为非有限值不影响结果；
  - 错误路径覆盖缺上升（无起点与给出显式起点）、缺中天、非有限本命
    时刻、零年长、零年龄上限、10000.5 上限、非法方向、非有限起点。
- 真实 DE440s：
  - 对真实本命盘调用搜索，核对非空、按年龄与 `point`/`aspect` 排序；
  - 对每个事件核对 `jd_tdb = natal + age × 365.2422`，用
    `medieval_profection_at` 核对推进黄经（模 360），并把推进黄经与本命
    上升/中天的角距与事件相位角核对；
  - `Converse` 非空。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 来源

- 沿用 [ADR-0198](0198-western-medieval-profections.md) 与
  [ADR-0238](0238-western-medieval-profection-aspects.md) 所列中世纪
  连续度数小限公开来源
  （[从星座小限到度数小限](https://sectastrology.com/degree_profections/)、
  [Profections API](https://astrology-api.io/p/profections)、
  [Persian Degree-Based Profections](https://sevenstarsastrology.com/astrological-predictive-techniques-5-persian-degree-based-style-profections/)）；
- 本仓库按 ADR-0238 的既有解析口径与自身 `Chart` 上升/中天黄经独立计算，
  不复制其代码、数据表、字符串表或资源；不包含其他本命点、其他时间键
  或盘面/LAP 接入。

## 后续

- 福点/精神点目标的精确相位搜索由
  [ADR-0243](0243-western-medieval-profection-lot-aspects.md) 的
  `medieval_profection_lot_aspects` 提供；本 ADR 的上升/中天目标规则
  不变。
