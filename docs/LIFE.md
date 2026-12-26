# 十二宫与命宫、命度

本文记录十二宫过宫、命宫和命度的实现口径、数据来源与验证边界。

## 公共 API

- `qizheng::EarthlyBranch`：十二地支枚举，按子、丑、……、亥排列；
  序号从子为 0 起。它既表示十二宫宫支，也表示时支。
- `branch_name(...)`：返回“子”“丑”等中文名称。
- `branch_trigram(...)`：返回宫支所属的后天八卦卦名（坎、艮、震、巽、
  离、坤、兑、乾）；子坎，丑寅艮，卯震，辰巳巽，午离，未申坤，酉兑，
  戌亥乾；无效宫支返回空值。口径与来源见
  [ADR-0060](adr/0060-western-sign-branch-ruler-ring.md)。
- `BranchYinYang` / `branch_yin_yang(branch)` /
  `branch_yin_yang_name(...)`：宫支阴阳；子、寅、辰、午、申、戌为阳，
  丑、卯、巳、未、酉、亥为阴，无效输入返回空值。见
  [ADR-0195](adr/0195-qizheng-life-self-summary.md)。
- `palace_of_longitude(lambda, jd_tdb, options)`：输入日期的太阳视黄经，
  返回所在宫支。
- `palace_start_longitudes_deg(jd_tdb, options)`：返回十二宫宫支起点在
  日期真黄道上的视黄经，数组下标与 `EarthlyBranch` 枚举一致。
- `life_palace(sun_palace, hour_branch)`：由太阳宫支和时支求命宫支。
- `life_degree(sun_mansion, sun_palace, hour_branch)`：由太阳的黄道宿度、
  太阳宫支和时支求命宫、命度及量天尺位置。
- `life_point(sun_longitude, jd_tdb, hour_branch, options)`：上述步骤的
  一站式组合，输入太阳视黄经与 TDB 儒略日。
- `house_name(house)` / `house_of(branch, life_palace)` /
  `branch_of_house(house, life_palace)`：人事宫名称与由命宫起宫位；
  见 [HOUSES.md](HOUSES.md)。
- `self_palace(...)` / `self_point(...)`：与命宫/命度并列的身宫/身度；
  取法与身度定义见 [SELF.md](SELF.md)。
- `life_self_summary(chart)`：由已排好的 `Chart` 汇总命宫/身宫的宫支、
  宫支阴阳、宫主（命主/身主）、命度/身度与宿度主（度主），返回
  `LifeSelfSummary`；见下节与
  [ADR-0195](adr/0195-qizheng-life-self-summary.md)。

## 十二宫过宫

十二宫边界来自 GoodStar `qizheng-data` v1.0.0 的
`shoushi-mansions.json` 中的 `palaces`（原数据以《元史》卷五十四等为据）。
每条边界是“某宿某度（黄道古度）”。把该宿的古度换成现代度后，加上
授时历黄道宿度的同一岁差修正，得到边界在日期视黄经上的位置。

`palace_of_longitude` 在黄道箕宿初度尺度上计算位置 `x`（与二十八宿
定位使用同一公式），然后在十二个宫界中寻找落在 `x` 之后最近的边界，
所见宫支即该宫。宫界按数据原样使用，不假设每宫恰好 30 度。

命宫要求输入**时支**。本库不在内部处理时区和夏令时；调用方或应用层
必须先得到当地民用时并确定时支，再把时支传入。这是本项目当前明确
划在领域库之外的输入责任。

## 命宫

采用《张果星宗》《星学大成》一系口径，按 GoodStar `qizheng-data` 的
[`methods.json`](../third_party/goodstar/methods.json)
中 `lifePalace` 方法实现：

```text
steps = (3 - hour_branch_index) mod 12
life_palace_index = (sun_palace_index + steps) mod 12
```

序号从子为 0 起。`life_palace` 直接实现该式；`life_degree` 和
`life_point` 内部使用同一个步骤数。

命宫确定后，可按 [HOUSES.md](HOUSES.md) 的《果老星宗》宫序安立十二人事宫。
本库把宫名独立为 `House`，不改变现有命宫/命度返回值。

## 命度与量天尺

