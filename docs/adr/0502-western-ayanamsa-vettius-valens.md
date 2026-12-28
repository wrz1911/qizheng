# ADR-0502：西洋恒星黄道新增 Vettius Valens 体系

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/ayanamsa_types.hpp` 的
  `AyanamsaSystem` 新增 `VettiusValens`；`src/ayanamsa.cpp` 以
  1 Jan 150 CE（儒略历；JD 1775845.5 TT）的公开锚点 −2.9422°（Swiss
  Ephemeris 公开 ayanamsa 表的 `Vettius Valens` 行，注明由 Holden 1995
  p.12 的 Valens 历元导出，取月交点口径）按既有 IAU 2006/P03 总进动黄经
  传播，`ayanamsa_system_name` 返回 `Vettius Valens`；`app/src/main.cpp`
  的 `--ayanamsa-system` 接受 `vettius-valens`（也接受 `vettius_valens`、
  `valens`、`Vettius Valens` 与 `VettiusValens`）；`tests/chart_jpl_test.cpp`
  与 `app/tests/app_test.cpp` 增加测试；不改 `Chart`、既有体系值、应用
  视图/LAP 格式、页面、盘种或布局
- 范围：`include/qizheng/ayanamsa_types.hpp`、`include/qizheng/ayanamsa.hpp`、
  `src/ayanamsa.cpp`、`app/src/main.cpp`、`tests/chart_jpl_test.cpp`、
  `app/tests/app_test.cpp`、`docs/WESTERN.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、数据
  文件、依赖或页面
- 承接：[ADR-0216](0216-ayanamsa-sidereal-zodiac.md) 的体系锚点与 P03
  传播、[ADR-0430](0430-ayanamsa-custom-anchor.md) 的锚点机制、
  [ADR-0406](0406-app-sidereal-chart-view-lap-state.md) 的应用视图/LAP，
  以及 [ADR-0501](0501-western-ayanamsa-babylonian-britton.md) 的
  Babylonian/Britton 接入模式

## 背景

`AyanamsaSystem` 在 ADR-0501 后包含十个体系；缺口清单仍列其他 ayanamsa
体系。Swiss Ephemeris 公开 ayanamsa 表的 `Vettius Valens` 条目给出
1 Jan 150 CE（儒略历；JD 1775845.5 TT）的锚点 −2.9422°，并注明由 Holden
1995 p.12 的 Valens 历元导出，取月交点口径。本轮按本库既有“公开锚点 +
P03”模型接入为具名体系；负锚点按现有归一化约定表示为 `[0, 360)`（该
锚点 Mean 为 `357°03′28″`）。

## 决定

1. `AyanamsaSystem` 追加 `VettiusValens`；`ayanamsa_system_name` 返回
   `Vettius Valens`（未知枚举仍为空）。
2. 锚点为 1 Jan 150 CE（儒略历；JD 1775845.5 TT）的 ayanamsa −2.9422°，
   按本库既有的 IAU 2006（P03）总进动黄经从锚点传播到目标日期；`True`
   仍加 IAU 2000B 黄经章动；结果按既有 `ayanamsa_deg` 约定归一到
   `[0, 360)`。
3. 不采用其他历元或岁差模型；需要其他口径时可使用 ADR-0430 的自定义
   锚点 API。既有体系值与默认行为不变。
4. 应用 `--ayanamsa-system` 接受 `vettius-valens`（也接受
   `vettius_valens`、`valens`、`Vettius Valens` 与 `VettiusValens`），
   默认仍 Fagan/Bradley；应用恒星黄道视图与只读 LAP 的格式、页面、
   盘种或布局不变。
5. 领域测试核对锚点 Mean 为 `360° − 2.9422°`、名称、J2000 在 20°..30°
   之间并与 Lahiri 之差在两日期恒定；应用测试核对 `VettiusValens` +
   `Mean` 视图；真实 LAP 以
   `--ayanamsa-system vettius-valens --ayanamsa-kind mean` 验证。

## 边界

锚点时刻、目标 TT、体系枚举合法性由既有 `ayanamsa_deg` 校验；错误带
`ayanamsa` 上下文。不调用星历，不依赖 UT1/ΔT；不把其他软件的历元或
岁差实现纳入本库。

## 验证

- `tests/chart_jpl_test.cpp` 验证锚点 Mean 精确等于 `360° − 2.9422°`、
  名称、J2000 在 20°..30° 之间、与 Lahiri 之差在两日期恒定；
  `qizheng.chart_jpl` 4.30 秒通过。
- `app/tests/app_test.cpp` 以 `VettiusValens` + `Mean` 核对视图；真实 LAP
  启动 8.39 秒，摘要 `恒星黄道 · Vettius Valens · 平 · 黄经偏移 23.157° ·
  12 锚点`（首条 `太阳 本命 238.922° 恒星 215.765°`）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
