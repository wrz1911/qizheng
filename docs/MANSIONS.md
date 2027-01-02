# 二十八宿与距星

本文记录当前实现的二十八宿宿度定位、距星位置、数据来源和精度边界。

## 公共 API

- `qizheng::Mansion`：二十八宿枚举，按传统顺序从角宿起；枚举值与
  GoodStar 的宿 id（`jiao`、`kang`、……、`zhen`）对应。
- `mansion_name` / `mansion_id`：返回中文宿名与 GoodStar id。
- `MansionScheme::Shoushi` 与 `MansionOptions`：显式宿制选择。
  当前只定义授时历黄道宿度；其他宿制必须有明确口径后再加入。
- `locate_mansion(apparent_ecliptic_longitude_deg, jd_tdb, options)`：
  输入日期的视黄经和 TDB 儒略日，返回宿名、360 度制入宿度
  `degree` 与古度 `ancient_degree`。
- `mansion_start_longitudes_deg(jd_tdb, options)`：返回各宿起点在日期
  真黄道上的视黄经，数组下标与 `Mansion` 枚举一致。
- `mansion_star_position(mansion, jd_tdb, set)`：返回距星的日期真赤道
  坐标（真春分点）。`MansionStarSet::Standard` 为标准今距星；
  `MansionStarSet::ShoushiHistorical` 仅把觜、参换成授时历异说。
- `modern_mansion_start_longitudes_deg(jd_tdb)`：
  `locate_modern_mansion(apparent_ecliptic_longitude_deg, jd_tdb)`：现代
  360° 宿度（星历层，需 `Qizheng::Ephemeris`）：以标准今距星的日期
  真黄道视黄经为各宿起点，返回 28 宿起点与入宿度（360 度制与古度）；
  只采用 `Standard` 距星集，不改变授时历宿度；见下节与
  [ADR-0301](adr/0301-qizheng-modern-360-mansion-scheme.md)。

## 《宿曜经》二十七宿（除牛）三九关系与配宿

《文殊师利菩萨及诸仙所说吉凶时日善恶宿曜经》（不空译、杨景风注）使用**不含牛宿的二十七宿**（角起，斗后接女，27 宿循环），与本页前文的二十八宿距星/宿度天文计算是不同体系。领域接口位于 `include/qizheng/suyao.hpp`（`qizheng_core`）：

- **二十七宿固定环序**：`0` 角、`1` 亢、`2` 氐、`3` 房、`4` 心、`5` 尾、`6` 箕、`7` 斗、`8` 女、`9` 虚、`10` 危、`11` 室、`12` 壁、`13` 奎、`14` 娄、`15` 胃、`16` 昴、`17` 毕、`18` 觜、`19` 参、`20` 井、`21` 鬼、`22` 柳、`23` 星、`24` 张、`25` 翼、`26` 轸；用 `is_valid_suyao_mansion`、`suyao_mansion_name`、`suyao_mansion_index_from_name` 互查。
- **三九关系**：以本命宿为起点顺数偏移 `k = (t − m) mod 27`，`k=0/9/18` 分别为命/业/胎，其余按 `k%9` 依次为荣、衰、安、危、成、坏、友、亲，共 `SuyaoRelation` 十一类。`suyao_relation_between(ben_ming, other)` 返回单向押宿结果（含 `row` 1..3 与行内位次 1..9），`suyao_three_nine_table` 返回 27 项完整有序表。
- **月望宿与值日/本命宿**：农历正月..十二月的望宿依次为翼、角、氐、心、箕、女、室、娄、昴、觜、鬼、星（景风注唐之各月，`suyao_wang_mansion`）。农历日 `d` 的值日宿 = `(W + d − 15) mod 27`（逆顺数法 `suyao_lunar_day_mansion`），与“加十三顺除”略算法（`suyao_lunar_day_mansion_jia13`，前进 `d + 12` 步）数学恒等。原书“以生日为宿直、为命宿”，故 `suyao_birth_mansion` 与生日值日宿相同；`suyao_birth_mansion_from_civil` 可直接由公历民用日（`CivilDateTime`）转农历求本命宿。
- **明确不做的部分**：① 不混用经后所附**含牛宿的二十八宿《大唐月建图》**（该图正月朔为虚、二月朔为室，与正文 27 宿略算法正月朔为室、二月朔为奎不同表）；② **闰月**配宿在原书正文中无统一规定，传入 `is_leap_month=true` 或转换结果遇闰月时显式报错；③ **不输出吉凶宜忌断语**（不同传本对业宿吉凶记载相反，结交“五善”是否含安宿亦有异文）。

应用层视图 `make_suyao_view_model`（参数 `--suyao-natal` 可指定本命宿，默认按盘时刻 `jd_tdb` 对应农历生日）与只读 LAP `state.suyao`/`state.suyao_list` 见 [ADR-0581](adr/0581-suyao-27-mansion-three-nine-and-birth-mansion.md)。

## 授时历黄道宿度

数据来自 GoodStar `qizheng-data` v1.0.0 的 `shoushi-mansions.json`，
原数据以《元史》卷五十四等古籍为据。使用的常数：

- 周天：`365.2575` 古度，`1 古度 = 360 / 365.2575` 现代度；
- 历元：至元辛巳天正冬至，`epochJdUt = 2188925.23667`；
- 历元冬至点在黄道箕宿 `9.2217` 古度；
- 黄道宿度（古度）按角、亢、氐、房、心、尾、箕、斗、牛、女、虚、危、
  室、壁、奎、娄、胃、昴、毕、觜、参、井、鬼、柳、星、张、翼、轸。

