# ADR-0251：西洋法达节点主周期细分

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增
  `FirdariaOptions::include_node_subperiods`（默认 false）与
  `FirdariaSet::include_node_subperiods`；在
  `FirdariaSubperiodMethod::Equal` 且开启选项时把南北交点主周期各分成
  七个等长子周期，从火星起沿迦勒底顺序循环；`AbProportional` 与开启
  选项同时使用返回错误；旧默认结果不变；位于 `qizheng::western` 核心库；
  不修改 `Chart`、星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0161](0161-western-firdaria.md) 与
  [ADR-0212](0212-western-firdaria-ab-subperiods.md) 的后续说明；
  不新增星历、数据文件、依赖或页面
- 后续扩展：[ADR-0258](0258-western-firdaria-ab-node-subperiods.md) 允许
  AB 比例法与节点细分同时使用：AB 比例法下节点主周期也按九位参与者
  比例分成九个子周期；本 ADR 的经典七等分节点细分不变
- 承接：[ADR-0161](0161-western-firdaria.md) 的法达主/子周期与昼夜序、
  节点位置，以及 [ADR-0212](0212-western-firdaria-ab-subperiods.md) 的
  AB 比例子周期
- 决定：在经典七等分法上提供默认关闭的节点主周期细分选项；节点子周期
  从火星起沿七曜迦勒底顺序循环；AB 比例法不与节点细分组合

## 背景

[ADR-0161](0161-western-firdaria.md) 规定南北交点主周期分别为 3 年与
2 年且不细分，[ADR-0212](0212-western-firdaria-ab-subperiods.md) 保持
这一约定。公开法达资料中，节点主周期细分不是通例：多数把节点主周期
视为单个未细分周期；不过也有软件提供显式选项把节点主周期也分七段。
[Moira 的公开 `timelords.py`](https://raw.githubusercontent.com/TheDaniel166/moira/refs/heads/main/moira/timelords.py)
（GPL，仅作行为参考，不复制代码）的
`firdaria(..., include_node_subperiods=...)` 给出
`include_node_subperiods`（默认 false；true 时 North/South Node 主周期
也细分为七个等长行星子周期，子周期从火星在迦勒底序的位置开始循环）。
缺口清单因此记录“节点主周期细分”未实现。

## 决定

1. `FirdariaOptions` 追加 `bool include_node_subperiods = false;`；
   `FirdariaSet` 同名字段记录本次选项值。
2. 仅当 `subperiod_method == Equal` 且 `include_node_subperiods == true`
   时，南北交点主周期各分成七个等长子周期，每段长度为节点主周期年数
   除以 7（北交点 3/7 年、南交点 2/7 年）；统治者顺序从火星起沿现有
   `kChaldeanCycle`（太阳、金星、水星、月亮、土星、木星、火星）循环，
   即火星、太阳、金星、水星、月亮、土星、木星。
3. 节点子周期的年龄与 TDB 起止与行星子周期采用同一计算方式，最后一段
   结束复用主周期 `end_age_years`/`end_jd_tdb`，保持连续无缝。
4. `AbProportional` 与 `include_node_subperiods == true` 同时使用返回
   错误 `firdaria AB subperiod method does not support node subperiods`，
   因为公开 AB 定义未给出节点主周期按 AB 权重细分的口径。
5. 默认 `include_node_subperiods == false` 时，所有既有结果、`firdaria_at`
   行为与默认值不变；`firdaria_at` 无需改动，它会遍历节点主周期新生成
   的子周期并返回对应 `subperiod`。
6. 昼夜、节点位置（AfterAllPlanets/AfterMars）、include_nodes、
   cycle_count、year_days 等选项与节点细分正交；`include_nodes=false`
   时无节点主周期，该选项不起作用。

## 测试

- 桩测试（`tests/western_test.cpp`）：默认日/夜盘的集合字段为 false
  且节点主周期无子周期；开启后白盘/夜盘南北节点各有 7 个子周期，顺序
  火星→太阳→金星→水星→月亮→土星→木星，长度分别 3/7 与 2/7 年，年龄
  连续覆盖主周期，JD 与 `natal + age * year_days` 一致；行星子周期与
  默认集合逐字段一致；夜盘 AfterMars 节点主周期位于索引 4、5 且同样
  细分；`firdaria_at` 在节点第一、二子周期中间返回火星、太阳；
  AB 与节点细分同时启用返回错误。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：对真实本命盘调用开启选项的
  `firdaria_periods`，独立核对南北交点主周期各 7 个子周期的统治者、
  起止年龄与 TDB，以及行星子周期与默认结果逐字段一致；`firdaria_at`
  在 70.214 年附近返回北交点主周期与火星子周期。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；本轮未改动应用代码，界面与截图未改动；本地 Markdown 链接
  无缺失。

## 来源与边界

- [Firdaria](https://en.wikipedia.org/wiki/Firdaria)：法达主周期长度、
  七等分子周期与南/北交点年数；
- [Moira `timelords.py`](https://raw.githubusercontent.com/TheDaniel166/moira/refs/heads/main/moira/timelords.py)：
  `include_node_subperiods` 选项与默认关闭行为（GPL 项目，仅作行为
  参考，不复制代码、表或字符串）；
- 节点子周期从火星起这一点按 Moira 的公开实现约定；本 ADR 明确这是
  项目采用的约定，不声称所有公开资料都如此规定。本仓库按既有
  `kChaldeanCycle` 与自身年龄/TDB 计算独立实现。
