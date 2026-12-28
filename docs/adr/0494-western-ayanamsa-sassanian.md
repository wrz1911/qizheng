# ADR-0494：西洋恒星黄道新增 Sassanian 体系

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/ayanamsa_types.hpp` 的
  `AyanamsaSystem` 新增 `Sassanian`；`src/ayanamsa.cpp` 以
  JD 1927135.8747793 TT（约公元 564 年 3 月 18 日）的零 ayanamsa 锚点
  （0°；Swiss Ephemeris 公开 ayanamsa 表的 `Sassanian` 行）按既有
  IAU 2006/P03 总进动黄经传播，`ayanamsa_system_name` 返回 `Sassanian`；
  `app/src/main.cpp` 的 `--ayanamsa-system` 接受 `sassanian`（也接受
  `Sassanian`）；`tests/chart_jpl_test.cpp` 与 `app/tests/app_test.cpp`
  增加测试；不改 `Chart`、既有体系值、应用视图/LAP 格式、页面、盘种或
  布局
- 范围：`include/qizheng/ayanamsa_types.hpp`、`include/qizheng/ayanamsa.hpp`、
  `src/ayanamsa.cpp`、`app/src/main.cpp`、`tests/chart_jpl_test.cpp`、
  `app/tests/app_test.cpp`、`docs/WESTERN.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、数据
  文件、依赖或页面
- 承接：[ADR-0216](0216-ayanamsa-sidereal-zodiac.md) 的体系锚点与 P03
  传播、[ADR-0430](0430-ayanamsa-custom-anchor.md) 的锚点机制、
  [ADR-0406](0406-app-sidereal-chart-view-lap-state.md) 的应用视图/LAP，
  以及 [ADR-0489](0489-western-ayanamsa-hipparchos.md) 的 Hipparchos
  接入模式

## 背景

`AyanamsaSystem` 在 ADR-0489 后包含 Fagan/Bradley、Lahiri、Krishnamurti、
Raman、Yukteshwar、Usha/Shashi、De Luce 与 Hipparchos；缺口清单仍列
其他 ayanamsa 体系。Swiss Ephemeris 公开 ayanamsa 表的 `Sassanian`
行给出 JD 1927135.8747793 TT 的零 ayanamsa 锚点（0°）。本轮按本库既有
“公开锚点 + P03”模型接入为具名体系；该锚点按 P03 传播在 J2000 约为
19.99°。

## 决定

1. `AyanamsaSystem` 追加 `Sassanian`；`ayanamsa_system_name` 返回
   `Sassanian`（未知枚举仍为空）。
2. Sassanian 的锚点为 JD 1927135.8747793 TT 的零 ayanamsa（0°），按本库
   既有的 IAU 2006（P03）总进动黄经从锚点传播到目标日期；`True` 仍加
   IAU 2000B 黄经章动；结果按既有 `ayanamsa_deg` 约定归一到 `[0, 360)`。
3. 不采用其他岁差模型或历元；需要其他口径时可使用 ADR-0430 的自定义
   锚点 API。既有体系值与默认行为不变。
4. 应用 `--ayanamsa-system` 接受 `sassanian`（也接受 `Sassanian`），
   默认仍 Fagan/Bradley；应用恒星黄道视图与只读 LAP 的格式、页面、
   盘种或布局不变。
5. 领域测试核对锚点 Mean 精确等于 0°、名称、J2000 在 15°..25° 之间并与
   Lahiri 之差在两日期恒定；应用测试核对 `Sassanian` + `Mean` 视图；
   真实 LAP 以 `--ayanamsa-system sassanian --ayanamsa-kind mean` 验证。

## 边界

锚点时刻、目标 TT、体系枚举合法性由既有 `ayanamsa_deg` 校验；错误带
`ayanamsa` 上下文。不调用星历，不依赖 UT1/ΔT；不把其他软件的历元或
岁差实现纳入本库。

## 验证

- `tests/chart_jpl_test.cpp` 验证锚点 Mean 精确等于 0°、名称、J2000 在
  15°..25° 之间、与 Lahiri 之差在两日期恒定；`qizheng.chart_jpl` 4.31 秒
  通过。
- `app/tests/app_test.cpp` 以 `Sassanian` + `Mean` 核对视图；真实 LAP
  启动 9.04 秒，摘要 `恒星黄道 · Sassanian · 平 · 黄经偏移 20.355° ·
  12 锚点`（首条 `太阳 本命 238.922° 恒星 218.567°`）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
