# ADR-0473：西洋恒星黄道新增 Yukteshwar 体系

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/ayanamsa_types.hpp` 的
  `AyanamsaSystem` 新增 `Yukteshwar`；`src/ayanamsa.cpp` 以 1894 年春分
  （JD 2412908.124575 TT，1894-03-20 14:59 TT）的公开锚点
  `20°54′36″` 按既有 IAU 2006/P03 总进动黄经传播，
  `ayanamsa_system_name` 返回 `Yukteshwar`；`app/src/main.cpp` 的
  `--ayanamsa-system` 接受 `yukteshwar`（及 `Yukteshwar`）；
  `tests/chart_jpl_test.cpp` 与 `app/tests/app_test.cpp` 增加测试；不改
  `Chart`、既有 Fagan/Bradley、Lahiri、Krishnamurti、Raman 值、应用视图/
  LAP 格式、页面、盘种或布局
- 范围：`include/qizheng/ayanamsa_types.hpp`、`include/qizheng/ayanamsa.hpp`、
  `src/ayanamsa.cpp`、`app/src/main.cpp`、`tests/chart_jpl_test.cpp`、
  `app/tests/app_test.cpp`、`docs/WESTERN.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、数据
  文件、依赖或页面
- 承接：[ADR-0216](0216-ayanamsa-sidereal-zodiac.md) 的体系锚点与 P03
  传播、[ADR-0430](0430-ayanamsa-custom-anchor.md) 的锚点机制、
  [ADR-0406](0406-app-sidereal-chart-view-lap-state.md) 的应用视图/LAP，
  以及 [ADR-0470](0470-western-ayanamsa-raman.md) 的 Raman 接入模式

## 背景

`AyanamsaSystem` 在 ADR-0470 后包含 Fagan/Bradley、Lahiri、
Krishnamurti 与 Raman；缺口清单仍列 Yukteshwar 等其他 ayanamsa 体系。
公开资料（Swami Sri Yukteswar, *The Holy Science*，1920 年及后续部分
修订版，Yogoda Satsanga Society of India，p. xx；另见 Swiss Ephemeris
公开文档的 Yukteshwar 条目与 LibEphemeris 的 ayanamsha 说明）给出
1894 年春分的 ayanamsa 为 `20°54′36″`；部分版本与人名研究指出该值
按现代岁差实际对应 1893 年，且 Yukteshwar 使用的是 499 CE 零 ayanamsa
与 `54″/年`（Suryasiddhanta）的线性岁差率。Swiss Ephemeris 文档还
说明其预设定义取自 Graham Dawson，与书中的字面锚点口径并不相同。

## 决定

1. `AyanamsaSystem` 追加 `Yukteshwar`；`ayanamsa_system_name` 返回
   `Yukteshwar`（未知枚举仍为空）。
2. Yukteshwar 的锚点为 1894 年春分（JD 2412908.124575 TT，即
   1894-03-20 14:59 TT；按 Meeus 春分公式推算，并与 1894 年天文历与
   现代历表所列 1894-03-20 14:59 UTC 交叉核对）的
   `20°54′36″`，按本库既有的 IAU 2006（P03）总进动黄经从锚点传播到
   目标日期；`True` 仍加 IAU 2000B 黄经章动。
3. 不使用 Yukteshwar 文献自身的 `54″/年` 线性岁差；部分版本将锚点
   记作 1893 年。需要复现其他历元或软件口径时，可使用 ADR-0430 的
   自定义锚点 API。与 Swiss Ephemeris 预设（据其文档取 Graham Dawson
   的定义）在 2000 年附近可能相差数角分。
4. 应用 `--ayanamsa-system` 接受 `yukteshwar`（及 `Yukteshwar`），默认
   仍 Fagan/Bradley；应用恒星黄道视图与只读 LAP 的格式、页面、盘种或
   布局不变。
5. 领域测试核对锚点 Mean 精确等于 `20°54′36″`、名称、值小于 Lahiri 与
   Raman、与 Lahiri 之差在两日期恒定；应用测试核对 `Yukteshwar` +
   `Mean` 视图；真实 LAP 以 `--ayanamsa-system yukteshwar --ayanamsa-kind
   mean` 验证。
6. 不实现其他 ayanamsa 体系；不改既有体系的值与默认行为。

## 边界

锚点时刻、目标 TT、体系枚举合法性由既有 `ayanamsa_deg` 校验；错误带
`ayanamsa` 上下文。不调用星历，不依赖 UT1/ΔT；不把 Yukteshwar 的线性
岁差、Revati 星位口径或其他软件的具体历元实现纳入本库。

## 验证

- `tests/chart_jpl_test.cpp` 验证锚点 Mean 精确等于 `20°54′36″`、名称、
  小于 Lahiri 与 Raman、与 Lahiri 之差在两日期恒定；`qizheng.chart_jpl`
  4.25 秒通过。
- `app/tests/app_test.cpp` 以 `Yukteshwar` + `Mean` 核对视图；真实 LAP
  启动 8.76 秒，摘要 `恒星黄道 · Yukteshwar · 平 · 黄经偏移 22.749° ·
  12 锚点`（首条 `太阳 本命 238.922° 恒星 216.173°`）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
