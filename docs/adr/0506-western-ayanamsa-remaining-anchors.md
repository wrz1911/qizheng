# ADR-0506：西洋恒星黄道新增剩余有锚点体系

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/ayanamsa_types.hpp` 的
  `AyanamsaSystem` 追加 `J2000`、`J1900`、`B1950`、`Aryabhata522`、
  `Lahiri1940`、`LahiriVP285`、`KrishnamurtiVP291`、`LahiriICRC`、
  `SkydramMardyks`、`GalacticEquatorFiorenza`；`src/ayanamsa.cpp` 按 Swiss
  Ephemeris 公开 ayanamsa 表的同名行给出锚点，按既有 IAU 2006/P03 总
  进动黄经传播，`ayanamsa_system_name` 返回 `J2000`、`J1900`、`B1950`、
  `Aryabhata 522`、`Lahiri 1940`、`Lahiri VP285`、
  `Krishnamurti-Senthilathiban`、`Lahiri ICRC`、`Skydram (Mardyks)`、
  `Galactic Equator (Fiorenza)`；`app/src/main.cpp` 的 `--ayanamsa-system`
  接受对应别名（`j2000`、`j1900`、`b1950`、`aryabhata-522`、
  `lahiri-1940`、`lahiri-vp285`、`krishnamurti-vp291`、`lahiri-icrc`、
  `skydram`、`galactic-equator-fiorenza` 及下划线/名称写法）；
  `tests/chart_jpl_test.cpp` 与 `app/tests/app_test.cpp` 增加测试；不改
  `Chart`、既有体系值、应用视图/LAP 格式、页面、盘种或布局
- 范围：`include/qizheng/ayanamsa_types.hpp`、`include/qizheng/ayanamsa.hpp`、
  `src/ayanamsa.cpp`、`app/src/main.cpp`、`tests/chart_jpl_test.cpp`、
  `app/tests/app_test.cpp`、`docs/WESTERN.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、数据
  文件、依赖或页面
- 承接：[ADR-0216](0216-ayanamsa-sidereal-zodiac.md) 的体系锚点与 P03
  传播、[ADR-0430](0430-ayanamsa-custom-anchor.md) 的锚点机制、
  [ADR-0406](0406-app-sidereal-chart-view-lap-state.md) 的应用视图/LAP、
  [ADR-0503](0503-western-ayanamsa-indian-499ce.md) 与
  [ADR-0504](0504-western-ayanamsa-babylonian-reconstructions.md) 的批量
  表驱动接入模式

## 背景

`AyanamsaSystem` 在 ADR-0504 后包含二十三个体系。Swiss Ephemeris 公开
ayanamsa 表还列出若干**明确给出历元与锚点值**的体系：`J2000`、`J1900`、
`B1950` 零锚点，`Aryabhata 522`、`Lahiri 1940`、`Lahiri VP285`、
`Krishnamurti-Senthilathiban`、`Lahiri ICRC`、`Skydram (Mardyks)` 与
`Galactic Equator (Fiorenza)`。本轮按本库既有“公开锚点 + P03”模型批量
接入；其余以动态恒星/银心位置定义的体系（True Citra/Revati/Pushya/
Mula、Galactic 系列等）不在本轮范围，留待既有通用恒星定义基础设施
（ADR-0448）扩展。

## 决定

1. `AyanamsaSystem` 追加十个枚举值，`ayanamsa_system_name` 返回对应名称
   （未知枚举仍为空）。
2. 锚点与来源（Swiss Ephemeris 公开 ayanamsa 表同名行）：

   | 体系 | 锚点 JD (TT) | 平 ayanamsa | J2000 参考值 |
   | --- | --- | --- | --- |
   | `J2000` | 2451545.0 | 0° | 0° |
   | `J1900` | 2415020.0 | 0° | 约 1.3966° |
   | `B1950` | 2433282.42345905 | 0° | 约 0.6984° |
   | `Aryabhata522` | 1911797.740782065 | 0° | 约 20.5758° |
   | `Lahiri1940` | 2415020.0 | 22.44597222° | 约 23.8426° |
   | `LahiriVP285` | 1825235.2458513028 | 0° | 约 23.8634° |
   | `KrishnamurtiVP291` | 1827424.752255678 | 0° | 约 23.7803° |
   | `LahiriICRC` | 2435553.5 | 23.25° − 0.00464207° | 约 23.8569° |
   | `SkydramMardyks` | 2451079.734892 | 30° | 约 30.0178° |
   | `GalacticEquatorFiorenza` | 2451544.5 | 25° | 约 25.0000° |

   全部按本库既有的 IAU 2006（P03）总进动黄经从锚点传播到目标日期；
   `True` 仍加 IAU 2000B 黄经章动；结果归一到 `[0, 360)`。`Lahiri1940`
   与 `LahiriICRC` 在原表中使用 Newcomb 岁差多项式，本库统一采用 P03，
   不复制其 Newcomb 年率，可能与按原多项式实现的软件有角秒级差异。
