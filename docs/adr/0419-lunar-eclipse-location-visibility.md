# ADR-0419：月食地点可见性（地平线口径）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/planetary_hours.hpp` 新增
  `LunarEclipseVisibility` 与
  `lunar_eclipse_visibility(provider, maximum_jd_tdb, location)`；
  `src/ephemeris/planetary_hours.cpp` 复用本文件的月球赤道视位置、几何
  高度与月球默认升落阈值，并调用 `lunar_eclipse_state`、
  `lunar_eclipse_contacts` 与 `rise_set_events`；位于 `qizheng_ephemeris`，
  不修改 `Chart`、月食/日食几何、接触时刻、应用界面或 LAP
- 范围：`include/qizheng/planetary_hours.hpp`、
  `src/ephemeris/planetary_hours.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增星历数据、依赖、数据文件、应用视图或 LAP 状态
- 承接：[ADR-0411](0411-western-lunar-eclipse.md) 的月食几何、
  [ADR-0413](0413-western-lunar-eclipse-contacts.md) 的月食接触时刻、
  [ADR-0174](0174-western-rise-set-transits.md) 的升落高度与月球阈值口径，
  以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 22 域“未做可见性
  与大气放大”

## 背景

月食几何与接触时刻已给出月食类型、最大食与 P1–P4，但没有“在某个地点
能否看见”的接口。NASA 5MCLE 目录为每次月食给出最大食（影轴最接近月心）
时刻与“Greatest in Zenith”坐标（该时刻月球位于天顶的地点）；公开
可见性图则以月食期间月球在地平线上与否划分可见区域。本轮按地平线口径
自行实现地点可见性，不复制星历数据表或第三方代码。

## 决定

1. 新增 `LunarEclipseVisibility`：`kind` 与 `maximum_jd_tdb` 回显月食类型
   与最大食时刻；`maximum_altitude_deg` 为最大食时月球几何高度；
   `threshold_deg` 为该时刻的月球升落阈值（与 `rise_set_events` 的月球
   默认值一致：`0.7275 × asin(6378.14 / 月距) − 0.5667°`）；
   `visible_at_maximum` 为最大食时高度 > 阈值；`visible_during_eclipse`
   为 P1–P4 内存在任一时刻高度 > 阈值。
2. 新增 `lunar_eclipse_visibility(provider, maximum_jd_tdb, location)`：
   - 校验最大食 TDB 有限、地点经度有限且纬度在 `(-90, 90)`；
   - 以 `western::lunar_eclipse_state` 确认该时刻为月食（None 时返回
     `lunar eclipse visibility: the given time is not a lunar eclipse`），
     以 `western::lunar_eclipse_contacts` 取 P1/P4；
   - 以与 `rise_set_events` 相同的 `apparent_equatorial`（真黄赤交角、
     地方视恒星时）与 `altitude_deg` 求最大食时月球几何高度与阈值；
   - 以 `rise_set_events(provider, Body::Moon, P1, P4, location)` 的升起/
     落下事件判断食期间是否穿越地平线；若无升落事件，则比较 P1 高度与
     P1 阈值；两者任一成立即 `visible_during_eclipse = true`；
   - 错误带 `lunar eclipse visibility` 上下文。
3. 位于 `qizheng_ephemeris`（需要地球定向、TT/UT1 换算与升落），不修改
   `Chart`、既有月食/日食 API、盘种、应用或 LAP；不含天气、地形、月面
   亮度/食相颜色、局部折射修正、食分可见阈值或太阳/日食可见性。

## 验证

- 桩测试（`tests/chart_jpl_test.cpp`）：`LunarEclipseStubProvider` 在
  基准时刻给出满月（日月黄经差 180°、月黄纬 0.2°、太阳
  149597870.7 km、月球 384400 km）；取月球赤纬与地方恒星时联动的地点
  经度，使最大食时月球位于上/下中天，核对上中天处高度
  `90° − |δ|`、下中天处 `−(90° − |δ|)`、阈值
  `0.7275 × asin(6378.14 / 384400) − 0.5667°` 与两种可见性；错误路径
  覆盖非有限最大食、非法纬度、非有限经度、无月食时刻与 provider 失败。
- 真实 DE440s：以 2025-03-14 全食、2025-09-07 全食与 2026-08-28 偏食
  核对北京/伦敦/纽约的最大食高度、可见性与阈值：
  - 2025-03-14：北京不可见（高度 −34.6345°）；伦敦食期间可见但最大食
    时地平线下（−5.3925°）；纽约最大食可见（44.2276°）；
  - 2025-09-07：北京最大食可见（36.5245°）；伦敦食期间可见但最大食时
    地平线下（−2.6911°）；纽约不可见（−51.2097°）；
  - 2026-08-28 偏食：北京不可见（−59.3938°）；伦敦最大食可见
    （8.7735°）；
  - 以 NASA 5MCLE 目录 “Greatest in Zenith” 坐标核对最大食高度：2025-03-14
    (3N, 102W) 89.5935°、2025-09-07 (6S, 87E) 89.6426°、2026-08-28
    (9S, 63W) 89.6801°，对跖点分别为其相反数且不可见。

## 来源与边界

- [NASA Five Millennium Catalog of Lunar Eclipses: 2001 to 2100](https://eclipse.gsfc.nasa.gov/LEcat5/LE2001-2100.html)：
  月食类型、最大食、Greatest in Zenith 坐标与可见区域口径（仅用于
  测试口径对照，未复制目录数据表）；
- [ADR-0411](0411-western-lunar-eclipse.md)、
  [ADR-0413](0413-western-lunar-eclipse-contacts.md) 与
  [ADR-0174](0174-western-rise-set-transits.md)：几何、接触与升落阈值
  口径；
- 不含天气、地形、月面亮度/食相颜色、局部折射或大气放大、食分可见
  阈值、日食可见性、应用视图或 LAP。
