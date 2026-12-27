# ADR-0243：西洋中世纪小限福点与精神点精确相位搜索

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `MedievalProfectionLotAspect` 与
  `medieval_profection_lot_aspects`；位于 `qizheng::western` 核心库；
  不修改 `medieval_profection_at`、`medieval_profection_aspects`、
  `medieval_profection_angle_aspects`、`medieval_profection_points`、
  `part_of_fortune`、`Chart`、星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、相关 ADR 的后续说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0198](0198-western-medieval-profections.md) 的连续度数
  小限、[ADR-0238](0238-western-medieval-profection-aspects.md) 的行星
  目标相位搜索、[ADR-0240](0240-western-medieval-profection-angle-aspects.md)
  的上升/中天目标扩展
- 决定：沿用同一解析口径，把目标扩展到本命福点（宿命的阿拉伯点）与
  精神点（福点关于上升点的镜像）；福点与昼夜判定复用 `part_of_fortune`

## 背景

[ADR-0238](0238-western-medieval-profection-aspects.md) 实现了连续度数
小限推进点与本命七古典行星的精确相位搜索，并明确“上升/中天或其他点
的相位”不在该轮范围；[ADR-0240](0240-western-medieval-profection-angle-aspects.md)
补了上升与中天，仍记“其他虚点”未做。福点（Part of Fortune）与精神点
（Lot of Spirit）是波斯-中世纪小限定时中最常用的虚点，本轮将这两个
目标接入同一解析式。

福点由 [ADR-0064](0064-western-part-of-fortune.md) 的
`part_of_fortune` 按昼夜公式求得；精神点沿用
[ADR-0179](0179-western-zodiacal-releasing-lot-start.md) 的镜像公式
`2 × 上升 − 福点`（等价于昼生上升 + 日 − 月、夜生上升 + 月 − 日）。

## 决定

1. 新增 `MedievalProfectionLotAspect`：
   - `lot`：目标点，只取 `LotKind::Fortune` 或 `LotKind::Spirit`；
   - `aspect`：`Conjunction`/`Sextile`/`Square`/`Trine`/`Opposition`；
   - `age_years`：精确相位年龄（年，可为 0）；
   - `jd_tdb`：`chart.request.jd_tdb + age_years × year_days`；
   - `progressed_longitude_deg`：该处推进黄经目标
     `normalize(lot ± exact_angle)`。
2. 复用 `MedievalProfectionAspectOptions`：
   - `year_days` 默认 365.2422，须有限且为正；
   - `max_age_years` 默认 100，须有限、为正且不超过 10000；
   - `origin_longitude_deg` 可选，给出时须有限；未给出时起点取本命
     上升点；起点仍按每年 30° 连续推进（`Converse` 为 −30°/年）；
   - `direction` 复用 `ProfectionDirection`。
3. 新增 `medieval_profection_lot_aspects(chart, options)`：
   - 先由 `part_of_fortune(chart)` 求福点，错误原样传播；再取
     精神点 `normalize(2 × 上升 − 福点)`；因福点需要昼夜判定，需要
     太阳/月亮位置、上升点、地球定向、真黄赤交角与地点有效（太阳
     黄纬由 `part_of_fortune` 要求）；不要求其他行星、宫头、速度或
     相位表；
   - 对福点、精神点与五个托勒密主相位（合/冲只取一次，六合/刑/拱
     取正反双向），解析求
     `origin ± 30 × age ≡ lot ± exact_angle (mod 360)`；
   - 返回 `[0, max_age_years]` 内全部事件，按 `age_years` 升序、再按
     `lot` 与 `aspect` 的枚举序排列；
   - 错误：`year_days` 非正/非有限；`max_age_years` 非正/非有限/超过
     10000；`direction` 非法；`origin_longitude_deg` 非有限；未给起点且
     上升非有限；本命时刻非有限；`part_of_fortune` 的全部错误（缺
     日月、太阳黄纬非有限、地球定向/黄赤交角/地点无效、缺上升等）；
     事件时间非有限。错误带 `medieval profection lot aspects` 上下文
     （`part_of_fortune` 错误原样传播）。
4. 不包含其他赫尔墨斯点、星体或角度目标、其他时间键、容许度非零的
   相位搜索、整宫小限序号或盘面/LAP。

## 验证

- 桩测试（太阳黄经 0°、月亮 100°、上升 100°、视线经时 0°、真黄赤
  交角 23.4392911°、赤道地点，昼夜为昼）：
  - 福点 = 200°、精神点 = 0°（与 `part_of_fortune` 复核）；
  - 顺行 `max_age_years=12` 的 16 个事件逐项核对年龄、`lot`、
    `aspect`、`progressed_longitude_deg` 与 `jd_tdb`，覆盖福点的刑
    （1/3、19/3 岁）、六合（4/3、16/3 岁）、合（10/3 岁）、拱（22/3、
    34/3 岁）、冲（28/3 岁），精神点的拱（2/3、14/3 岁）、冲（8/3 岁）、
    合（26/3 岁）、六合（20/3、32/3 岁）、刑（17/3、35/3 岁），并核对
    排序；
  - `Converse` 的福点拱（20/3 岁落 80°）与精神点刑（10/3 岁落 90°）；
  - 显式起点 0° 时精神点合相为 0 岁与 12 岁；
  - 夜生盘（太阳 180°）：福点 180°、精神点 20°，福点合相 80/3 岁、
    精神点合相 280/3 岁；
  - 其他行星、月亮黄纬与速度、宫头非有限不影响结果；
  - 错误路径覆盖缺月亮、太阳黄纬非有限、地球定向非有限、非法地点、
    缺上升（无起点与给出显式起点）、非有限本命、零年长、零年龄上限、
    10000.5 上限、非法方向与非有限起点。
- 真实 DE440s：
  - 由真实本命盘 `part_of_fortune` 求福点并镜像求精神点；调用搜索，
    核对非空、按年龄与 `lot`/`aspect` 排序；
  - 对每个事件核对 `jd_tdb`，用 `medieval_profection_at` 核对推进
    黄经（模 360），并把推进黄经与对应福点/精神点的角距与事件相位角
    核对；`Converse` 非空。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；本轮未改动应用代码，界面与截图未改动；本地 Markdown 链接
  无缺失。

## 来源

- 连续度数推进与相位解析沿用
  [ADR-0198](0198-western-medieval-profections.md)、
  [ADR-0238](0238-western-medieval-profection-aspects.md) 与
  [ADR-0240](0240-western-medieval-profection-angle-aspects.md) 所列
  公开来源
  （[从星座小限到度数小限](https://sectastrology.com/degree_profections/)、
  [Profections API](https://astrology-api.io/p/profections)、
  [Persian Degree-Based Profections](https://sevenstarsastrology.com/astrological-predictive-techniques-5-persian-degree-based-style-profections/)）；
- 福点公式沿用 [ADR-0064](0064-western-part-of-fortune.md)，精神点
  镜像公式沿用
  [ADR-0179](0179-western-zodiacal-releasing-lot-start.md)；
- 本仓库按既有公开规则与自身 `Chart` 独立计算，不复制任何软件代码、
  数据表、字符串表或资源；不包含其他赫尔墨斯点、其他目标或盘面/LAP。

## 后续

- 七赫尔墨斯点目标的精确相位搜索由
  [ADR-0244](0244-western-medieval-profection-hermetic-lot-aspects.md) 的
  `medieval_profection_hermetic_lot_aspects` 提供；本 ADR 的两点接口与
  公式不变。
