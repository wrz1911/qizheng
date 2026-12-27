# ADR-0320：西洋法达第四层细分（L1..L4）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`FirdariaOptions::max_level` 接受 1..4；
  `FirdariaMoment` 末尾追加 `subsubsubperiod`；`firdaria_periods` 通过既有
  递归 `append_children` 生成第四层 `children`；`firdaria_at` 在命中 L3
  后继续匹配其 `children` 回填第四层；`tests/western_test.cpp` 增加 L4
  独立重算与查询，`tests/chart_jpl_test.cpp` 增加真实 DE440s 盘的 Equal
  L4 核对；不修改 `Chart`、星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0161](0161-western-firdaria.md) 的主/子周期、
  [ADR-0212](0212-western-firdaria-ab-subperiods.md) 的 AB 比例子周期、
  [ADR-0251](0251-western-firdaria-node-subperiods.md) 与
  [ADR-0258](0258-western-firdaria-ab-node-subperiods.md) 的节点细分、
  [ADR-0260](0260-western-firdaria-third-level.md) 的第三层细分，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 11 域“法达”的
  “第四层及以上未实现”
- 决定：把法达可选细分的深度从 L3 推进到 L4：`max_level = 4` 时，每个
  L3 子周期继续按与其父层相同的规则分为该层的子周期；`max_level` 只接受
  1..4，默认仍为 2，1/2/3 的既有结果逐字段不变。第五层及以上不实现

## 背景

法达已有主周期（L1）、等分/AB 比例子周期（L2）、节点主周期细分与可选
第三层细分（ADR-0260：`max_level` 1..3，`FirdariaSubperiod::children`
与 `FirdariaMoment::subsubperiod`）。缺口清单仍记“第四层及以上未实现”。
公开资料通常只给出 L1/L2 的明确规则，没有统一的更深层算法；本仓库在
ADR-0260 已用“每一层沿用父层方法、从父周期主星起按同一序列展开、末段
终点对齐父周期终点”的显式扩展规则实现 L3。本轮按同一思路再推进一层，
并继续限定为第四层，不承诺第五层及以上。

## 决定

1. `FirdariaOptions::max_level` 只接受 1..4；其他值返回错误
   `firdaria max_level must be in 1..4`：
   - 1：只返回主周期；
   - 2（默认）：主周期 + L2 `subperiods`；
   - 3：每个 L2 生成 L3 `children`；
   - 4：每个 L3 再生成 L4 `children`。
2. 第四层规则（`max_level = 4`），对每个 L3 子周期：
   - `Equal`：从该 L3 主星起沿迦勒底顺序循环七个等长子周期，每段长度 =
     L3 年龄长度 / 7；首段起点等于 L3 起点，末段终点强制等于 L3 终点；
   - `AbProportional`：从该 L3 主星起沿本命九位主序列循环九位参与者，
     每位时长 = L3 年龄长度 × 参与者法达年数 / 75；九项之和等于 L3 年龄
     长度，首段起点等于 L3 起点，末段终点强制等于 L3 终点；
   - 年龄与 TDB 仍按 `natal + age × year_days` 计算；节点 L3 与行星 L3
     使用同一规则；达到 `max_level` 的 L4 节点 `children` 为空。
3. `FirdariaMoment` 末尾追加
   `std::optional<FirdariaSubperiod> subsubsubperiod;`；`firdaria_at` 在
   命中 L3 后继续在 `child.children` 中按左闭右开匹配，命中则回填第四层。
   `max_level = 2` 时 `subsubperiod` 为空，`max_level = 3` 时
   `subsubsubperiod` 为空，既有行为不变。
4. 不实现第五层及以上、其他轮转/权重规则、其他年长/轮数约定、页面/LAP
   接入或解释文本；不调用星历、不修改 `Chart`、相位、盘种或应用界面。

## 验证

- 桩测试（`tests/western_test.cpp`）：
  - `max_level = 4` 的 Equal、AB、节点（`include_node_subperiods=true`）
    法达表：逐层独立重算每个 L4 段的统治者、起点/终点年龄与 TDB（Equal
    七等分从 L3 主星起沿迦勒底顺序；AB 九位按 75 年权重从 L3 主星起），
    并核对 L4 不再有子项；
- `firdaria_at` 在 L4 段起点返回 L2/L3/L4 三级统治者一致的
  `subperiod`/`subsubperiod`/`subsubsubperiod`；
- `max_level = 5` 报错，`max_level = 1..3` 与默认行为不变。
- 真实 DE440s 本命盘（`tests/chart_jpl_test.cpp`）：核对 `max_level = 4`
  Equal 的 9 个主周期每个 L3 的 7 个 L4 段（统治者、起止年龄/TDB、末段
  对齐父 L3 终点），并在首个 L4 段起点核对 `subsubsubperiod` 查询。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 法达可选细分支持到第四层；表结构仍用嵌套 `children`，查询字段增加
  一个可选层级；默认（`max_level = 2`）与既有 L1/L2/L3 结果不变，应用
  与 LAP 无变化。

## 来源与边界

- 主/子周期、AB 比例、节点细分与第三层规则沿用
  [ADR-0161](0161-western-firdaria.md)、
  [ADR-0212](0212-western-firdaria-ab-subperiods.md)、
  [ADR-0251](0251-western-firdaria-node-subperiods.md)、
  [ADR-0258](0258-western-firdaria-ab-node-subperiods.md) 与
  [ADR-0260](0260-western-firdaria-third-level.md)；
- 第四层为本仓库按同一递归规则显式扩展；不复制第三方代码、数据、字符串
  或表格，不新增外部数据。
