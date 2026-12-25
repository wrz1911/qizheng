# 西洋占星领域

`qizheng::western` 是 [ADR-0016](adr/0016-western-astrology-and-chart-menu.md)
确定加入的第二个盘种领域。当前只完成共享天文与输入基础；星座、相位、
逆行、本命盘对象、盘种菜单和西洋页面尚未实现。

## 已实现

### 地理坐标与时间

- `qizheng::GeoLocation`：经度东经为正、纬度北纬为正，单位度。
- `qizheng::tt_jd_from_tdb(jd_tdb)`：TDB 儒略日到 TT 的反演；按
  `tdb_minus_tt_seconds` 迭代四次，用于把星历 TDB 输入转成恒星时所需的 TT。
- 时区、夏令时、本地民用时和地点库仍由后续输入层处理，领域层只接收
  显式 UT1/TT 或可换算成二者的时间。

### 地球定向与恒星时

`qizheng::earth_orientation(jd_ut1, jd_tt)` 返回
`qizheng::EarthOrientation`：

- `gmst_deg`：格林尼治平恒星时；
- `gast_deg`：格林尼治视恒星时；
- `true_obliquity_deg`：真黄赤交角。

实现采用：

- Earth Rotation Angle 与 IERS Conventions (2010) 第 5 章的 ERA 型 GMST
  多项式，时间参数为 TT，UT1 只进入 ERA；
- 与星历相同的 tyme4cpp IAU 2000B 章动；
- 视恒星时加入 `Δψ cos ε` 以及 Ω、2Ω 主导补充项；其余很小的
  分点差补充项在注释中说明省略范围。

`qizheng::local_apparent_sidereal_time_deg(gast, location)` 返回
`wrap360(gast + 东经)`。东经为正时地方恒星时比格林尼治大。

### 上升与中天

`qizheng::western::angles(last, true_obliquity, latitude)` 由地方视恒星时
（`last`）、真黄赤交角与北纬为正的地理纬度计算真黄道/真春分点下的：

- 中天：`atan2(sin θ, cos θ cos ε)`；
- 上升：`atan2(cos θ, -(sin θ cos ε + tan φ sin ε))`；
- 均归一到 `[0, 360)`。

### 宫位制

`qizheng::western::house_cusps(system, last, true_obliquity, latitude)`
目前支持两种宫制：

- **Placidus**：按每个宫头黄道点的半日弧三等分。
  记 `θ` 为地方视恒星时、`ε` 为真黄赤交角、`φ` 为纬度，
  `δ(λ)=asin(sin ε sin λ)`，`SD(λ)=acos(-tan φ tan δ(λ))`。对 11、12、
  2、3 宫分别解
  `α(λ)=θ + f·SD(λ)+offset`，其中 `f`/`offset` 为
  `1/3,0`、`2/3,0`、`2/3,60°`、`1/3,120°`；黄经到赤经的换算为
  `α(λ)=atan2(cos ε sin λ, cos λ)`，其余宫头由对宫加 180° 得到。
  迭代不收敛或遇到极圈附近未定义的半日弧时返回错误，不静默改用其他宫制。
- **Whole Sign（整宫制）**：第一宫宫头是上升所在星座的 `0°`，后续宫头
  每 30° 一个，与上升的精确度数无关；精确上升/中天仍由 `angles` 单独返回。

Placidus 在约 66.56° 以上可能因黄道点变成拱极而不可定义；本轮测试覆盖
65°N 成功与 70°N 返回错误的边界。

## 公共 API

```cpp
// 以下示例省略 std::expected 的错误检查，并假设 jd_ut1/jd_tt 已知。
const qizheng::GeoLocation location{39.9042, 116.4074};

const qizheng::EarthOrientation orientation =
    *qizheng::earth_orientation(jd_ut1, jd_tt);
double last = qizheng::local_apparent_sidereal_time_deg(
    orientation.gast_deg, location);

const qizheng::western::Angles angles = *qizheng::western::angles(
    last, orientation.true_obliquity_deg, location.latitude_deg);

const qizheng::western::HouseCusps cusps =
    *qizheng::western::house_cusps(
        qizheng::western::HouseSystem::Placidus, last,
        orientation.true_obliquity_deg, location.latitude_deg);
```

## 验证与精度

- `qizheng.western` 测试覆盖：
  - ERFA 2.0.1 `gmst06`/`gst06a` 的 GMST、GAST、真黄赤交角参考值，
    阈值 `1e-6°`；qizheng 使用 IAU 2000B，GAST 与 ERFA 的 2000A 结果
    允许微小模式差；
  - Swiss Ephemeris 2.10.03 的 Placidus 宫头与上升/中天参考，覆盖
    J2000、北京、赤道、60°N、悉尼（南半球）和 65°N，阈值 `1e-4°`；
  - 整宫制宫头与上升星座起点的一致性；
  - 非法 UT1/TT、黄赤交角、纬度、未知宫制及 70°N Placidus 的错误路径；
  - `local_apparent_sidereal_time_deg` 的经纬度归一化。
- `qizheng.jpl` 增加 J2000 与 2025 的天王、海王、冥王地心视黄经/视纬度
  参考值（Skyfield 1.55 + DE440s，阈值 `2e-6°`）。

## 尚未实现

- 热带星座与度数字符串、行星逆行/速度、主要相位与相位表；
- 西洋本命盘 `Chart` 对象和请求类型；
- 应用内盘种菜单、西洋盘页面以及时间/地点输入；
- 返照、流年、推运、太阳弧角、关系、组合、比较等西洋盘种；
- Koch、Porphyry、Regiomontanus、Campanus、Equal 等其他宫制；
- 凯龙、谷神、智神、婚神、灶神、恒星与中点；
- Topocentric 视差、观测者高程、IERS EOP/DUT1 与本地时区/夏令时；
- 宫位、相位和逆行尚未进入 `Chart`（七政四余）或应用对象。

## 标准与来源

- IERS Conventions (2010), chapter 5：ERA 与 ERA 型 GMST 表达式；
  <https://iers-conventions.obspm.fr/content/chapter5/additional_info/tab5.2e.txt>；
- IAU 2006 岁差/黄赤交角与 IAU 2000B 章动：沿用现有
  `qizheng_ephemeris` 的同一套 tyme4cpp 章动实现；
- 参考验证：ERFA 2.0.1（pyerfa）、Swiss Ephemeris 2.10.03 与
  Skyfield 1.55 只用于开发期数值对照，不进入构建依赖、运行路径或数据；
- Placidus 与整宫制的几何定义按上述半日弧/星座起点公式实现，不复制
  Swiss Ephemeris 或 Moira 的源码、数据或 GPL 资源。

详见 [ADR-0016](adr/0016-western-astrology-and-chart-menu.md) 的范围与
推进顺序。
