# ADR-0202：西洋主限：十曜至四角点弧方向

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `PrimaryDirectionTarget`、
  `primary_direction_target_name`、`PrimaryDirectionOptions`、
  `PrimaryDirection`、`PrimaryDirectionSet` 与 `primary_directions`；
  实现位于 `qizheng::western` 核心库；不修改 `Chart`、既有相位表/
  推运/盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 后续扩展：[ADR-0255](0255-western-primary-direction-in-zodiaco.md) 追加
  `InZodiaco` 选项；[ADR-0264](0264-western-primary-direction-between-bodies.md)
  追加行星至行星的 Placidus 比例半日弧；本 ADR 的星体至四角点结果不变
- 承接：[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 24 域
  “特殊盘型”的“主限”缺口，以及 [ADR-0016](0016-western-astrology-and-chart-menu.md)
  的西洋盘范围
- 决定：实现十曜到中天/天底/上升/下降的 in-mundo 直接/逆向弧方向；
  不实现行星至行星主限、黄道投影方向、平行/反平行、半日弧/极球法
  或页面

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 24 域已有龙首盘与泛音盘
领域 API，但没有主限。公开的主限定义以日周运动旋转天球，由主星
（significator）与象征星（promittor）的赤道弧距离确定主限时刻；主限
时间键再把弧长换算为年龄。已有接口中，次限/三限/太阳弧都是另一种
时间术；本仓库尚无主限弧方向。

本仓库已有十曜的视黄经/黄纬、日期真赤道转换、GAST、真黄赤交角与
地理坐标，足以实现“十曜到四角点”的核心日周弧。主限的完整体系还包括
行星至行星的黄道/黄道投影方向、半日弧与极球法、平行/反平行和多种
时间键；本轮只实现本可用于验证的最小子集，不把范围外的结果混入本 API。

## 决定

1. 新增 `PrimaryDirectionTarget`（`Midheaven`、`ImumCoeli`、
   `Ascendant`、`Descendant`）与 `primary_direction_target_name`
   （“中天”“天底”“上升”“下降”，未知为空）。
2. 新增 `PrimaryDirectionOptions`：
   - `arc_deg_per_year` 默认 `1.0`，即 Ptolemy 键（1° = 1 年）；
     Naibod 键可用约 `0.9856`，其他键可显式传入正数；
   - `year_days` 默认 `365.2422`，仅用于把符号年龄换算为 TDB 天；
     两者均须有限且大于 0。
3. 由十曜的视黄经/视黄纬与 `Chart::orientation::true_obliquity_deg`
   求日期真赤道坐标 `RA`（`[0,360)`）与 `δ`（`[-90,90]`）；以本命
   地理纬度 `φ`、地理经度与 `orientation.gast_deg` 求地方视恒星时
   `RAMC`（`[0,360)`），并令：
   - 斜升差 `AD = asin(tan φ tan δ)`（带符号）；
   - 斜升 `OA = RA - AD`、斜降 `OD = RA + AD`；
   - 十曜到角点的直接弧为：
     - 中天：`RA - RAMC`；
     - 天底：`RA - (RAMC + 180°)`；
     - 上升：`OA - (RAMC + 90°)`；
     - 下降：`OD - (RAMC + 270°)`；
   - 上述差归一到 `[0,360)`；绝对值小于 `1e-9°` 的弧视为出生时精确。
4. 每条 `PrimaryDirection` 同时给直接与逆向弧：
   - `direct_arc_deg` 沿日周运动方向（地方视恒星时增加方向）；
   - `converse_arc_deg` 为反方向弧；非零时二者之和为 360°，精确时
     二者均为 0；
   - `direct_years = direct_arc_deg / arc_deg_per_year`，
     `converse_years = -converse_arc_deg / arc_deg_per_year`（精确时为 0）；
   - `direct_jd_tdb` / `converse_jd_tdb` 以本命 TDB 加上
     `years * year_days` 的符号映射，是时间键的算术结果，不是星历时刻
     搜索或真实天象事件。
5. `PrimaryDirectionSet` 保存 `natal_jd_tdb`、`ramc_deg`、采用的选项与
   `directions`；`directions` 按 `kBodyOrder` 排列星体、每个星体内按
   目标枚举序排列，固定 40 条。
6. 只读取十曜齐全的黄经/黄纬、本命 TDB、地点、GAST 与真黄赤交角；
   不读取宫头、本命上升/中天、宫位、速度、`Chart::aspects` 或 GMST，
   不调用星历、不修改 `Chart`。需要本命地点经度有限、纬度在
   `(-90,90)`；所有星体都必须有有限 `AD`，即 `tan φ tan δ` 落在
   `[-1,1]`；极轴上的星体或极圈外不能升落的星体返回错误。错误带
   `primary directions` 上下文。
7. 不包含：行星至行星主限、黄道投影/恒星黄道主限、平行/反平行、
   半日弧/极球法、其他主限时间键、其他方向点、解释文本、页面或 LAP。

## 依据

- 主限由日周运动推动主星与象征星相遇、并以弧长换算年龄的功能定义
  参考 [Primary direction (astrology)](https://en.wikipedia.org/wiki/Primary_direction_%28astrology%29)；
- 斜升差、斜升/斜降、`OA = RA - AD`、四角点的弧差，以及主限对
  直接/逆向运动的区分，参考 Alan Leo 的公开文本
  [Primary Directions](https://archive.org/download/alan-leo-primary-directions/Alan%20Leo%20Primary%20Directions.pdf)
  与 [The Progressed Horoscope（含 The Art and Practice of Directing）](https://archive.org/stream/bub_gb_OY7ZLx4jQmcC/bub_gb_OY7ZLx4jQmcC_djvu.txt)；
  本仓库只按公开定义自行推导与实现，不复制其中的表格、示例或数值；
- Ptolemy 键（1° = 1 年）与 Naibod 键（约 0.9856°/年）的公开说明参考
  [Considerations 关于主限时间键的讨论](http://www.archive.org/download/considerations-21-1/considerations-08-4_text.pdf)；
  本仓库采用显式可覆盖的 `arc_deg_per_year`，不把某一历史键固定为
  唯一口径；TDB 符号年龄的 `year_days` 沿用既有次限/太阳弧约定；
- 赤经/赤纬、真黄赤交角、地方视恒星时的计算沿用本仓库既有
  [ADR-0013](0013-utc-ut1-delta-t-and-civil-time-input.md) 与
  `qizheng_ephemeris` 的地球定向实现。

## 验证

- `qizheng.western` 桩盘：
  - 以本命地点（40°N、30°E）、GAST 100°、真黄赤交角 23.4392911°
    求 RAMC 130°；将日、月、水、金分别放在计算所得的中天、天底、上升、
    下降黄经，核对对应弧为 0、直接/逆向年份与日期均在本命；
  - 核对太阳→天底直接/逆向弧各 180°，直接日期在本命后、逆向日期在本命
    前，并核对弧的先后符号；
  - 核对默认 1°/年、`year_days = 365.2422` 与 Naibod `0.9856` 时的
    弧长/years/日期；
  - 用含 5° 黄纬的木星与南赤纬的火星独立重算 RA/δ、AD、OA 后核对
    上升弧，确认黄纬与南赤纬参与且符号正确；
  - 覆盖 40 条顺序、目标名称、极轴星体、极圈纬度、缺曜、非有限/越界
    坐标、非有限/非法选项、无效地点与仅读取本命数据的错误路径；
    宫头、角度、GMST 与速度置为非有限值后结果不变。
- `qizheng.chart_jpl` 用真实 DE440s 本命盘核对：
  - 40 条主限与选项回显、RAMC、弧、years 与符号日期；
  - 以本命角点的中天/上升/下降黄经独立核对 RAMC、OA 与 OD 的角点关系；
  - 逐星逐角独立重算 RA/δ、AD、OA/OD 与直接弧，覆盖含黄纬的真实星体。
- 三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
  本地 Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- 领域层可在没有星历搜索、宫位制或页面依赖的情况下生成十曜至四角点的
  主限直接/逆向弧与符号日期；第 24 域仍为“部分”，因为行星至行星主限、
  黄道投影、平行/反平行、半日弧/极球法与页面仍未实现；25 域总体计数
  保持 **完整 8、部分 17、缺 0**；
- 既有本命盘、推运、相位、盘种、应用界面与 29 条 LAP 不受影响；
- 后续可在本结构上增加其他主限类型与页面，但不得把本核心的 in-mundo
  四角点结果宣称为完整主限。

## 来源与边界

本 ADR 只使用公开的主限概念、球面天文公式与本仓库既有地球定向口径。
没有引入新的第三方星历、数据表、表格、示例或运行时依赖；不声称与任何
商业软件的主限算法、时间键、容许度、排序或页面呈现一致。
