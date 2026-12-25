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

### 未实现的宿制

当前不提供 Moira 式的“古宿制/校正古宿制/今宿制”等含义未统一开关。
基于距星另行定义宿制（如以现代距星赤经定界）需要先给出定义、数据口径
和回归样本，再加入 `MansionScheme`。

`shoushi-mansions.json` 的赤道宿度（`equatorial`）尚未生成 C++ 表或接入
API；十二宫过宫度数（`palaces`）、量天尺、命宫与命度见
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
