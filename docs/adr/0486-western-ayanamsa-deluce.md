# ADR-0486：西洋恒星黄道新增 De Luce 体系

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/ayanamsa_types.hpp` 的
  `AyanamsaSystem` 新增 `DeLuce`；`src/ayanamsa.cpp` 以 1 Jan 1 BCE
  （儒略历，天文年 0；JD 1721057.5 TT）的零 ayanamsa 锚点（0°）按既有
  IAU 2006/P03 总进动黄经传播，`ayanamsa_system_name` 返回 `De Luce`；
  `app/src/main.cpp` 的 `--ayanamsa-system` 接受 `de-luce`（也接受
  `deluce`、`De Luce` 与 `DeLuce`）；`tests/chart_jpl_test.cpp` 与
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
  以及 [ADR-0481](0481-western-ayanamsa-usha-shashi.md) 的 Usha/Shashi
  接入模式

## 背景

`AyanamsaSystem` 在 ADR-0481 后包含 Fagan/Bradley、Lahiri、Krishnamurti、
Raman、Yukteshwar 与 Usha/Shashi；缺口清单仍列其他 ayanamsa 体系。公开
资料（Robert DeLuce, *Constellational Astrology*, 1963, p.5；Swiss
Ephemeris 公开文档的 De Luce 条目）给出：DeLuce 以 1 Jan 1 BCE（天文年
0，儒略历）为出生假设与零 ayanamsa 历元；Swiss Ephemeris 2.09 版将其
校正为“从零 ayanamsa 历元值 0 起、用标准岁差计算”，对应 JD 1721057.5。
文档同时指出其理论与 de facto 用法（1900 年约 26°24′47″）存在差别。
本轮按本库既有“公开锚点 + P03”模型接入为具名体系。

## 决定

1. `AyanamsaSystem` 追加 `DeLuce`；`ayanamsa_system_name` 返回 `De Luce`
   （未知枚举仍为空）。
2. DeLuce 的锚点为 1 Jan 1 BCE（儒略历，天文年 0；JD 1721057.5 TT）的
   零 ayanamsa（0°），按本库既有的 IAU 2006（P03）总进动黄经从锚点
   传播到目标日期；`True` 仍加 IAU 2000B 黄经章动。
3. 不采用其他文献/软件可能使用的 Newcomb 岁差或 de facto 偏移；需要其他
   历元或口径时，可使用 ADR-0430 的自定义锚点 API。
4. 应用 `--ayanamsa-system` 接受 `de-luce`（也接受 `deluce`、`De Luce`
   与 `DeLuce`），默认仍 Fagan/Bradley；应用恒星黄道视图与只读 LAP 的
   格式、页面、盘种或布局不变。
5. 领域测试核对锚点 Mean 精确等于 0°、名称、大于 Lahiri、与 Lahiri 之差
   在两日期恒定；应用测试核对 `DeLuce` + `Mean` 视图；真实 LAP 以
   `--ayanamsa-system de-luce --ayanamsa-kind mean` 验证。
6. 不实现其他 ayanamsa 体系；不改既有体系的值与默认行为。

## 边界

锚点时刻、目标 TT、体系枚举合法性由既有 `ayanamsa_deg` 校验；错误带
`ayanamsa` 上下文。不调用星历，不依赖 UT1/ΔT；不把其他软件的历元或
岁差实现纳入本库。

## 验证

- `tests/chart_jpl_test.cpp` 验证锚点 Mean 精确等于 0°、名称、大于 Lahiri、
  与 Lahiri 之差在两日期恒定；`qizheng.chart_jpl` 4.23 秒通过。
- `app/tests/app_test.cpp` 以 `DeLuce` + `Mean` 核对视图；真实 LAP 启动
  8.34 秒，摘要 `恒星黄道 · De Luce · 平 · 黄经偏移 28.177° · 12 锚点`
  （首条 `太阳 本命 238.922° 恒星 210.745°`）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
