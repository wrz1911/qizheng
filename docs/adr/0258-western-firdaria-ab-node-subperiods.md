# ADR-0258：西洋法达 AB 比例法的节点主周期细分

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：解除“AB 比例法与节点细分互斥”的限制；
  `FirdariaSubperiodMethod::AbProportional` 且
  `include_node_subperiods=true` 时，南北交点主周期也按九位参与者比例
  分成九个子周期；位于 `qizheng::western` 核心库；不修改 `Chart`、
  星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0251](0251-western-firdaria-node-subperiods.md) 的
  后续说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0212](0212-western-firdaria-ab-subperiods.md) 的 AB 比例
  子周期与 [ADR-0251](0251-western-firdaria-node-subperiods.md) 的节点
  主周期细分，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 11 域
  “法达”的“无节点 AB 版本”缺口
- 决定：AB 比例法下节点主周期采用与行星主周期相同的九位参与者比例
  规则；经典七等分法的节点细分不变

## 背景

[ADR-0212](0212-western-firdaria-ab-subperiods.md) 采用现代 AB 比例法：
子周期参与者为七曜加南北交点共九位，每位时长为主周期年数乘该参与者
自身法达年数再除以 75；九项之和等于主周期年数。该 ADR 只给行星主周期
生成子周期，节点主周期仍不细分。
[ADR-0251](0251-western-firdaria-node-subperiods.md) 为经典七等分法增加
了默认关闭的节点主周期细分（七个等长子周期，从火星起循环），并规定
AB 法与节点细分同时使用返回错误。

公开资料没有单独规定 AB 比例法下节点主周期的子周期口径；但 AB 的
核心思想是“节点也参与子周期分配”，而节点主周期本身在 AB 下同样是
75 年体系的一部分。缺口清单因此记录“无节点 AB 版本”。本 ADR 给出
一个与本仓库既有 AB 规则一致的显式约定：节点主周期也按九位参与者
比例细分。

## 决定

1. 删除“`subperiod_method == AbProportional` 且
   `include_node_subperiods == true` 返回错误”的限制；该组合现在有效。
2. AB 比例法下：
   - 行星主周期行为不变：九位参与者从该主周期主星起沿本命九位主序列
     循环，每位时长 = 主周期年数 × 参与者法达年数 / 75；
   - 节点主周期（北 3 年、南 2 年）当 `include_node_subperiods=false`
     时仍不生成子周期；当 `include_node_subperiods=true` 时也生成九个
     子周期：参与者为本命九位主序列（七曜加南北交点，顺序由昼夜与
     `node_placement` 排定）从该节点主星处循环；每位时长 =
     节点主周期年数 × 参与者法达年数 / 75，九项之和等于节点主周期
     年数；首子周期起点等于节点主周期起点，末子周期终点强制等于节点
     主周期终点，年龄与 TDB 起止仍按 `natal + age * year_days` 计算。
3. 经典七等分法（`Equal`）的节点细分不变：`include_node_subperiods=true`
   时节点主周期分成七个等长子周期，从火星起沿迦勒底顺序循环；
   `include_node_subperiods=false` 时节点主周期没有子周期。
4. `include_nodes=false` 时 AB 仍返回错误（无节点主周期，与既有约定
   一致）；`include_nodes=false` 时 `include_node_subperiods` 不起作用。
5. `FirdariaSet::include_node_subperiods`、`subperiod_method`、
   `firdaria_at`（按左闭右开返回当前主/子周期）继续记录/消费这些
   选项；默认选项（`Equal`、`include_node_subperiods=false`）的结果、
   字段、顺序与既有 API 完全不变。
6. 不实现第三层细分、其他节点子周期口径、其他年长/轮数规则；不调用
   星历、不修改 `Chart`、相位、盘种、应用界面或 LAP。

## 依据

- AB 比例法的九位参与者、75 年权重与节点参与原则沿用
  [ADR-0212](0212-western-firdaria-ab-subperiods.md) 的公开来源
  [stellium firdaria research](https://github.com/katelouie/stellium/blob/4df853d127b85f9689e0c384ac9c68448f9684f4/docs/methodology/research/firdaria.md)
  与 [Firdaria](https://en.wikipedia.org/wiki/Firdaria)；
- 节点主周期在经典法下从火星起循环沿用 ADR-0251 的约定；
- AB 下节点主周期采用与行星主周期相同的九位比例规则，是本仓库为
  补齐“节点 AB 版本”而自行定义的显式口径；不声称是任何公开资料的
  唯一规定，不复制第三方代码、表或字符串。

## 验证

- 桩测试（`tests/western_test.cpp`）：夜盘 AB + 节点细分下，北交点
  （主周期索引 7）九个 L2 依次为 北交点、南交点、月亮、土星、木星、
  火星、太阳、金星、水星，南交点（索引 8）为 南交点、月亮、土星、
  木星、火星、太阳、金星、水星、北交点；每段长度按“节点主周期年数 ×
  参与者年数 / 75”独立重算，九项之和与首末边界一致；与默认 AB 的行星
  主周期子周期逐项一致；`firdaria_at` 在 70.1 年返回北交点主周期与
  北交点子周期；默认 AB（未开节点细分）的节点主周期仍无子周期；
  `include_node_subperiods=false` 的经典法与 AB 既有测试保持通过。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：`firdaria_periods` 在
  AB + 节点细分下，9 个主周期都有 9 个子周期，节点主周期子周期按
  法达年数独立核对长度与 TDB 起止；`firdaria_at` 在节点首子周期起点
  返回北交点主周期与首子周期。
- 三套构建零警告、CTest（18/18、19/19、19/19）与 LAP 冒烟通过；
  Markdown 链接与 `git diff --check` 通过；应用界面与截图未改动。

## 后果

- 法达的节点主周期在经典七等分法与 AB 比例法下都可以细分，缺口
  “无节点 AB 版本”闭合；仍缺第三层细分、页面/LAP 接入与其他可选变体；
- 25 域计数不变；默认法达结果、既有 `firdaria_at` 与调用方行为不变。