GoodStar 给定的换算为：

```text
p(T) = (5028.796195 T + 1.1054348 T^2 + 0.00007964 T^3
        - 0.000023857 T^4 - 0.0000000383 T^5) / 3600      [度]
T  = (JD - 2451545) / 36525
x  = λ - 270 + 9.2217 × 360 / 365.2575 - (p(T) - p(T0))   [模 360]
```

其中 `λ` 是日期的视黄经，`x` 是离箕宿初度的度数；从箕宿起按黄道宿度
依次减去，得到宿与入宿度。实现用 TDB 计算 `T`；源方法用 UT，二者差别
远小于当前宿度测试阈值（毫角秒以下）。

宿度边界规则：点正好落在边界时归入从该边界开始的宿，入宿度为 0。
实现使用 `1e-12` 度的内部容差消除浮点舍入对边界的影响。

独立参考值（由 GoodStar 的 Python 示例算法和同一数据计算）：

| JD (TDB) | 视黄经 λ | 结果 |
|---|---|---|
| 2188925.23667（历元） | 270° | 箕，9.2217 古度 |
| 2451545.0（J2000） | 280.3681652853° | 箕，9.566867 古度 |
| 2461000.5（2025） | 238.9218972374° | 氐，13.248386 古度 |

### 现代 360° 宿度（星历层独立 API）

`qizheng::modern_mansion_start_longitudes_deg(jd_tdb)` 与
`qizheng::locate_modern_mansion(apparent_ecliptic_longitude_deg, jd_tdb)`
（`qizheng/mansion_star.hpp`，实现位于 `qizheng_ephemeris`）以标准
今距星（`MansionStarSet::Standard`）的日期真赤道位置（`mansion_star_position`：
J2000 ICRS + 线性年自行 + IAU 2006 岁差 + IAU 2000B 章动，不含周年光行差/
视差/引力偏折/透视加速）经日期真黄赤交角（`earth_orientation`）转为
真黄道视黄经，作为 28 宿起点：

- 各宿界须按宿序递增（相邻宽度为正）且合计 360°，否则报错；宿 s 从
  本宿距星起点沿黄经递增到下宿起点（起点属于该宿、终点属于下宿）；
- 入宿度 `degree` 为 360 度制，`ancient_degree = degree × 365.2575/360`；
- 授时历觜/参异说（`ShoushiHistorical`）两颗星在现代黄经下次序互换，
  无法按宿序构成正的 360° 宿界，因此现代 360° 宿度只采用标准今距星集；
- 不修改 `MansionScheme`/`locate_mansion`/`mansion_start_longitudes_deg`、
  `Chart`、界面或 LAP；需要 `Qizheng::Ephemeris`（仅链接
  `Qizheng::Core` 时不可用）；见
  [ADR-0301](adr/0301-qizheng-modern-360-mansion-scheme.md)。

### 未实现的宿制

当前不提供 Moira 式的“古宿制/校正古宿制/今宿制”等含义未统一开关。
上节的现代 360° 宿度是星历层独立 API，不进入 `MansionScheme`；其他
基于距星的定义（如以现代距星赤经定界）仍需先给出定义、数据口径和
回归样本后再考虑加入。

`shoushi-mansions.json` 的赤道宿度（`equatorial`）已生成 C++ 表
`detail::kShoushiEquatorialDu` 并接入查询 API（`mansion_equatorial_width_du`
`/_deg` 与 `mansion_equatorial_start_du`/`_deg`，含古度与换算 360° 制两种口径，
只读查询、不进入 `MansionScheme`；见
[ADR-0558](adr/0558-shoushi-equatorial-mansion-widths.md)）；十二宫过宫度数（`palaces`）、量天尺、命宫与命度见
[LIFE.md](LIFE.md)；紫气见 [ZIQI.md](ZIQI.md)。

## 距星位置

距星数据来自 GoodStar `qizheng-data` v1.0.0 的 `mansion-stars.json`；
原始星表为何柏良《中国古代天文基本参考星表》（CC BY 4.0，DOI
10.12149/100877），坐标为 ICRS、历元 J2000，赤经自行已乘赤纬余弦。

计算步骤：

1. 从 J2000 的 ICRS 位置出发，以切平面上的线性年自行推进；
2. 用 IAU 2006 Fukushima–Williams 岁差和 tyme4cpp 的 IAU 2000B 章动
   （含框架偏差）转换到日期的真赤道/真春分点；
3. 输出赤经、赤纬。

当前不包含周年光行差、视差、太阳引力偏折和径向速度引起的透视加速。
因此返回值应称为日期的真赤道坐标，不是完整“视位置”；需要完整视位置
时应另行叠加相应改正。`ShoushiHistorical` 只改觜、参两宿，其余宿取
标准今距星；它用于文献校对，不改变当前授时历宿度表。

独立验证使用 Skyfield 1.55 + DE440s 的 astrometric `radec(epoch='date')`，
以相同的 ICRS 星表和自行构造恒星对象；比较角、娄、翼、觜、参在
1900、2000、2025 三个历元的位置。当前测试阈值是 `1e-6` 度（约 3.6
毫角秒）；实测差值小于 1 毫角秒。

## 数据与许可

- 宿度：GoodStar `qizheng-data`，CC BY 4.0；
- 距星：GoodStar `qizheng-data` 与原星表何柏良
  《中国古代天文基本参考星表》，均为 CC BY 4.0；传播距星数据时必须
  同时署名原星表；
- 数据版本、文件哈希、修改说明与完整署名见
  [GOODSTAR-DATA.md](GOODSTAR-DATA.md)。
