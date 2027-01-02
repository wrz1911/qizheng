# 天文归算范围

本文记录 `qizheng_ephemeris` 目前实现了什么、采用哪些公开标准，以及还缺
什么。它不是“与 Moira/Swiss Ephemeris 逐位一致”的承诺。

## 当前路径

星历接口的输入是 **TDB 儒略日**；民用时可通过 `qizheng/time.hpp` 转换为
TT/TDB。返回值是 J2000/ICRF 质心位置与速度，以及地心视黄道位置。
视位置计算顺序：

1. 从 JPL DE SPK 读取质心位置，链式求和到太阳系质心；
2. 光行时迭代（最多 4 次），得到地心几何方向；
3. 太阳引力偏折（标准紧凑公式）；
4. 周年光行差（含太阳势项）；
5. IAU 2006 Fukushima-Williams 岁差/偏斜角；
6. tyme4cpp 的 IAU 2000B 章动；
7. 真赤道到真黄道的旋转，输出视黄经、视黄纬。

## 时间尺度与民用时

> 实现、闰秒表、GoodStar ΔT 年表与数据文件位于外部依赖 tyme4cpp 1.3.0 的
> `tyme::time`；本仓库 `qizheng/time.hpp` 保持原公共 API，`src/ephemeris/time.cpp`
> 只做类型转换。数据来源、许可与修改记录见 tyme4cpp 的 `NOTICE.md` 与
> `docs/TIME-SCALES.md`。

- 公共类型：`qizheng::CivilDateTime` 为无时区民用时间；
  `qizheng::CivilTimeBasis::Utc` / `Ut1` 明确区分输入尺度；提供
  `tt_jd_from_civil`、`tdb_jd_from_civil` 与
  `tdb_minus_tt_seconds`。
- 历法：1582-10-15 以前按儒略历，之后按格里历；1582-10-05 至
  1582-10-14 不存在；当前支持 1..3000 年。
- UTC：仅支持 1972-01-01 起；使用 IERS 已知闰秒表，支持
  23:59:60 闰秒；TT = UTC + (TAI−UTC) + 32.184 s。未来闰秒未知，
  更新星历库时需要同步闰秒表。
- UT1：TT − UT1 = ΔT；采用 GoodStar `qizheng-data` v1.0.0 的 ΔT 年表
  （CC BY 4.0，署名 GoodStar），按年表规定的 Catmull-Rom 规则插值。
  历史段来源为 NASA Espenak–Meeus 多项式（截至 1973 年），1974 年起为
  美国海军天文台实测/预报。数据来源、许可与记录见 tyme4cpp 的
  `NOTICE.md` 与 `docs/TIME-SCALES.md`；本仓库保留迁移说明
  （[GOODSTAR-DATA.md](GOODSTAR-DATA.md)）。
- TDB − TT：USNO Circular 179 第 2.6 节级数（微秒级）。
- TDB → TT：`tt_jd_from_tdb` 按 TDB−TT 级数迭代求逆。
- TDB → UT1：`ut1_jd_from_tdb` 先由 TDB 求 TT，再在 UT1 历日年份处用
  ΔT 年表迭代求 `TT − ΔT`；同样是离线 ΔT 模型，不是 IERS EOP/DUT1。
- UT1 → UT1 民用时：`civil_from_ut1_jd` 把 UT1 儒略日反算为秒取整的
  `CivilDateTime`，只用于显示已求出的 UT1 时刻（如应用返照信息块）；
  它不是 UTC 转换，不做闰秒处理。
- UTC→UT1：`ut1_jd_from_civil` 的 `Utc` 分支先用闰秒表把 UTC 转为 TT，
  再用上述 ΔT 年表迭代求 UT1；这是离线 ΔT 模型，不能替代 IERS 发布的
  UT1−UTC。
- 本地时区/DST 与 IANA TZif：显式规则转换（ADR-0277 `local_time_to_utc`/
  `utc_to_local_time`）与 TZif 文件句柄（ADR-0295 `IanaTimeZone`）已提供；
  ADR-0571 进一步提供 IANA 时区名安全解析（`validate_iana_time_zone_name`/
  `resolve_iana_time_zone_path`/`IanaTimeZone::load_named`，canonical 目录
  不逃逸与 `TZif` magic 校验）、时区名列表（`list_iana_time_zone_names`，
  跳过 `posix/`/`right/`/`localtime`/`posixrules`）以及本地民用时与天文儒略日
  双向桥接（`iana_local_to_astro_time`/`iana_astro_time_from_tdb`：1972 起走
  闰秒表 UTC，1972 前显式标记 `Ut1Approximation` 不冒充 UTC；反演保留小数秒）。
  不读取环境变量或系统时钟，不随附时区数据库；见
  [ADR-0571](adr/0571-iana-time-zone-name-and-astro-jd-bridge.md)。
- 未做：IERS EOP/DUT1 实时数据、随附时区数据库与历史时区库自动更新、
  城市经纬度库。

## 已锁定/已实现

