# ADR-0481：西洋恒星黄道新增 Usha/Shashi 体系

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/ayanamsa_types.hpp` 的
  `AyanamsaSystem` 新增 `UshaShashi`；`src/ayanamsa.cpp` 以 J1900.0
  （JD 2415020.0 TT，1900-01-01）的公开锚点 `18°39′39″.46` 按既有
  IAU 2006/P03 总进动黄经传播，`ayanamsa_system_name` 返回
  `Usha/Shashi`；`app/src/main.cpp` 的 `--ayanamsa-system` 接受
  `usha-shashi`（也接受 `ushashashi` 与 `Usha/Shashi`）；
  `tests/chart_jpl_test.cpp` 与 `app/tests/app_test.cpp` 增加测试；不改
  `Chart`、既有 Fagan/Bradley、Lahiri、Krishnamurti、Raman、Yukteshwar
  值、应用视图/LAP 格式、页面、盘种或布局
- 范围：`include/qizheng/ayanamsa_types.hpp`、`include/qizheng/ayanamsa.hpp`、
  `src/ayanamsa.cpp`、`app/src/main.cpp`、`tests/chart_jpl_test.cpp`、
  `app/tests/app_test.cpp`、`docs/WESTERN.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、数据
  文件、依赖或页面
- 承接：[ADR-0216](0216-ayanamsa-sidereal-zodiac.md) 的体系锚点与 P03
  传播、[ADR-0430](0430-ayanamsa-custom-anchor.md) 的锚点机制、
  [ADR-0406](0406-app-sidereal-chart-view-lap-state.md) 的应用视图/LAP，
  以及 [ADR-0473](0473-western-ayanamsa-yukteshwar.md) 的 Yukteshwar 接入
  模式

## 背景

`AyanamsaSystem` 在 ADR-0473 后包含 Fagan/Bradley、Lahiri、Krishnamurti、
Raman 与 Yukteshwar；缺口清单仍列其他 ayanamsa 体系。Swiss Ephemeris
公开文档的 Hipparchan tradition / Usha-Shashi 条目给出：Usha-Shashi
ayanamsha 在 1900-01-01（J1900.0）为 `18°39′39″.46`，其零度点与
Hipparchan 传统相近（约相差 11′），原始文献为 Usha & Shashi,
*Hindu Astrological Calculations*（1978，Sagar Publications, New Delhi）。
本轮按本库既有“公开锚点 + P03”模型接入为具名体系。

## 决定

1. `AyanamsaSystem` 追加 `UshaShashi`；`ayanamsa_system_name` 返回
   `Usha/Shashi`（未知枚举仍为空）。
2. Usha/Shashi 的锚点为 J1900.0（JD 2415020.0 TT）的
   `18°39′39″.46`，按本库既有的 IAU 2006（P03）总进动黄经从锚点传播到
   目标日期；`True` 仍加 IAU 2000B 黄经章动。
3. 不采用其他文献/软件可能使用的岁差率；需要其他历元或口径时，可使用
   ADR-0430 的自定义锚点 API。
4. 应用 `--ayanamsa-system` 接受 `usha-shashi`（也接受 `ushashashi` 与
   `Usha/Shashi`），默认仍 Fagan/Bradley；应用恒星黄道视图与只读 LAP
   的格式、页面、盘种或布局不变。
5. 领域测试核对锚点 Mean 精确等于 `18°39′39″.46`、名称、小于 Lahiri 与
   Yukteshwar、与 Lahiri 之差在两日期恒定；应用测试核对 `UshaShashi` +
   `Mean` 视图；真实 LAP 以 `--ayanamsa-system usha-shashi --ayanamsa-kind
   mean` 验证。
6. 不实现其他 ayanamsa 体系；不改既有体系的值与默认行为。

## 边界

锚点时刻、目标 TT、体系枚举合法性由既有 `ayanamsa_deg` 校验；错误带
`ayanamsa` 上下文。不调用星历，不依赖 UT1/ΔT；不把其他软件的历元或
岁差实现纳入本库。

## 验证

- `tests/chart_jpl_test.cpp` 验证锚点 Mean 精确等于 `18°39′39″.46`、名称、
  小于 Lahiri 与 Yukteshwar、与 Lahiri 之差在两日期恒定；`qizheng.chart_jpl`
  4.23 秒通过。
- `app/tests/app_test.cpp` 以 `UshaShashi` + `Mean` 核对视图；真实 LAP
  启动 8.51 秒，摘要 `恒星黄道 · Usha/Shashi · 平 · 黄经偏移 20.419° ·
  12 锚点`（首条 `太阳 本命 238.922° 恒星 218.503°`）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
