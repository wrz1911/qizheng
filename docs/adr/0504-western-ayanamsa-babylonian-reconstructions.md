# ADR-0504：西洋恒星黄道新增巴比伦黄道零点六体系

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/ayanamsa_types.hpp` 的
  `AyanamsaSystem` 追加 `BabylonianKugler1`、`BabylonianKugler2`、
  `BabylonianKugler3`、`BabylonianHuber`、`BabylonianEtaPiscium`、
  `BabylonianAldebaran`；`src/ayanamsa.cpp` 按 Swiss Ephemeris 公开
  ayanamsa 表的同名行给出巴比伦黄道零点的公开锚点（Kugler 1/2/3、Huber
  与 Aldebaran 用 JD 1684532.5 TT，Eta Piscium 用 JD 1673941 TT），按
  既有 IAU 2006/P03 总进动黄经传播并归一化，`ayanamsa_system_name` 返回
  `Babylonian/Kugler 1`、`Babylonian/Kugler 2`、`Babylonian/Kugler 3`、
  `Babylonian/Huber`、`Babylonian/Eta Piscium`、`Babylonian/Aldebaran =
  15 Tau`；`app/src/main.cpp` 的 `--ayanamsa-system` 接受
  `babylonian-kugler-1`、`babylonian-kugler-2`、`babylonian-kugler-3`、
  `babylonian-huber`、`babylonian-eta-piscium`、`babylonian-aldebaran`
  （及下划线/简写别名）；`tests/chart_jpl_test.cpp` 与
  `app/tests/app_test.cpp` 增加测试；不改 `Chart`、既有体系值、应用
  视图/LAP 格式、页面、盘种或布局
- 范围：`include/qizheng/ayanamsa_types.hpp`、`include/qizheng/ayanamsa.hpp`、
  `src/ayanamsa.cpp`、`app/src/main.cpp`、`tests/chart_jpl_test.cpp`、
  `app/tests/app_test.cpp`、`docs/WESTERN.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、数据
  文件、依赖或页面
- 承接：[ADR-0216](0216-ayanamsa-sidereal-zodiac.md) 的体系锚点与 P03
  传播、[ADR-0430](0430-ayanamsa-custom-anchor.md) 的锚点机制、
  [ADR-0406](0406-app-sidereal-chart-view-lap-state.md) 的应用视图/LAP、
  [ADR-0501](0501-western-ayanamsa-babylonian-britton.md) 的 Babylonian
  系列接入模式与 [ADR-0503](0503-western-ayanamsa-indian-499ce.md) 的
  批量表驱动接入模式

## 背景

`AyanamsaSystem` 在 ADR-0503 后包含十七个体系。Swiss Ephemeris 公开
ayanamsa 表还列出巴比伦黄道零点的若干学术重建：`Babylonian/Kugler 1/2/3`、
`Babylonian/Huber`（P. Huber, "Über den Nullpunkt der babylonischen
Ekliptik", Centaurus 5 (1958) p.192–208）、`Babylonian/Eta Piscium`
（η Psc 上中天时为黄道零点）与 `Babylonian/Aldebaran = 15 Tau`（公元前
100 年 Aldebaran 位于金牛 15°）。这些行都给出明确历元与锚点值，列表
自 2018-09-14 起采用修正后的值。本轮按本库既有“公开锚点 + P03”模型
批量接入为具名体系；负锚点按现有归一化约定表示为 `[0, 360)`。

## 决定

1. `AyanamsaSystem` 追加六个枚举值，`ayanamsa_system_name` 返回对应名称
   （未知枚举仍为空）。
2. 锚点与来源（Swiss Ephemeris 公开 ayanamsa 表同名行）：

   | 体系 | 锚点 JD (TT) | 平 ayanamsa | 归一化 Mean |
   | --- | --- | --- | --- |
   | `BabylonianKugler1` | 1684532.5 | −5.66667° | 354°20′00″ |
   | `BabylonianKugler2` | 1684532.5 | −4.26667° | 355°44′00″ |
   | `BabylonianKugler3` | 1684532.5 | −3.41667° | 356°35′00″ |
   | `BabylonianHuber` | 1684532.5 | −4.46667° | 355°32′00″ |
   | `BabylonianEtaPiscium` | 1673941 | −5.079167° | 354°55′15″ |
   | `BabylonianAldebaran` | 1684532.5 | −4.44138598° | 355°33′31″ |

   全部按本库既有的 IAU 2006（P03）总进动黄经从锚点传播到目标日期；
   `True` 仍加 IAU 2000B 黄经章动；结果按既有 `ayanamsa_deg` 约定归一到
   `[0, 360)`。
3. 不采用其他历元或岁差模型；需要其他口径时可使用 ADR-0430 的自定义
   锚点 API。既有体系值与默认行为不变。
4. 应用 `--ayanamsa-system` 接受 `babylonian-kugler-1`
   （及 `babylonian_kugler_1`、`kugler-1`、`Babylonian/Kugler 1`、
   `BabylonianKugler1`）、`babylonian-kugler-2`、`babylonian-kugler-3`、
   `babylonian-huber`（及 `huber`、`Babylonian/Huber`、`BabylonianHuber`）、
   `babylonian-eta-piscium`（及 `eta-piscium`、`mercier`、
   `Babylonian/Eta Piscium`、`BabylonianEtaPiscium`）与
   `babylonian-aldebaran`（及 `aldebaran`、`Babylonian/Aldebaran = 15 Tau`、
   `BabylonianAldebaran`），默认仍 Fagan/Bradley；应用恒星黄道视图与
   只读 LAP 的格式、页面、盘种或布局不变。
5. 领域测试以表驱动核对六个体系的锚点 Mean、名称、J2000 范围（Kugler 1
   23°..24°、Kugler 2/Huber/Eta Piscium/Aldebaran 24°..25.5°、Kugler 3
   25°..26.5°）与对 Lahiri 差恒定；应用测试核对六个体系的 `+Mean`
   视图；真实 LAP 逐一验证六个体系。

## 边界

锚点时刻、目标 TT、体系枚举合法性由既有 `ayanamsa_deg` 校验；错误带
`ayanamsa` 上下文。不调用星历，不依赖 UT1/ΔT；不把其他软件的历元、
岁差实现或历史重建的细节纳入本库。

## 验证

- `tests/chart_jpl_test.cpp` 以表驱动核对六个体系的锚点 Mean、名称、
  J2000 范围与对 Lahiri 差恒定（1e-10）；`qizheng.chart_jpl` 4.30 秒通过。
- `app/tests/app_test.cpp` 核对六个 `+Mean` 视图的 system/kind、摘要
  前缀与首条 `太阳 本命`；真实 LAP 启动 8.45–9.08 秒，六个摘要分别
  为 `恒星黄道 · Babylonian/Kugler 1 · 平 · 黄经偏移 23.895° · 12 锚点`、
  `恒星黄道 · Babylonian/Kugler 2 · 平 · 黄经偏移 25.295° · 12 锚点`、
  `恒星黄道 · Babylonian/Kugler 3 · 平 · 黄经偏移 26.145° · 12 锚点`、
  `恒星黄道 · Babylonian/Huber · 平 · 黄经偏移 25.095° · 12 锚点`、
  `恒星黄道 · Babylonian/Eta Piscium · 平 · 黄经偏移 24.884° · 12 锚点`、
  `恒星黄道 · Babylonian/Aldebaran = 15 Tau · 平 · 黄经偏移 25.120° ·
  12 锚点`；
  首条太阳本命均为 238.922°，恒星分别为 215.027°/213.627°/212.777°/
  213.827°/214.038°/213.801°。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
