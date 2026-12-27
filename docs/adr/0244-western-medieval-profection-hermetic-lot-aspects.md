# ADR-0244：西洋中世纪小限七赫尔墨斯点精确相位搜索

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增
  `medieval_profection_hermetic_lot_aspects`；复用
  `MedievalProfectionLotAspect` 与 `MedievalProfectionAspectOptions`；
  位于 `qizheng::western` 核心库；不修改 `medieval_profection_lot_aspects`、
  `hermetic_lots`、`part_of_fortune`、`Chart`、星历、盘种、应用界面或
  LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、相关 ADR 的后续说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0159](0159-western-hermetic-lots.md) 的七赫尔墨斯点、
  [ADR-0198](0198-western-medieval-profections.md) 的连续度数小限、
  [ADR-0238](0238-western-medieval-profection-aspects.md) 的行星目标相位
  搜索与 [ADR-0243](0243-western-medieval-profection-lot-aspects.md) 的
  福点/精神点目标扩展
- 决定：沿用同一解析口径，把目标扩展到 `hermetic_lots` 的全部七个点；
  直接复用 `hermetic_lots` 的公式与校验，不新增点公式

## 背景

[ADR-0243](0243-western-medieval-profection-lot-aspects.md) 把连续度数
小限的精确相位目标扩展到本命福点与精神点，但仍只覆两个点。项目已有
[ADR-0159](0159-western-hermetic-lots.md) 的 `hermetic_lots`，可给出
福点、精神点、爱欲点、必然点、勇气点、胜利点与复仇点七个赫尔墨斯点的
黄经与落宫。本轮把这七个点全部接入同一解析式，补齐“其他赫尔墨斯点”
的目标缺口。

## 决定

1. 新增函数
   `medieval_profection_hermetic_lot_aspects(chart, options)`，返回
   `std::vector<MedievalProfectionLotAspect>`（复用 ADR-0243 的事件
   结构；`lot` 取七个 `LotKind` 之一）。
2. 选项复用 `MedievalProfectionAspectOptions`：
   - `year_days` 默认 365.2422，须有限且为正；
   - `max_age_years` 默认 100，须有限、为正且不超过 10000；
   - `origin_longitude_deg` 可选，给出时须有限；未给出时起点取本命
     上升点；起点每年按 30° 连续推进（`Converse` 为 −30°/年）；
   - `direction` 复用 `ProfectionDirection`。
3. 先用 `hermetic_lots(chart)` 取七个点，错误原样传播；七个点的黄经
   若出现非有限值则返回
   `medieval profection hermetic lot aspects requires finite
   hermetic lot longitudes`。因 `hermetic_lots` 需要日、月、水、金、
   火、木、土七古典行星、上升点、宫头、地球定向、真黄赤交角与地点
   有效，本函数同样要求这些输入；不要求速度、黄纬（太阳黄纬由
   `hermetic_lots` 要求）或相位表。
4. 对七个目标与合、六合、刑、拱、冲五个托勒密主相位（合/冲只取一次，
   六合/刑/拱取正反双向），解析求
   `origin ± 30 × age ≡ lot ± exact_angle (mod 360)`；返回
   `[0, max_age_years]` 内全部事件，按 `age_years`、`lot`、`aspect`
   的枚举序排列；事件含 `lot`、`aspect`、`age_years`、`jd_tdb =
   natal + age × year_days` 与 `progressed_longitude_deg`。
5. 不包含其他阿拉伯点、其他星体/角度/虚点目标、其他时间键、容许度
   非零搜索、整宫小限序号或盘面/LAP。

## 验证

- 桩测试（太阳 0°、月亮 90°、水星 10°、金星 20°、火星 30°、木星 40°、
  土星 50°、天王/海王/冥王 60/70/80°；真黄赤交角 23.4392911°、视线经时
  0°、赤道地点、上升 100°、中天 10°、宫头从 100° 每 30°）：
  - 先用 `hermetic_lots` 复核昼生七点：福 190°、精神 10°、爱欲 110°、
    必然 280°、勇气 260°、胜利 130°、复仇 240°；
  - `max_age_years=3` 得到 18 个事件，逐项核对年龄、`lot`、`aspect`、
    推进黄经与 `jd_tdb`：福点刑（0/3 岁）与合（3 岁）、精神点刑（0 岁）
    与冲（3 岁）、必然点冲（0 岁）/拱（2 岁）/刑（3 岁）、爱欲点合
    （1/3 岁）与六合（7/3 岁）、复仇点拱（2/3 岁）/刑（5/3 岁）/六合
    （8/3 岁）、胜利点合（1 岁）/六合（3 岁）、勇气点拱（4/3 岁）/刑
    （7/3 岁）；
  - 排序按年龄、`lot`、`aspect`；
  - 原 `medieval_profection_lot_aspects` 仍只返回福点/精神点目标；
  - 天王/海王/冥王、速度、月亮黄纬非有限不影响结果；
  - 错误路径覆盖缺古典行星、宫头非有限、缺上升（无起点与给出显式起点）、
    非有限本命、零年长、零年龄上限、10000.5 上限、非法方向、非有限
    起点。
- 真实 DE440s：
  - 用 `hermetic_lots` 独立取七点；调用搜索核对非空、按年龄/`lot`/
    `aspect` 排序；
  - 每个事件核对 `jd_tdb`、用 `medieval_profection_at` 核对推进黄经
    （模 360），并把推进黄经与对应点的角距与事件相位角核对；`Converse`
    非空。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；本轮未改动应用代码，界面与截图未改动；本地 Markdown 链接
  无缺失。

## 来源

- 连续度数推进与相位解析沿用
  [ADR-0198](0198-western-medieval-profections.md)、
  [ADR-0238](0238-western-medieval-profection-aspects.md) 与
  [ADR-0243](0243-western-medieval-profection-lot-aspects.md) 所列公开
  来源；
- 七赫尔墨斯点的公式与昼夜口径沿用
  [ADR-0159](0159-western-hermetic-lots.md)；
- 本仓库按既有公开规则与自身 `Chart` 独立计算，不复制任何软件代码、
  数据表、字符串表或资源；不包含其他阿拉伯点、其他目标或盘面/LAP。
