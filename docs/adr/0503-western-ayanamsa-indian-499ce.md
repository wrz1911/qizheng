# ADR-0503：西洋恒星黄道新增 499 CE 印度六个体系

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/ayanamsa_types.hpp` 的
  `AyanamsaSystem` 追加 `Suryasiddhanta`、`SuryasiddhantaMeanSun`、
  `Aryabhata`、`AryabhataMeanSun`、`SSRevati`、`SSCitra`；`src/ayanamsa.cpp`
  按 Swiss Ephemeris 公开 ayanamsa 表的同名行给出 21 Mar 499 CE 的锚点
  （其中 `Suryasiddhanta` 与 `SS Revati`/`SS Citra` 用 JD 1903396.8128654
  TT，`Aryabhata` 用 JD 1903396.7895321 TT，四个 mean Sun 变体使用同历元
  的负锚点），按既有 IAU 2006/P03 总进动黄经传播，`ayanamsa_system_name`
  返回 `Suryasiddhanta`、`Suryasiddhanta, mean Sun`、`Aryabhata`、
  `Aryabhata, mean Sun`、`SS Revati`、`SS Citra`；`app/src/main.cpp` 的
  `--ayanamsa-system` 接受 `suryasiddhanta`、`suryasiddhanta-mean-sun`、
  `aryabhata`、`aryabhata-mean-sun`、`ss-revati`、`ss-citra`（及下划线/
  简写别名）；`tests/chart_jpl_test.cpp` 与 `app/tests/app_test.cpp` 增加
  测试；不改 `Chart`、既有体系值、应用视图/LAP 格式、页面、盘种或布局
- 范围：`include/qizheng/ayanamsa_types.hpp`、`include/qizheng/ayanamsa.hpp`、
  `src/ayanamsa.cpp`、`app/src/main.cpp`、`tests/chart_jpl_test.cpp`、
  `app/tests/app_test.cpp`、`docs/WESTERN.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、数据
  文件、依赖或页面
- 承接：[ADR-0216](0216-ayanamsa-sidereal-zodiac.md) 的体系锚点与 P03
  传播、[ADR-0430](0430-ayanamsa-custom-anchor.md) 的锚点机制、
  [ADR-0406](0406-app-sidereal-chart-view-lap-state.md) 的应用视图/LAP，
  以及 [ADR-0502](0502-western-ayanamsa-vettius-valens.md) 的接入模式

## 背景

`AyanamsaSystem` 在 ADR-0502 后包含十一个体系。Swiss Ephemeris 公开
ayanamsa 表给出一组以 21 Mar 499 CE（mean equinox of date，Ujjain）为
零点的印度体系：`Suryasiddhanta`、`Suryasiddhanta, mean Sun`、`Aryabhata`、
`Aryabhata, mean Sun`、`SS Revati`、`SS Citra`，其中 mean Sun 变体与
Revati/Citra 使用同历元的非零锚点。本轮按本库既有“公开锚点 + P03”模型
批量接入为具名体系；非零负锚点按现有归一化约定表示为 `[0, 360)`。

## 决定

1. `AyanamsaSystem` 追加六个枚举值，`ayanamsa_system_name` 返回对应名称
   （未知枚举仍为空）。
2. 锚点与来源：

   | 体系 | 锚点 JD (TT) | 平 ayanamsa | 归一化 Mean |
   | --- | --- | --- | --- |
   | `Suryasiddhanta` | 1903396.8128654 | 0° | 0° |
   | `SuryasiddhantaMeanSun` | 1903396.8128654 | −0.21463395° | 359°47′12″ |
   | `Aryabhata` | 1903396.7895321 | 0° | 0° |
   | `AryabhataMeanSun` | 1903396.7895321 | −0.23763238° | 359°45′44″ |
   | `SSRevati` | 1903396.8128654 | −0.79167046° | 359°12′30″ |
   | `SSCitra` | 1903396.8128654 | 2.11070444° | 2°06′38″ |

   全部按本库既有的 IAU 2006（P03）总进动黄经从锚点传播到目标日期；
   `True` 仍加 IAU 2000B 黄经章动；结果按既有 `ayanamsa_deg` 约定归一到
   `[0, 360)`。
3. 不采用其他历元或岁差模型；需要其他口径时可使用 ADR-0430 的自定义
   锚点 API。既有体系值与默认行为不变。
4. 应用 `--ayanamsa-system` 接受 `suryasiddhanta`（及 `Suryasiddhanta`）、
   `suryasiddhanta-mean-sun`（及 `suryasiddhanta_mean_sun`、
   `Suryasiddhanta, mean Sun`、`SuryasiddhantaMeanSun`）、`aryabhata`（及
   `Aryabhata`）、`aryabhata-mean-sun`（及 `aryabhata_mean_sun`、
   `Aryabhata, mean Sun`、`AryabhataMeanSun`）、`ss-revati`（及
   `ss_revati`、`revati`、`SS Revati`、`SSRevati`）与 `ss-citra`（及
   `ss_citra`、`citra`、`SS Citra`、`SSCitra`），默认仍 Fagan/Bradley；
   应用恒星黄道视图与只读 LAP 的格式、页面、盘种或布局不变。
5. 领域测试以表驱动核对六个体系的锚点 Mean、名称、J2000 范围（四者
   20°..22°、SS Revati 20°..21°、SS Citra 22°..24°）与对 Lahiri 差恒定；
   应用测试核对六个体系的 `+Mean` 视图；真实 LAP 逐一验证六个体系。

## 边界

锚点时刻、目标 TT、体系枚举合法性由既有 `ayanamsa_deg` 校验；错误带
`ayanamsa` 上下文。不调用星历，不依赖 UT1/ΔT；不把其他软件的历元、
岁差实现或传统岁差年率纳入本库。

## 验证

- `tests/chart_jpl_test.cpp` 以表驱动核对六个体系的锚点 Mean、名称、
  J2000 范围与对 Lahiri 差恒定（1e-10）；`qizheng.chart_jpl` 4.31 秒通过。
- `app/tests/app_test.cpp` 核对六个 `+Mean` 视图的 system/kind、摘要
  前缀与首条 `太阳 本命`；真实 LAP 启动 8.51–9.10 秒，六个摘要分别
  为 `恒星黄道 · Suryasiddhanta · 平 · 黄经偏移 21.257° · 12 锚点`、
  `恒星黄道 · Suryasiddhanta, mean Sun · 平 · 黄经偏移 21.042° · 12 锚点`、
  `恒星黄道 · Aryabhata · 平 · 黄经偏移 21.257° · 12 锚点`、
  `恒星黄道 · Aryabhata, mean Sun · 平 · 黄经偏移 21.019° · 12 锚点`、
  `恒星黄道 · SS Revati · 平 · 黄经偏移 20.465° · 12 锚点`、
  `恒星黄道 · SS Citra · 平 · 黄经偏移 23.367° · 12 锚点`；
  首条太阳本命均为 238.922°，恒星分别为 217.665°/217.880°/
  217.665°/217.903°/218.457°/215.555°。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