- 输入：SPK Type 2（DE440s/DE440/DE441 段）；
- 地球、月亮、水星、金星、太阳：DE440s 有相应中心段；
- 火星及外行星：当前使用 DE440s 的质心段，行星中心修正未做；
- 视位置：光行时、周年光行差、太阳偏折、IAU 2006 岁差、IAU 2000B 章动；
- 月球轨道点：真节点由月球地心状态计算瞬时轨道与日期黄道面的交线；
  平节点采用 Meeus 平均节点公式并加章动；平远地点采用 Meeus 平均近地点
  + 180°，乘平均倾角投影到黄道后加章动；
- 时间尺度：UTC/UT1 民用时到 TT/TDB、UTC→UT1 的 ΔT 模型、闰秒校验、
  GoodStar ΔT 年表插值、TDB→TT 与 TDB→UT1 换算、UT1 JD 反算民用时
  （实现位于 tyme4cpp 1.3.0 的 `tyme::time`）；
- 地球定向与恒星时：地理坐标、IAU 2006 ERA 型 GMST 多项式、
  真黄赤交角、IAU 2000B 章动视恒星时、UTC/UT1 与 TT 显式输入；
- 西洋基础：上升/中天、Placidus 与整宫制宫头，见
  [WESTERN.md](WESTERN.md)；
- 西洋本命盘：十曜视位置、±0.5 天中心差分速度/逆行、热带星座、
  主要相位与宫位落宫，见 [WESTERN.md](WESTERN.md)；
- 西洋返照时刻：太阳/太阴视黄经回到本命黄经的时刻查找，见
  [WESTERN.md](WESTERN.md)；应用页面尚未接入；
- 二十八宿：授时历黄道宿度与距星真赤道位置（自行、岁差、章动）见
  [MANSIONS.md](MANSIONS.md)；
- 十二宫过宫、命宫与命度见 [LIFE.md](LIFE.md)；
- 十二人事宫宫名与由命宫起宫位见 [HOUSES.md](HOUSES.md)；
- 紫气位置：按 GoodStar `methods.json` 的 `ziqi` 口径推算，见
  [ZIQI.md](ZIQI.md)；
- 最小排盘对象：十一曜与命宫命度组合见 [CHART.md](CHART.md)；
- 速度：SPK 位置 Chebyshev 系数求导（km/day）；
- 参考验证：`jplephem` 质心状态、Skyfield/DE440s 视位置、
  Skyfield 与 GoodStar ΔT 时间尺度参考值；
- 当前视位置测试误差目标：2e-6 度（约 7 mas）。

## Topocentric 地面几何视差与观测者高程（ADR-0575）

`include/qizheng/topocentric.hpp`（`qizheng_core`）在既有地心视位置之上提供显式的地面测站
视差改正（不改动本命 `Chart` 的地心口径）：

- 几何方法：精确三维向量平移（非一阶近似）——地心视黄道位置先转日期真赤道向量，减去按
  WGS84 椭球（`a = 6378.137` km，`1/f = 298.257223563`）与观测者大地纬度、海拔高程
  （单位米）及地方恒星时 `LAST = GAST + 东经` 算出的测站向量，再转回日期真黄道；
- 纯坐标函数：`topocentric_parallax_from_ecliptic`（地心黄经/黄纬/距离 km）与
  `topocentric_parallax_from_equatorial`（地心赤经/赤纬/距离 km）；`elevation_m` 允许
  `-2000..100000` 米；返回 `TopocentricCoordinates`（地面黄经/黄纬/赤经/赤纬、两地距离、
  距离比、赤道水平视差、视角位移角秒与黄经/黄纬偏移量）；
- 星历批量接口：`topocentric_body_position` 与 `topocentric_body_positions`（固定返回
  十曜 10 项，拒绝 `Earth`），取 `provider.apparent_geocentric_ecliptic` 地心视位置并用
  `earth_orientation` 求 GAST 与真黄赤交角，仅在 `qizheng_core` 内完成。

精度经 Meeus《Astronomical Algorithms》第 40 章两道原书算例核对：p.282 黄道习题黄经误差
`0.048″`、黄纬 `0.039″`、视半直径 `0.039″`；Example 40.a 赤经误差 `0.0584″`、赤纬 `0.0422″`。
应用新增 `make_topocentric_positions_view_model` 与只读 LAP `state.topocentric_positions`/
`_list`（高程由 `--topo-elevation` 指定），详见
[ADR-0575](adr/0575-topocentric-geometric-parallax-and-elevation.md)。

## 大气折射、周日光行差与完整地面观测链（ADR-0576）

在 `topocentric.hpp` 内提供独立于地心 `Chart` 的三阶段地面观测位置链（精确向量法）：

- 阶段开关（`ObservedPositionOptions`）：几何周日视差 `include_parallax`（默认 true）、
  周日光行差 `include_diurnal_aberration`（默认 true，赤道常数约 `0.320″`）、大气折射
  `include_refraction`（默认 false 保持星盘无折射惯例）；三阶段各自的地平高度/方位与
  赤道/黄道坐标均回显在 `ObservedPureResult`/`ObservedBodyPosition`；
