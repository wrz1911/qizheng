# ADR-0286：西洋固定恒星视位置的太阳引力偏折

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `FixedStarPositionOptions`；`fixed_star_position`
  增加可选选项参数，默认计入太阳引力偏折（可关闭）；内部
  `detail::apparent_star_of_date` 增加 `solar_deflection` 参数与无穷远源
  偏折辅助 `deflect_star_by_sun`；不新增星历、数据文件、依赖或页面，
  不修改 `Chart`、盘种、应用界面或 LAP
- 范围：`include/qizheng/western_stars.hpp`、`src/ephemeris/western_stars.cpp`、
  `src/ephemeris/reduction.hpp`、`src/ephemeris/reduction.cpp`、
  `include/qizheng/ephemeris.hpp`（注释）、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`
- 承接：[ADR-0192](0192-western-fixed-stars.md) 的恒星视位置归约、既有的
  行星太阳引力偏折（`deflect_by_sun`），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 恒星“更多归约修正”缺口
- 决定：固定恒星视位置默认加入太阳引力偏折，按无穷远源口径
  `q = normalize(direction)` 套用与行星相同的紧凑公式，在周年光行差之前
  应用；可通过 `FixedStarPositionOptions::solar_deflection = false` 关闭

## 背景

固定恒星领域已实现 60 颗 BSC5 子集的目录与视位置：从 J2000 位置按线性
自行运动到目标时刻，再应用周年光行差、IAU 2006 岁差与 IAU 2000B 章动，
返回日期真赤道/真黄道位置（ADR-0192）。既有文档明确写着
“恒星视为无穷远，不做光行时、视差、太阳引力偏折或径向速度透视加速”。

缺口清单恒星“更多归约修正”未补齐。其中周年视差与透视加速需要距离
（视差）或径向速度数据，60 颗子集不含这些字段；太阳引力偏折仅依赖
provider 的太阳与地球质心状态，可以按公开的紧凑偏折公式自研补上。
同时行星地心视位置已经计入太阳引力偏折（`deflect_by_sun`），恒星视
位置不含偏折会造成行盘与恒星盘口径不一致。

## 决定

1. 在 `qizheng/western_stars.hpp` 新增：
   - `FixedStarPositionOptions { bool solar_deflection = true; }`；
   - `fixed_star_position(provider, star, jd_tdb, options = {})`。
   默认开启太阳引力偏折；关闭后与旧口径（不含偏折）一致。源码调用
   （不传选项）保持兼容；函数的声明与符号随新增选项改变。
2. 归约链改为：J2000 方向（线性自行）→ 太阳引力偏折（可关闭）→
   周年光行差 → IAU 2006 岁差 / IAU 2000B 章动 → 日期真赤道/真黄道。
   偏折方向取源方向本身作为“太阳到源”的方向（无穷远源），其余与
   行星 `deflect_by_sun` 相同：`e = normalize(earth − sun)`、
   `distance_au`、`dlim = 1e-6 / max(1, distance_au²)`、
   `qdqpe = max(dot(q, q + e), dlim)`、`weight = kSrs / distance_au / qdqpe`、
   `correction = cross(direction, cross(e, q))`、
   `normalize(direction + weight × correction)`。偏折使视位置偏离太阳。
3. 边界：
   - 恒星视为无穷远：仍不做光行时、周年视差（目录无距离/视差数据）与
     径向速度引起的透视加速；
   - 不修改 `Chart`、盘种、界面或 LAP；所有使用 `fixed_star_position`
     的既有恒星 API（相位、赤纬/黄纬平行反平行、每日升落/中天、偕日
     升/没、偕日合、入相/出相）自动采用新口径，可用选项关闭偏折复现
     旧口径；
   - `ephemeris.hpp` 中“不含太阳引力偏折”的过时注释同步修正为实际
     行为（行星视位置含偏折，太阳自身除外）。
4. 测试（`tests/chart_jpl_test.cpp`，真实 DE440s）：
   - 在 `kJd` 对 Sirius 比较默认选项、显式默认选项与关闭偏折：显式默认与
     默认位置一致；含偏折与不含偏折位置的球面角距大于 0 且小于
     `1e-4°`（约 0.36″，远离太阳时偏折为毫角秒量级）；
   - 用 `heliacal_conjunctions(Regulus, [kJd, kJd+366])` 的合相时刻
     （太阳与 Regulus 角距约 |β| ≈ 0.47°）比较：含偏折的恒星—太阳角距
     大于不含偏折，偏折前后位置差落在 0.1″ 到 0.01° 之间（约 1″ 量级）；
   - 既有固定恒星汇编、相位、赤纬/黄纬、升落、偕日、入相出相与太阳
     偏折相关测试全部继续通过（`qizheng.chart_jpl` 通过）。
5. 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档相对
   链接扫描无缺失，`git diff --check` 通过。

## 后果

- 固定恒星视位置（及其相位、升落、偕日、入相/出相等下游）默认计入
  太阳引力偏折，与行星视位置口径一致；最大影响约 1.75″（仅在太阳
  正后方，目录恒星最小黄纬约 0.46°，实际约 1″ 量级）。
- 旧口径可通过 `FixedStarPositionOptions::solar_deflection = false`
  复现。仍不含光行时、周年视差、径向速度透视加速或更多恒星；目录
  仍为 60 颗 BSC5 子集。
- 既有文档中关于“固定恒星不含引力偏折”的当前范围描述同步更新；
  历史 ADR 与各里程碑专述边界不改。

## 来源与边界

偏折公式沿用本仓库行星视位置既有的太阳引力偏折紧凑实现
（`src/ephemeris/reduction.cpp` 的 `deflect_by_sun`，公开的标准公式）；
BSC5 子集来源与许可见 `NOTICE.md` 与 [ADR-0192](0192-western-fixed-stars.md)；
不复制第三方代码、数据表或字符串。
