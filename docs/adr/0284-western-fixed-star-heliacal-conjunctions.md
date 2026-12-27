# ADR-0284：西洋固定恒星偕日合

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `HeliacalConjunction`、
  `HeliacalConjunctionSet` 与
  `heliacal_conjunctions(provider, star, start_jd_tdb, end_jd_tdb)`；
  不修改 `Chart`、既有恒星 API、应用界面、LAP 或截图
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0192](0192-western-fixed-stars.md) 的恒星视位置、
  [ADR-0283](0283-western-fixed-star-heliacal-events.md) 的偕日升/没，
  以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 恒星“不含偕日升落/
  偕日合”中的偕日合部分
- 决定：新增 `heliacal_conjunctions`：在窗口内以每日采样
  `remainder(star 视黄经 − sun 视黄经, 360)` 的过零区间做 60 次二分，
  求恒星与太阳的视黄经合相时刻；窗口 ≤366 天，按 `jd_tdb` 升序

## 背景

固定恒星已实现视位置、黄经/赤纬/黄纬关系、每日升落/上下中天与
偕日升/没（ADR-0283）。缺口清单仍记录“不含 … 偕日合”。

“偕日合”通常指恒星与太阳黄经相同的时刻（太阳每年经过恒星的视黄经
一次）。本决定以既有恒星与太阳的视黄经为比较量，给出窗口内的合相
时刻；不涉及黄纬、亮度、可见性阈值或黄纬合相，也不改变偕日升/没
的可见性判据。

## 决定

1. 在 `qizheng/western_stars.hpp` 新增（实现位于
   `qizheng_ephemeris`）：
   - `HeliacalConjunction { star; jd_tdb; longitude_deg;
     separation_deg; }`；`longitude_deg` 为合时恒星视黄经归一到
     `[0, 360)`，`separation_deg` 为合时恒星减太阳的归一角距（近 0）；
   - `HeliacalConjunctionSet { star; start_jd_tdb; end_jd_tdb; events; }`；
   - `heliacal_conjunctions(provider, star, start_jd_tdb, end_jd_tdb)`。
2. 计算口径：
   - 恒星视黄经取 `fixed_star_position`（日期真黄道、自行、周年光行差、
     岁差/章动）；太阳视黄经取 provider 的
     `apparent_geocentric_ecliptic(Body::Sun, jd_tdb)`；
   - 以 1 天步长从 `start` 采样到 `end`，计算
     `d = remainder(star − sun, 360)`；在 `d` 由正变非正（两侧均在
     ±90° 内）处做 60 次二分求零点；采样点恰为 0 时直接取该点；
     每个过零区间至多一条；
   - 事件按 `jd_tdb` 升序；结果不读取地点、地球定向、宫头或相位表，
     不修改 `Chart`。
3. 校验与边界：窗口须正且不超过 366 天；恒星非法、时间非有限、窗口
   倒置/超长、provider 或恒星位置失败返回错误；不判断黄纬、亮度/
   可见性、入相/出相、其他恒星、页面或 LAP。
4. 测试（真实 DE440s，`chart_jpl_test`）：
   - Sirius、窗口 `[kJd, kJd+366]`：核对恰作 1 条合相、事件落在窗口、
     `longitude_deg` 与恒星视黄经一致（归一角）、`separation_deg` 与
     恒星/太阳视黄经差一致且近 0（≤1e-6°）；
   - 以合相时刻 ±10 天的小窗口重查，仍返回同一条合相（1e-6 天）；
     以 +10..+20 天窗口重查返回空；
   - 错误路径：非法恒星、非有限起止、倒置窗口、367 天超长窗口与
     provider 失败。
5. 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档链接
   扫描无缺失，`git diff --check` 通过。

## 后果

- 偕日合在领域层补齐（与偕日升/没并列）；偕日升/没的可见性判据、
  古代 arcus visionis 表、黄纬合相、亮度/星等修正与页面/LAP 仍未
  实现；既有恒星 API 不变。
- 结果以恒星与太阳视黄经相等为唯一合相定义；黄纬差与亮度不参与。

## 来源与边界

恒星视位置沿用 [ADR-0192](0192-western-fixed-stars.md) 与既有
`fixed_star_position`；太阳视黄经来自 provider 的公开视位置归约；
二分法为一维求根的标准做法；不复制第三方代码、数据表或字符串。