数据来自 GoodStar `qizheng-data` v1.0.0 的 `life-degree-ruler.json`。
量天尺一周 360 度，从角宿初度起，按二十八宿次序排列；每宿宽度由授时历
**赤道宿度**乘 `360 / 365.2575` 得到。GoodStar 明确说明，尺上取赤道宿度
是它根据《郑氏星案》四十盘选定的口径，并非古籍明文。

命度步骤：

1. 求太阳在授时历黄道宿度中的宿与入宿度；
2. 取该宿在量天尺上的起点，加上太阳的黄道入宿度；
3. 按 `steps` 减去 `30 × steps` 度，得到量天尺上的位置；
4. 在量天尺上按各宿起点定位，得到命度所在的宿与入宿度；
5. 入宿度可同时用 360 度制和古度（一周 365.2575 古度）表示。

`life_degree` 的 `sun_mansion` 必须是黄道宿度上的 `MansionPosition`；
返回的 `LifePoint::position` 则是量天尺（赤道宿度制）上的位置。
`LifePoint::ruler_position_deg` 是从角宿初度量起的量天尺位置。
大限起岁使用同一量天尺位置与过宫宫界，见 [LIMITS.md](LIMITS.md)。

## 命身宫度摘要

`life_self_summary(chart)` 把已排好的 `Chart` 中命宫/命度与身宫/身度
汇总为两个 `PalaceDegree`：

- `PalaceDegree` 含 `palace`（宫支）、`yin_yang`（宫支阴阳）、
  `palace_ruler`（宫主；命宫时即命主、身宫时即身主）、`position`
  （命度或身度的宿与入宿度）与 `degree_ruler`（宿度主，即度主）；
- `LifeSelfSummary` 含 `life` 与 `self` 各一个上述结构。

命主/身主取宫支主星，与本仓库星格中命主/身主的取法一致；命度主/身度主
另由宿度主给出。命度仍取量天尺（`LifePoint::position`），身度仍取太阴的
授时历黄道宿度（`SelfPoint::position`）；`self.palace` 仍由
`SelfPalaceModel` 决定。摘要不新增另一套宫内数字度数，也不改变既有
坐标或身宫取法。

`branch_yin_yang` 按宫支奇偶判断：子、寅、辰、午、申、戌为阳，丑、卯、
巳、未、酉、亥为阴；`branch_yin_yang_name` 返回“阴/阳”。该阴阳只表示
宫支本身，不涉及年干、昼夜或“阳男阴女”。

函数只读 `chart.life`/`chart.self`，不调用星历；宫支或宿非法、入宿度
非有限或越出 `[0,360)`、古度负或非有限、查表缺少宫主/度主时返回带
`life self summary` 上下文的错误。口径见
[ADR-0195](adr/0195-qizheng-life-self-summary.md)。

## 验证

测试数据取自 GoodStar `zheng-charts.json`（CC BY 4.0）中部分星案，
并不是把四十盘全部导入回归：

- 用图上打印的太阳宫支和时支，核对六张星案的命宫；
- 用图上打印的太阳宿度中值（整数度取 `degree + 0.5`），核对四张星案的
  命度；按 GoodStar 的中值比较法，资料中的命度均在 1 古度以内；
- 用 GoodStar 示例由推定 `jdUt` 和低精度太阳视黄经重算的六张星案
  （第 1、2、25、30、34、40 盘），核对 `life_point` 的命宫、命宿和
  命度；第 34 盘的命度极靠近翼宿初度，也用于边界回归。

GoodStar README 报告其自身重算四十盘的结果为：命宫 40/40 相同，
命度相差不到 2 度者 39/40。该全量结果尚未作为本仓库测试导入。

测试中使用的 `jd` 是 GoodStar 的推定 `jdUt`；它只进入本项目的岁差项，
在元代日期上 UT/TDB 差别远小于测试阈值。完整的时间尺度输入应使用
`time.hpp` 的显式转换。

## 尚未实现

- 星格等规则；
- 完整四十盘数据集的导入与回归。
- 五行生克制化、独立“殿”状态、现代 360° 宿制与其他身宫取法。

## 数据与许可

宿度与十二宫数据来自 GoodStar `qizheng-data`（CC BY 4.0）；量天尺
数据亦来自该数据集（CC BY 4.0），其原书出处记录在
`life-degree-ruler.json` 的 `sources` 中；命宫/命度规则来自已导入的
`methods.json`。版本、文件哈希、修改说明与署名见
[GOODSTAR-DATA.md](GOODSTAR-DATA.md)。
