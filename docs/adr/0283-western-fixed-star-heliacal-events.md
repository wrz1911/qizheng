# ADR-0283：西洋固定恒星偕日升/偕日没

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `HeliacalEventKind`、`HeliacalOptions`、
  `HeliacalEvent`、`HeliacalEventSet` 与
  `heliacal_events(provider, star, start, end, location, options)`；
  不修改 `Chart`、既有恒星升落 API、应用界面、LAP 或截图
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0206](0206-western-fixed-star-rise-set.md) 的恒星每日升落、
  [ADR-0192](0192-western-fixed-stars.md) 的视位置与归约口径，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 恒星“不含偕日升落/偕日合”
  缺口
- 决定：新增显式判据的偕日升/偕日没：以恒星升起/落下事件为候选，
  用太阳几何高度阈值（默认 −6° 民用昏影）与太阳地方时角正负区分晨/昏，
  在升起序列的不可见→可见转变处报告 `HeliacalRising`，在落下序列的
  可见→不可见转变处报告 `HeliacalSetting`；窗口上限 366 天

## 背景

固定恒星领域已实现视位置、与本命锚点的黄经相位/合相、恒星之间黄经
相位、本命锚点与恒星之间及恒星之间赤纬/黄纬平行/反平行、每日升落/
上下中天（`fixed_star_rise_set_events`，ADR-0206）。缺口清单仍记录
“不含 … 偕日升落/偕日合 …”。

偕日升/没取决于太阳与恒星相对地平的位置；不同文明的可见性判据
（arcus visionis）与星等有关、并不统一。本决定提供**显式参数化**的
几何判据：恒星升起或落下时，太阳中心几何高度不超过调用方给定的阈值，
且太阳位于上午侧（晨见）或下午侧（昏见）；由连续的恒星升起/落下
事件序列中的可见性转变定义偕日升/偕日没。该口径不伪装成某一家
古代 arcus visionis 表。

## 决定

1. 在 `qizheng/western_stars.hpp` 新增（实现位于
   `qizheng_ephemeris`）：
   - `HeliacalEventKind { HeliacalRising, HeliacalSetting }`；
   - `HeliacalOptions { double sun_altitude_deg = -6.0;
     std::optional<double> star_altitude_deg; }`；太阳阈值为太阳中心
     几何高度，默认 −6°（民用昏影），须有限且 (−90,90)；恒星阈值空值
     沿用 `RiseSetOptions` 的星体默认值（−0.5667°，仅标准折射），
     须有限且 (−90,90)；
   - `HeliacalEvent { star; kind; jd_tdb; sun_altitude_deg;
     sun_hour_angle_deg; }`，太阳时角归一到 (−180°,180°]；
   - `HeliacalEventSet { star; start_jd_tdb; end_jd_tdb; events; }`；
   - `heliacal_events(provider, star, start_jd_tdb, end_jd_tdb, location,
     options)`。
2. 计算口径：
   - 用 `fixed_star_rise_set_events` 按恒星高度阈值求窗口内的升起/
     落下事件；窗口按 ≤31 天分块、块间重叠 1 天并按 1e-5 天去重；
   - 对每个候选由 provider 的太阳视黄经/黄纬、`earth_orientation` 的
     GAST 与真黄赤交角、请求地点求太阳中心几何高度与地方时角
     （`H = LAST − RA`，归一到 (−180°,180°]；不修正折射/视差）；
   - 晨见可见性：升起时太阳高度 ≤ 阈值且太阳时角 < 0°；昏见可见性：
     落下时太阳高度 ≤ 阈值且太阳时角 > 0°；
   - 升起序列中，在“前一升起不可见、当前升起可见”处报告偕日升；
     落下序列中，在“当前落下可见、后一落下不可见”处报告偕日没；
     前一/后一事件不在窗口内时不报告，窗口不含转变时结果为空；
   - 结果按 `jd_tdb` 升序。
3. 校验与边界：窗口须正且不超过 366 天；恒星非法、时间非有限、地点
   无效（纬度在 (−90,90)、经度有限）、阈值越界、provider 或地球定向
   失败返回错误；不修改 `Chart`、不判断黄经相位、不计算偕日合、不
   包含星等/arcus visionis 表、页面或 LAP。
4. 测试（真实 DE440s，`chart_jpl_test`）：
   - 恒星 Sirius、地点北京、窗口 `[kJd, kJd+366]`：默认 −6° 下核对
     列表有序、每个事件落在窗口内、太阳高度 ≤ 阈值、偕日升的太阳
     时角 < 0°、偕日没的太阳时角 > 0°，统计恰为 1 次偕日升与 1 次
     偕日没；
   - 以事件时刻 ±0.05 天小窗口重查 `fixed_star_rise_set_events`，核对
     偕日升对应 `Rise`、偕日没对应 `Set` 且时刻一致（1e-6 天）；
   - 自定义太阳阈值 −12° 与自定义恒星阈值 0° 的同类核对；恒星阈值
     核对用相同阈值重查升起事件；
   - 错误路径：非法恒星、非有限起止、倒置/超长（367 天）窗口、纬度
     90°、经度 NaN、太阳阈值 −90/90/NaN、恒星阈值 −90/90/NaN、
     provider 失败。
5. 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档链接
   扫描无缺失，`git diff --check` 通过。

## 后果

- “偕日升落”在领域层以显式阈值与可见性转变补齐；偕日合（与太阳
  合相）、星等/古代 arcus visionis 表、视差/折射的高精度修正、
  页面与 LAP 仍未实现；既有恒星升落与黄经/赤纬/黄纬 API 不变。
- 调用方按自己的可见性口径（如航海昏影 −12°）选择 `sun_altitude_deg`；
  本接口报告的是所选判据下的偕日升/没，不是某一古代传统表的固定值。

## 来源与边界

恒星视位置与每日升落沿用 `fixed_star_position`（ADR-0192）与
[ADR-0206](0206-western-fixed-star-rise-set.md)；太阳高度/时角的球面
几何关系为标准公开关系；判据阈值由调用方显式给出；不复制第三方
代码、数据表或字符串。
