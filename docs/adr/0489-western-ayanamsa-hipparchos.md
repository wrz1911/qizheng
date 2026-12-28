# ADR-0489：西洋恒星黄道新增 Hipparchos 体系

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/ayanamsa_types.hpp` 的
  `AyanamsaSystem` 新增 `Hipparchos`；`src/ayanamsa.cpp` 以
  JD 1674484.0 TT 的公开锚点 −9°20′（−9.33333°；Swiss Ephemeris 公开
  ayanamsa 表的 `Hipparchos` 行）按既有 IAU 2006/P03 总进动黄经传播，
  `ayanamsa_system_name` 返回 `Hipparchos`；`app/src/main.cpp` 的
  `--ayanamsa-system` 接受 `hipparchos`（也接受 `hipparchus`、`Hipparchos`
  与 `Hipparchus`）；`tests/chart_jpl_test.cpp` 与
  `app/tests/app_test.cpp` 增加测试；不改 `Chart`、既有体系值、应用视图/
  LAP 格式、页面、盘种或布局
- 范围：`include/qizheng/ayanamsa_types.hpp`、`include/qizheng/ayanamsa.hpp`、
  `src/ayanamsa.cpp`、`app/src/main.cpp`、`tests/chart_jpl_test.cpp`、
  `app/tests/app_test.cpp`、`docs/WESTERN.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、数据
  文件、依赖或页面
- 承接：[ADR-0216](0216-ayanamsa-sidereal-zodiac.md) 的体系锚点与 P03
  传播、[ADR-0430](0430-ayanamsa-custom-anchor.md) 的锚点机制、
  [ADR-0406](0406-app-sidereal-chart-view-lap-state.md) 的应用视图/LAP，
  以及 [ADR-0486](0486-western-ayanamsa-deluce.md) 的 De Luce 接入模式

## 背景

`AyanamsaSystem` 在 ADR-0486 后包含 Fagan/Bradley、Lahiri、Krishnamurti、
Raman、Yukteshwar、Usha/Shashi 与 De Luce；缺口清单仍列其他 ayanamsa
体系。Swiss Ephemeris 公开 ayanamsa 表的 `Hipparchos` 条目给出
JD 1674484.0 TT（约公元前 128 年）的 ayanamsa 值 −9°20′（−9.33333°）。
本轮按本库既有“公开锚点 + P03”模型接入为具名体系；负锚点按现有归一化
约定表示为 `[0, 360)`（该锚点 Mean 为 350°40′00″）。

## 决定

1. `AyanamsaSystem` 追加 `Hipparchos`；`ayanamsa_system_name` 返回
   `Hipparchos`（未知枚举仍为空）。
2. Hipparchos 的锚点为 JD 1674484.0 TT 的 ayanamsa −9.33333°，按本库
   既有的 IAU 2006（P03）总进动黄经从锚点传播到目标日期；`True` 仍加
   IAU 2000B 黄经章动；结果按既有 `ayanamsa_deg` 约定归一到 `[0, 360)`。
3. 不采用其他岁差模型或历元；需要其他口径时可使用 ADR-0430 的自定义
   锚点 API。既有体系值与默认行为不变。
4. 应用 `--ayanamsa-system` 接受 `hipparchos`（也接受 `hipparchus`、
   `Hipparchos` 与 `Hipparchus`），默认仍 Fagan/Bradley；应用恒星黄道
   视图与只读 LAP 的格式、页面、盘种或布局不变。
5. 领域测试核对锚点 Mean 为 `360° − 9.33333°`、名称、J2000 在 15°..25°
   之间并与 Lahiri 之差在两日期恒定；应用测试核对 `Hipparchos` + `Mean`
   视图；真实 LAP 以 `--ayanamsa-system hipparchos --ayanamsa-kind mean`
   验证。

## 边界

锚点时刻、目标 TT、体系枚举合法性由既有 `ayanamsa_deg` 校验；错误带
`ayanamsa` 上下文。不调用星历，不依赖 UT1/ΔT；不把其他软件的历元或
岁差实现纳入本库。

## 验证

- `tests/chart_jpl_test.cpp` 验证锚点 Mean 精确等于 `360° − 9.33333°`、
  名称、J2000 在 15°..25° 之间、与 Lahiri 之差在两日期恒定；
  `qizheng.chart_jpl` 4.16 秒通过。
- `app/tests/app_test.cpp` 以 `Hipparchos` + `Mean` 核对视图；真实 LAP
  启动 8.47 秒，摘要 `恒星黄道 · Hipparchos · 平 · 黄经偏移 20.609° ·
  12 锚点`（首条 `太阳 本命 238.922° 恒星 218.313°`）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