3. 不采用其他历元或岁差模型；需要其他口径时可使用 ADR-0430 的自定义
   锚点 API。既有体系值与默认行为不变。
4. 应用 `--ayanamsa-system` 接受 `j2000`（及 `J2000`）、`j1900`、`b1950`、
   `aryabhata-522`（及 `aryabhata_522`、`Aryabhata 522`、`Aryabhata522`）、
   `lahiri-1940`（及 `lahiri_1940`、`Lahiri 1940`、`Lahiri1940`）、
   `lahiri-vp285`（及 `lahiri_vp285`、`Lahiri VP285`、`LahiriVP285`）、
   `krishnamurti-vp291`（及 `krishnamurti_vp291`、
   `krishnamurti-senthilathiban`、`Krishnamurti VP291`、
   `Krishnamurti-Senthilathiban`、`KrishnamurtiVP291`）、`lahiri-icrc`
   （及 `lahiri_icrc`、`Lahiri ICRC`、`LahiriICRC`）、`skydram`（及
   `skydram-mardyks`、`mardyks`、`Skydram (Mardyks)`、`SkydramMardyks`）与
   `galactic-equator-fiorenza`（及 `galactic_equator_fiorenza`、`fiorenza`、
   `Galactic Equator (Fiorenza)`、`GalacticEquatorFiorenza`），默认仍
   Fagan/Bradley；应用恒星黄道视图与只读 LAP 的格式、页面、盘种或布局
   不变。
5. 领域测试以表驱动核对十个体系的锚点 Mean、名称、J2000 范围与对 Lahiri
   差恒定；应用测试核对十个体系的 `+Mean` 视图；真实 LAP 逐一验证十个
   体系。

## 边界

锚点时刻、目标 TT、体系枚举合法性由既有 `ayanamsa_deg` 校验；错误带
`ayanamsa` 上下文。不调用星历，不依赖 UT1/ΔT；不把其他软件的历元、
岁差实现或 Newcomb 多项式纳入本库。

## 验证

- `tests/chart_jpl_test.cpp` 以表驱动核对十个体系的锚点 Mean、名称、
  J2000 范围与对 Lahiri 差恒定（1e-10）；`qizheng.chart_jpl` 4.30 秒通过。
- `app/tests/app_test.cpp` 核对十个 `+Mean` 视图的 system/kind、摘要
  前缀与首条 `太阳 本命`；真实 LAP 启动 8.46–8.93 秒，十个摘要分别为
  `恒星黄道 · J2000 · 平 · 黄经偏移 0.362° · 12 锚点`、
  `恒星黄道 · J1900 · 平 · 黄经偏移 1.758° · 12 锚点`、
  `恒星黄道 · B1950 · 平 · 黄经偏移 1.060° · 12 锚点`、
  `恒星黄道 · Aryabhata 522 · 平 · 黄经偏移 20.937° · 12 锚点`、
  `恒星黄道 · Lahiri 1940 · 平 · 黄经偏移 24.204° · 12 锚点`、
  `恒星黄道 · Lahiri VP285 · 平 · 黄经偏移 24.225° · 12 锚点`、
  `恒星黄道 · Krishnamurti-Senthilathiban · 平 · 黄经偏移 24.142° · 12 锚点`、
  `恒星黄道 · Lahiri ICRC · 平 · 黄经偏移 24.219° · 12 锚点`、
  `恒星黄道 · Skydram (Mardyks) · 平 · 黄经偏移 30.379° · 12 锚点`、
  `恒星黄道 · Galactic Equator (Fiorenza) · 平 · 黄经偏移 25.362° · 12 锚点`；
  首条太阳本命均为 238.922°，恒星分别为 238.560°/237.164°/237.862°/
  217.984°/214.718°/214.697°/214.780°/214.703°/208.542°/213.560°。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
