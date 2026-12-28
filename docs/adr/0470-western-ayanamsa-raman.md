# ADR-0470：西洋恒星黄道新增 Raman 体系

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/ayanamsa_types.hpp` 的
  `AyanamsaSystem` 新增 `Raman`；`src/ayanamsa.cpp` 以 J1912.0
  （JD 2419403.0 TT）的 `21°11′29″` 为公开锚点、按既有 IAU 2006/P03
  总进动黄经传播，`ayanamsa_system_name` 返回 `Raman`；
  `app/src/main.cpp` 的 `--ayanamsa-system` 接受 `raman`（及 `Raman`）；
  `tests/chart_jpl_test.cpp` 与 `app/tests/app_test.cpp` 增加测试；不改
  `Chart`、既有 Fagan/Bradley、Lahiri、Krishnamurti 值、应用视图/LAP
  格式、页面、盘种或布局
- 范围：`include/qizheng/ayanamsa_types.hpp`、`include/qizheng/ayanamsa.hpp`、
  `src/ayanamsa.cpp`、`app/src/main.cpp`、`tests/chart_jpl_test.cpp`、
  `app/tests/app_test.cpp`、`docs/WESTERN.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、数据
  文件、依赖或页面
- 承接：[ADR-0216](0216-ayanamsa-sidereal-zodiac.md) 的体系锚点与 P03
  传播、[ADR-0430](0430-ayanamsa-custom-anchor.md) 的锚点机制、
  [ADR-0406](0406-app-sidereal-chart-view-lap-state.md) 的应用视图/LAP，
  以及 [ADR-0467](0467-western-ayanamsa-krishnamurti.md) 的 Krishnamurti
  接入模式

## 背景

`AyanamsaSystem` 在 ADR-0467 后包含 Fagan/Bradley、Lahiri 与
Krishnamurti；缺口清单仍列 Raman、Yukteshwar 等其他 ayanamsa 体系。
Raman（B.V. Raman）体系在公开资料中给出 1912 年的 ayanamsa 锚点
`21°11′29″`。本轮按本库既有的锚点 + P03 总进动模型接入为具名体系，使
领域、启动参数与只读 LAP 视图可用，不改变既有体系与默认值。

## 决定

1. `AyanamsaSystem` 追加 `Raman`；`ayanamsa_system_name` 返回 `Raman`
   （未知枚举仍为空）。
2. Raman 的锚点为 J1912.0（JD 2419403.0 TT）的平 ayanamsa `21°11′29″`
   （`21 + 11/60 + 29/3600` 度），按本库既有 IAU 2006（P03）总进动黄经从
   锚点传播；`True` 仍按既有规则只加目标日期的 IAU 2000B 黄经章动。
   **不使用** Raman 文献中的自身线性年率；因此与部分 Raman 软件在 2000
   年附近可能有约 0.3′ 的差异（本仓库口径在文档与 ADR 中显式说明，不
   冒充软件实现的精确复刻）。
3. 应用 `--ayanamsa-system` 接受 `raman` 与 `Raman`；既有
   `fagan-bradley`/`lahiri`/`krishnamurti`/`kp` 行为不变；默认仍为
   Fagan/Bradley。应用恒星黄道视图与 LAP 状态沿用 `恒星黄道 · Raman · 平
   · 黄经偏移 N.NNN° · 12 锚点` 格式（视图函数的 `system`/`kind` 回显）。
4. 测试：`tests/chart_jpl_test.cpp` 新增 Raman 锚点（Mean 于 J1912.0 等于
   `21°11′29″`）、名称、小于 Lahiri、与 Lahiri 之差在两日期恒定（同用
   P03）等检查；`app/tests/app_test.cpp` 以 `Raman` + `Mean` 调用视图并
   核对摘要前缀；真实 LAP 启动校验。原先把枚举当非法的断言已使用 99，
   不受新增枚举值影响。
5. 不改变 Fagan/Bradley、Lahiri 与 Krishnamurti 的锚点、值、名称、默认
   行为、星历、盘种、界面或 LAP 字段；不包含 Yukteshwar 等其他体系。

## 理由

Raman 的公开锚点可单点定义；本库已把“锚点 + P03 传播 + 可选 IAU 2000B
章动”作为所有体系的统一模型，追加具名体系不引入新数据表或算法分支，也
便于后续其他体系继续沿用同一框架。明确不使用 Raman 年率，避免把近似
模型混同为 Raman 软件结果的精确复刻。

## 验证

- 领域：`qizheng.chart_jpl` 4.32 秒（Raman 锚点 Mean 等于 `21°11′29″`、
  名称、小于 Lahiri、与 Lahiri 之差在两日期一致）；
- 应用：`qizheng.app` 8.51 秒，以桩盘核对
  `make_western_sidereal_chart_view_model(chart, Raman, Mean)` 的
  `system`/`kind`/`summary` 前缀与 12 条文本；
- 真实 LAP：`--ayanamsa-system raman --ayanamsa-kind mean` 启动 8.61 秒，
  `state.sidereal_chart` 为 `恒星黄道 · Raman · 平 · 黄经偏移 22.782° ·
  12 锚点`，列表 12 条（首条 `太阳 本命 238.922° 恒星 216.140°`）；默认
  启动仍为 Fagan/Bradley；
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接 0 缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 来源与边界

- Raman 的 1912 年锚点 `21°11′29″` 参考公开的 Raman ayanamsa 说明（如
  oxiephemeris 文档中“Raman anchor, 21 deg 11’ 29″ for the year 1912”的
  记录）；传播与章动沿用 ADR-0216 的既有 IAU 2006/P03 与 IAU 2000B
  模型；不复制任何第三方代码、表格、字符串或数据文件。
- 本轮不实现 Raman 的自身线性年率、Yukteshwar 等其他 ayanamsa 体系或
  恒星宫头算法；不改应用页面视觉或其他盘种。
