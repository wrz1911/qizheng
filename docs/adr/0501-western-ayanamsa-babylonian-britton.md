# ADR-0501：西洋恒星黄道新增 Babylonian/Britton 体系

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/ayanamsa_types.hpp` 的
  `AyanamsaSystem` 新增 `BabylonianBritton`；`src/ayanamsa.cpp` 以
  1 Jan 1 BCE（儒略历，天文年 0；JD 1721057.5 TT）的公开锚点 −3.2°
  （John P. Britton, "Studies in Babylonian lunar theory: part III. The
  introduction of the uniform zodiac", Arch. Hist. Exact Sci. (2010)
  64:617–663, p.630；Swiss Ephemeris 公开 ayanamsa 表的
  `Babylonian/Britton` 行）按既有 IAU 2006/P03 总进动黄经传播，
  `ayanamsa_system_name` 返回 `Babylonian/Britton`；`app/src/main.cpp` 的
  `--ayanamsa-system` 接受 `babylonian-britton`（也接受
  `babylonian_britton`、`britton`、`Babylonian/Britton` 与
  `BabylonianBritton`）；`tests/chart_jpl_test.cpp` 与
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
  以及 [ADR-0494](0494-western-ayanamsa-sassanian.md) 的 Sassanian 接入
  模式

## 背景

`AyanamsaSystem` 在 ADR-0494 后包含九个体系；缺口清单仍列其他 ayanamsa
体系。Swiss Ephemeris 公开 ayanamsa 表的 `Babylonian/Britton` 条目给出
1 Jan 1 BCE（儒略历，天文年 0；JD 1721057.5 TT）的锚点 −3.2°，并引用
John P. Britton 2010 年的巴比伦黄道零点研究。本轮按本库既有“公开锚点 +
P03”模型接入为具名体系；负锚点按现有归一化约定表示为 `[0, 360)`（该
锚点 Mean 为 `356°48′`）。

## 决定

1. `AyanamsaSystem` 追加 `BabylonianBritton`；`ayanamsa_system_name`
   返回 `Babylonian/Britton`（未知枚举仍为空）。
2. 锚点为 1 Jan 1 BCE（儒略历，天文年 0；JD 1721057.5 TT）的 ayanamsa
   −3.2°，按本库既有的 IAU 2006（P03）总进动黄经从锚点传播到目标日期；
   `True` 仍加 IAU 2000B 黄经章动；结果按既有 `ayanamsa_deg` 约定归一到
   `[0, 360)`。
3. 不采用其他历元或岁差模型；需要其他口径时可使用 ADR-0430 的自定义
   锚点 API。既有体系值与默认行为不变。
4. 应用 `--ayanamsa-system` 接受 `babylonian-britton`（也接受
   `babylonian_britton`、`britton`、`Babylonian/Britton` 与
   `BabylonianBritton`），默认仍 Fagan/Bradley；应用恒星黄道视图与只读
   LAP 的格式、页面、盘种或布局不变。
5. 领域测试核对锚点 Mean 为 `360° − 3.2°`、名称、J2000 在 20°..30°
   之间并与 Lahiri 之差在两日期恒定；应用测试核对
   `BabylonianBritton` + `Mean` 视图；真实 LAP 以
   `--ayanamsa-system babylonian-britton --ayanamsa-kind mean` 验证。

## 边界

锚点时刻、目标 TT、体系枚举合法性由既有 `ayanamsa_deg` 校验；错误带
`ayanamsa` 上下文。不调用星历，不依赖 UT1/ΔT；不把其他软件的历元或
岁差实现纳入本库。

## 验证

- `tests/chart_jpl_test.cpp` 验证锚点 Mean 精确等于 `360° − 3.2°`、名称、
  J2000 在 20°..30° 之间、与 Lahiri 之差在两日期恒定；
  `qizheng.chart_jpl` 4.14 秒通过。
- `app/tests/app_test.cpp` 以 `BabylonianBritton` + `Mean` 核对视图；
  真实 LAP 启动 7.16 秒，摘要 `恒星黄道 · Babylonian/Britton · 平 ·
  黄经偏移 24.977° · 12 锚点`（首条 `太阳 本命 238.922° 恒星 213.945°`）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