- 折射独立函数（严格区分输入高度类型）：Sæmundsson 真高度抬升
  `refraction_lift_from_true_arcmin`（16.4，默认折射模型）、Bennett 视高度折射量
  `refraction_from_apparent_arcmin`（16.3）、修正 Bennett（加 `-0.06 sin(14.7R+13)`）、
  高度 >15° 的 tan z 公式 `refraction_tan_z_arcsec`（16.1/16.2）；气候因子
  `(P/1010)·(283/(273+T))`；地平线下默认 `TaperLinearlyToZero`（向天底线性递减至 0，
  避免公式在 `-5.11°` 发散），可选 `ClampConstant` 或 `Error`；
- 辅助接口：`equatorial_to_horizontal`（高度 + 自北向东方位角）与
  `diurnal_aberration_equatorial`（自转速度向量叠加求赤道位置）；
- 坐标端点稳健性：赤纬/黄纬/高度均用 `atan2(z, sqrt(x²+y²))` 计算，避免 `asin` 在天顶/极点
  的舍入放大。

应用新增 `make_observed_positions_view_model`（同时给出高度、方位与视黄经）及只读 LAP
`state.observed_positions`/`_list`（由 `--obs-aberration`、`--obs-refraction`、
`--obs-pressure`、`--obs-temp` 控制），见
[ADR-0576](adr/0576-refraction-and-diurnal-aberration-chain.md)。

## 尚未实现

- IERS EOP/DUT1（离线 ΔT 之外）；随附时区数据库与城市经纬度库（本地时区/DST 规则、IANA 时区名解析与 TZif 已分别由 ADR-0277/0295/0571 提供）；
- 地面位置的 IERS 极移与固体潮精细修正（几何周日视差、周日光行差与大气折射观测链已分别由 [ADR-0575](adr/0575-topocentric-geometric-parallax-and-elevation.md) 与 [ADR-0576](adr/0576-refraction-and-diurnal-aberration-chain.md) 提供为独立对照 API，不进入地心本命 `Chart`）；
- 外行星中心修正（Jupiter/Saturn 等）与更精细的月球质心归一化；
- 基于距星另行定义的宿制（如“今宿制”）；
- 恒星的周年光行差、视差与相对论偏折（距星当前只到自行、岁差、章动的
  真赤道坐标）；
- 星格等其余
  七政四余规则。

## 标准与来源

- JPL DE440/DE441：NASA/JPL 数值星历；
- IAU 2006 岁差：Hilton et al. 2006 / Capitaine & Wallace 2006；
- 光行差、偏折、章动：IAU/ERFA/SOFA 公式，ERFA 许可见
  [`../licenses/erfa-BSD-3-Clause.txt`](../licenses/erfa-BSD-3-Clause.txt)；
- 章动实现：tyme4cpp 的 IAU 2000B（BSD-3 派生代码）；
- 时间尺度：IERS 闰秒表、GoodStar ΔT 年表（CC BY 4.0，由 tyme4cpp 1.3.0
  提供；其历史段为 NASA Espenak–Meeus 多项式，1974 年起为 USNO 实测/预报）、
  USNO Circular 179 第 2.6 节 TDB−TT 级数；
- 地球定向：IERS Conventions (2010) 第 5 章的 ERA/GMST 表达式；
  <https://iers-conventions.obspm.fr/content/chapter5/additional_info/tab5.2e.txt>；
  章动使用 tyme4cpp 的 IAU 2000B；
- 二十八宿：GoodStar `qizheng-data` 的授时历宿度（CC BY 4.0）与何柏良
  《中国古代天文基本参考星表》的距星（CC BY 4.0）；详见
  [MANSIONS.md](MANSIONS.md)；
- 紫气：GoodStar `qizheng-data` 的 `methods.json`（CC BY 4.0）；详见
  [ZIQI.md](ZIQI.md)；
- 验证工具：`jplephem`（质心状态）、Skyfield（视位置）与本地 Swiss
  Ephemeris 文件只用于开发期对照；西洋基础还使用 ERFA 2.0.1 与
  Swiss Ephemeris 2.10.03 作为开发期数值对照，详见
  [WESTERN.md](WESTERN.md)。

## 精度策略

本项目的精度目标由自身规范定义，不继承 Moira 的 `0.0001°` 快照阈值。
当前单元测试用 2e-6 度作为视位置阈值；时间换算测试对 UTC 与 Skyfield
参考值使用 5e-10 天（约 43 微秒）阈值，对 UT1 使用 0.1 秒阈值。1312 年
的 UT1 参考取 GoodStar/NASA ΔT 模型；Skyfield 默认使用 S15.2020，
两者在该年相差约 188 秒，这是 ΔT 模型差异，不是历法换算差异。
距星真赤道位置测试使用 1e-6 度（约 3.6 毫角秒）阈值；宿度边界和参考值见
[MANSIONS.md](MANSIONS.md)。地球定向测试对 ERFA 的 GMST/GAST/真黄赤交角
使用 1e-6 度阈值；上升/中天与 Placidus/整宫制对 Swiss Ephemeris 使用
1e-4 度阈值；外行星视位置仍使用 2e-6 度阈值。详见
[WESTERN.md](WESTERN.md)。
