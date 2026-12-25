# 天文归算范围

本文记录 `qizheng_ephemeris` 目前实现了什么、采用哪些公开标准，以及还缺
什么。它不是“与 Moira/Swiss Ephemeris 逐位一致”的承诺。

## 当前路径

输入是 **TDB 儒略日**；返回值是 J2000/ICRF 质心位置与速度，以及地心视黄道
位置。视位置计算顺序：

1. 从 JPL DE SPK 读取质心位置，链式求和到太阳系质心；
2. 光行时迭代（最多 4 次），得到地心几何方向；
3. 太阳引力偏折（标准紧凑公式）；
4. 周年光行差（含太阳势项）；
5. IAU 2006 Fukushima-Williams 岁差/偏斜角；
6. tyme4cpp 的 IAU 2000B 章动；
7. 真赤道到真黄道的旋转，输出视黄经、视黄纬。

## 已锁定/已实现

- 输入：SPK Type 2（DE440s/DE440/DE441 段）；
- 地球、月亮、水星、金星、太阳：DE440s 有相应中心段；
- 火星及外行星：当前使用 DE440s 的质心段，行星中心修正未做；
- 视位置：光行时、周年光行差、太阳偏折、IAU 2006 岁差、IAU 2000B 章动；
- 速度：SPK 位置 Chebyshev 系数求导（km/day）；
- 参考验证：`jplephem` 质心状态、Skyfield/DE440s 视位置；
- 当前视位置测试误差目标：2e-6 度（约 7 mas）。

## 尚未实现

- UTC/民用时到 TT/TDB 的转换、闰秒表、IERS UT1/EOP、ΔT 选型；
- Topocentric 视差、观测者高程；
- 外行星中心修正（Jupiter/Saturn 等）与更精细的月球质心归一化；
- 月球真/平交点、平均远地点与紫气；
- 二十八宿距星表、自行推进、岁差与宿度边界；
- 恒星、行星的完整自行/视差/相对论偏折链（目前只做 Sun 偏折）；
- 速度/逆行状态、宫位、恒星时与命宫几何；
- 任何七政四余规则。

## 标准与来源

- JPL DE440/DE441：NASA/JPL 数值星历；
- IAU 2006 岁差：Hilton et al. 2006 / Capitaine & Wallace 2006；
- 光行差、偏折、章动：IAU/ERFA/SOFA 公式，ERFA 许可见
  [`../licenses/erfa-BSD-3-Clause.txt`](../licenses/erfa-BSD-3-Clause.txt)；
- 章动实现：tyme4cpp 的 IAU 2000B（BSD-3 派生代码）；
- 验证工具：`jplephem`（质心状态）、Skyfield（视位置）与本地 Swiss
  Ephemeris 文件只用于开发期对照。

## 精度策略

本项目的精度目标由自身规范定义，不继承 Moira 的 `0.0001°` 快照阈值。
当前单元测试用 2e-6 度作为视位置阈值；后续接入 UTC/TDB、行星中心修正、
Topocentric 与交点/远地点时，应分别定义误差预算并记录 oracle。
