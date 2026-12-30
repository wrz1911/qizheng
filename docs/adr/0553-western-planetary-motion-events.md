# ADR-0553：行星入座与留（station）时刻搜索及视图/只读 LAP

- 状态：已接受（2026-12-31）
- 实现状态（2026-12-31）：`include/qizheng/planetary_hours.hpp` 新增
  `PlanetaryMotionEventKind`、`PlanetaryMotionEvent`、
  `planetary_motion_event_kind_name` 与 `find_planetary_motion_events`；
  `src/ephemeris/planetary_hours.cpp`（`qizheng_ephemeris`）实现搜索；
  应用新增 `WesternPlanetaryMotionEventsViewModel`、
  `make_western_planetary_motion_events_view_model` 与只读 LAP
  `state.mercury_motion_events`/`_list`（默认水星从本命起 400 天窗口）；
  `tests/chart_jpl_test.cpp` 与 `app/tests/app_test.cpp` 新增测试；同步
  `docs/WESTERN.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改 `Chart`、
  既有 API、页面或视觉
- 范围：上述文件（复用已有头/源文件，不改 CMake 文件列表）与文档
- 关联：公开功能对照见 `docs/THIRD-PARTY-GAP.md` 第 8 节

## 背景

Moonview Stars 公开对照列出历算天象中的“行星入座与留”（行星换星座时刻
与顺逆转折点留）。本仓库已有日月食、升落、行星时、月相时刻，但没有
专门的行星入座（ingress）与留（station）时刻搜索 API。入座与留由地心
视黄经及其导数唯一确定，无流派分歧，适合作为通用历算事件补齐。

## 决定

1. 事件模型：
   - `Ingress`（入座）：地心视黄经穿过 `30°` 整数倍边界的时刻；记录
     `direct_motion`（黄经增大顺行进入为 `true`、逆行退回为 `false`）
     与事件后落入的 `sign_index`（白羊 0 … 双鱼 11；顺行取 `m mod 12`、
     逆行取 `(m-1) mod 12`）；
   - `StationRetrograde`（留逆，速度由正转负，`direct_motion = false`）与
     `StationDirect`（留顺，速度由负转正，`direct_motion = true`），
     `sign_index` 为当时所在星座；
   - `PlanetaryMotionEvent` 保存 `body`/`kind`/`jd_tdb`/`longitude_deg`/
     `sign_index`/`direct_motion`/`speed_deg_per_day`；
     `planetary_motion_event_kind_name` 返回 `入座`/`留顺`/`留逆`。
2. 搜索算法（自行实现）：
   - 仅接受十曜 `kBodyOrder` 之一；窗口须 `start < end`、跨度 `≤ 800` 天；
     `sample_step_days` 有限且在 `(0, 2]` 天（默认 0.5 天）；
   - 均匀采样视黄经并以 `remainder` 累计连续黄经（单步行程远小于 180°
     不回绕）；入座在子区间半开值域 `(min,max]` 内枚举 `30*m` 边界（左开
     右闭不重复），二分局部连续黄经至 `≤ 1e-9` 天；
   - 留以 0.06 天基线中心差分速度判过零（`v0 ≥ 0, v1 < 0` 留逆、`v0 < 0,
     v1 ≥ 0` 留顺）并二分至 `≤ 1e-9` 天；按 `jd_tdb` 升序返回；不修改
     `Chart`、不调用 Swiss；错误带 `planetary motion events` 上下文。
3. 应用与只读 LAP：
   - `make_western_planetary_motion_events_view_model(provider, body,
     start_jd_tdb, end_jd_tdb)` 经 `ut1_jd_from_tdb` 与 `civil_from_ut1_jd`
     转 UT1 文本，条目如 `2025-11-29 17:38:28 UT1 水星 留顺 天蝎 230.707°`，
     摘要 `<星体中文名> · N 条入座与留事件`；失败前缀
     `Planetary motion events view: `；
   - `WesternViewModel` 新增 `mercury_motion_events` 可选字段，主程序
     初始与重建时以水星、本命 TDB 起 400 天窗口构建（失败打印
     `水星入座与留视图失败` 并留空）；只读 LAP
     `state.mercury_motion_events`（`水星入座与留`）与 `_list`
     （`水星入座与留列表`）；不改页面、盘种或视觉。
4. 验证：
   - 真实 DE440s 2026 全年（TT JD 2461041.5–2461406.5）实测水星留逆 3 次、
     留顺 3 次、入座 13 次；独立以 ±2 天黄经差验证每个留点前后速度符号
     翻转、入座点度数误差 `< 1e-5°`；木星 2026 留逆/留顺各 1 次；火星
     2026 留逆 0 次；非法参数与 `Body::Earth` 报错；
   - `app_test`：匀速 `StubProvider` 上水星留事件为 0、入座事件数与解析
     公式一致、摘要与逆序窗口报错；
   - 真实 LAP：摘要 `水星 · 21 条入座与留事件`，21 条 916 字符（前 3 条
     `2025-11-29 17:38:28 UT1 水星 留顺 天蝎 230.707°`、
     `2025-12-11 22:39:43 UT1 水星 入座 射手 240.000°`、
     `2026-01-01 21:10:42 UT1 水星 入座 摩羯 270.000°`，末条
     `2026-12-25 18:22:29 UT1 水星 入座 摩羯 270.000°`），无残留窗口。
5. 三套构建（含严格告警构建 `-Wall -Wextra -Wpedantic`）零告警；CTest
   19/19、20/20、20/20（`qizheng.western` 2.17 秒、`qizheng.chart_jpl`
   3.88 秒、`qizheng.app` 8.57 秒）；文档相对链接 6753 个 0 缺失；
   `git diff --check` 通过。
6. 兼容性：只新增公开符号、可选视图字段与只读 LAP；当前视黄经为回归
   黄道，不含小行星入座留或独立页面。

## 参考

- 标准球面天文学的行星视黄经、留与黄道十二星座边界定义。
- 本仓库 `docs/ASTRONOMY.md` 视位置归算链与 `planetary_hours` 事件惯例。
