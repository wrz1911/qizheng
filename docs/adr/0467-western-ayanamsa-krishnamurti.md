# ADR-0467：西洋恒星黄道新增 Krishnamurti（KP）体系

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/ayanamsa_types.hpp` 的
  `AyanamsaSystem` 新增 `Krishnamurti`；`src/ayanamsa.cpp` 以 J1900.0
  （JD 2415020.0 TT）的 `22°21′50″` 为公开锚点、按既有 IAU 2006/P03
  总进动黄经传播，`ayanamsa_system_name` 返回 `Krishnamurti`；
  `app/src/main.cpp` 的 `--ayanamsa-system` 接受 `krishnamurti`/`kp`
  （及 `Krishnamurti`）；`tests/chart_jpl_test.cpp`、`tests/western_test.cpp`
  与 `app/tests/app_test.cpp` 更新/新增测试；不改 `Chart`、既有
  Fagan/Bradley 与 Lahiri 值、应用视图/LAP 格式、页面、盘种或布局
- 范围：`include/qizheng/ayanamsa_types.hpp`、`include/qizheng/ayanamsa.hpp`、
  `src/ayanamsa.cpp`、`app/src/main.cpp`、`tests/chart_jpl_test.cpp`、
  `tests/western_test.cpp`、`app/tests/app_test.cpp`、`docs/WESTERN.md`、
  `docs/APP.md`、`docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0216](0216-ayanamsa-sidereal-zodiac.md) 的体系锚点与 P03
  传播、[ADR-0430](0430-ayanamsa-custom-anchor.md) 的锚点机制、
  [ADR-0406](0406-app-sidereal-chart-view-lap-state.md) 的应用视图/LAP
  与 [ADR-0451](0451-western-sidereal-anchor-chart-options.md) 的
  `SiderealOptions::anchor`

## 背景

`AyanamsaSystem` 此前只有 `FaganBradley`（B1950.0 字面 SVP 锚点）与
`Lahiri`（J2000.0 官方值 `23°51′25″.53`）；缺口清单仍列“其他 ayanamsa
体系未做”。Krishnamurti（KP）是公开传统中常用的体系，其公开资料给出
1900 年的 ayanamsa 为 `22°21′50″`。本轮将它按本库既有的锚点 + P03 总进动
模型接入为具名体系，使领域、启动参数与只读 LAP 视图可用，不改变既有
两套体系与默认值。

## 决定

1. `AyanamsaSystem` 追加 `Krishnamurti`；`ayanamsa_system_name` 返回
   `Krishnamurti`（未知枚举仍为空）。
2. Krishnamurti 的锚点为 J1900.0（JD 2415020.0 TT）的平 ayanamsa
   `22°21′50″`（`22 + 21/60 + 50/3600` 度），按本库既有 IAU 2006（P03）
   总进动黄经从锚点传播；`True` 仍按既有规则只加目标日期的 IAU 2000B
   黄经章动。**不使用** KP 文献中基于 Newcomb 的线性年率
   （50.2388475″/年），因此与部分 KP 软件在 2000 年附近可能有约 20″ 的
   差异；本仓库口径在文档与 ADR 中显式说明，不冒充 KP 软件实现。
3. 应用 `--ayanamsa-system` 接受 `krishnamurti`、`kp` 与 `Krishnamurti`；
   既有 `fagan-bradley`/`lahiri` 行为不变；默认仍为 Fagan/Bradley。应用
   恒星黄道视图与 LAP 状态沿用 `恒星黄道 · Krishnamurti · 平 · 黄经偏移
   N.NNN° · 12 锚点` 格式（视图函数的 `system`/`kind` 回显）。
4. 测试：`tests/chart_jpl_test.cpp` 与 `tests/western_test.cpp` 中原先把
   `static_cast<AyanamsaSystem>(2)` 当非法枚举的断言改为 `99`；新增
   Krishnamurti 锚点（Mean 于 J1900.0 等于 `22°21′50″`）、名称、与 Lahiri
   的差在两个日期恒定（同用 P03）、2025 年范围等检查；app 测试以
   `Krishnamurti` + `Mean` 调用视图并核对摘要前缀；真实 LAP 启动校验。
5. 不改变 Fagan/Bradley 与 Lahiri 的锚点、值、名称、默认行为、星历、
   盘种、界面或 LAP 字段；不包含 Raman、Yukteshwar 等其他体系。

## 理由

Krishnamurti 的公开锚点可单点定义；本库已把“锚点 + P03 传播 + 可选
IAU 2000B 章动”作为所有体系的统一模型，追加具名体系不引入新数据表或
算法分支，也便于后续其他体系继续沿用同一框架。明确不使用 KP 年率，
避免把近似模型混同为 KP 软件结果的精确复刻。

## 验证

- 领域：`qizheng.chart_jpl` 4.13 秒（Krishnamurti 锚点 Mean 等于
  `22°21′50″`、名称、小于 Lahiri、与 Lahiri 之差在两个日期一致）、
  `qizheng.western` 2.12 秒（原非法枚举断言改用 99 后仍通过）；
- 应用：`qizheng.app` 以桩盘核对
  `make_western_sidereal_chart_view_model(chart, Krishnamurti, Mean)` 的
  `system`/`kind`/`summary` 前缀与 12 条文本；
- 真实 LAP：`--ayanamsa-system krishnamurti --ayanamsa-kind mean` 启动
  8.33 秒，`state.sidereal_chart` 为 `恒星黄道 · Krishnamurti · 平 ·
  黄经偏移 24.122° · 12 锚点`，列表 12 条（首条 `太阳 本命 238.922°
  恒星 214.800°`）；默认启动仍为 Fagan/Bradley；
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接 0 缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 来源与边界

- KP 的 1900 年锚点 `22°21′50″` 参考公开的 KP/Krishnamurti ayanamsa 说明
  （如 libephemeris 的 AYANAMSHA 文档中 “Krishnamurti ... ayanamsa
  22 degrees 21 minutes 50 seconds at 1900” 的记录）；传播与章动沿用
  ADR-0216 的既有 IAU 2006/P03 与 IAU 2000B 模型；不复制任何第三方代码、
  表格、字符串或数据文件。
- 本轮不实现 KP 的 Newcomb 线性年率、其他 ayanamsa 体系或恒星宫头算法；
  不改应用页面视觉或其他盘种。
