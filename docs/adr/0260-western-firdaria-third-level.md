# ADR-0260：西洋法达第三层细分（L1..L3）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`FirdariaOptions` 末尾追加 `max_level`
  （默认 2，接受 1..3）；`FirdariaSet` 回显 `max_level`；
  `FirdariaSubperiod` 末尾追加 `children`；`FirdariaMoment` 末尾追加
  `subsubperiod`；`firdaria_at` 支持第三层查询；位于 `qizheng::western`
  核心库；不修改 `Chart`、星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0161](0161-western-firdaria.md) 的后续说明；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0161](0161-western-firdaria.md) 的主/子周期、
  [ADR-0212](0212-western-firdaria-ab-subperiods.md) 的 AB 比例子周期、
  [ADR-0251](0251-western-firdaria-node-subperiods.md) 的节点主周期细分
  与 [ADR-0258](0258-western-firdaria-ab-node-subperiods.md) 的 AB 节点
  细分，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 11 域“法达”
  的“第三层细分”缺口
- 决定：提供可选的第三层细分（`max_level = 3`），经典七等分法按等分七段、
  AB 比例法按九位参与者 75 年加权，均从父 L2 主星起循环；默认
  `max_level = 2` 的行为与字段不变

## 背景

法达已有主周期（L1）、子周期（L2）、昼夜序、节点位置、可选两轮、AB
比例子周期与节点主周期细分，但缺口清单记录“第三层细分未实现”。公开
资料通常只给出 L1/L2 的明确规则，没有统一的第三层算法。本仓库已有
[ADR-0256](0256-western-decennials-l3-l4.md) 为希腊十年按“父周期标称
长度 × 曜小年 / 129”递归细分的先例；对法达采用同一思路的显式扩展：
每一层继续使用其父层所用的统治者序列与权重规则，从父周期主星起展开，
再把末段终点强制对齐父周期终点，避免浮点误差造成年度缺口。

## 决定

1. `FirdariaOptions` 末尾追加 `std::uint8_t max_level = 2;`，只接受
   1..3：
   - 1：只返回主周期 `majors`，不生成 `subperiods`/`children`；
   - 2（默认）：主周期 + L2 子周期，与既有行为逐字段一致；
   - 3：在每个 L2 子周期内再生成第三层 `children`。
   其他值返回错误 `firdaria max_level must be in 1..3`。
   `FirdariaSet` 末尾追加 `max_level` 回显选项。
2. `FirdariaSubperiod` 末尾追加 `std::vector<FirdariaSubperiod> children;`；
   默认空。`FirdariaMoment` 末尾追加
   `std::optional<FirdariaSubperiod> subsubperiod;`，`firdaria_at` 在命中
   L2 后继续按左闭右开匹配其 `children`，命中则回填（`max_level = 1`
   时 `subperiod` 为空，`max_level = 2` 时 `subsubperiod` 为空）。
3. 第三层规则（`max_level >= 3`）：
   - `Equal`：每个 L2（不论来自行星主周期还是节点主周期）从该 L2 主星
     起沿迦勒底顺序循环七个等长子周期，每段长度 = 父 L2 年龄长度 / 7；
     首段起点等于父 L2 起点，末段终点强制等于父 L2 终点；年龄与 TDB
     仍按 `natal + age * year_days` 计算；
   - `AbProportional`：每个 L2 以本命九位主序列（七曜加南北交点，已按
     昼夜与 `node_placement` 排定）从该 L2 主星处循环九位参与者，每位
     时长 = 父 L2 年龄长度 × 参与者法达年数 / 75；首段起点等于父 L2
     起点，末段终点强制等于父 L2 终点；
   - 节点 L2 与行星 L2 使用同一规则；节点主周期在
     `include_node_subperiods=false` 时没有 L2，因此也没有 L3。
4. `max_level = 2` 时所有既有字段、顺序、数量与数值不变；
   `max_level = 1` 时 `FirdariaSet::majors` 的统治者与起止边界不变，
   仅去掉子周期；`cycle_count = 2` 时每个主周期分别按上述规则生成。
5. 不实现第四层及以上细分、其他轮转/权重规则、其他年长/轮数约定、
   页面/LAP 接入或解释文本；不调用星历、不修改 `Chart`、相位、盘种、
   应用界面。

## 依据

- L1/L2、七等分、AB 九位比例与节点主周期规则沿用
  [ADR-0161](0161-western-firdaria.md)、
  [ADR-0212](0212-western-firdaria-ab-subperiods.md)、
  [ADR-0251](0251-western-firdaria-node-subperiods.md)、
  [ADR-0258](0258-western-firdaria-ab-node-subperiods.md) 的公开来源
  [Firdaria](https://en.wikipedia.org/wiki/Firdaria) 与
  [stellium firdaria research](https://github.com/katelouie/stellium/blob/4df853d127b85f9689e0c384ac9c68448f9684f4/docs/methodology/research/firdaria.md)；
- 公开资料没有定义第三层；本 ADR 的第三层规则是本仓库按既有序列与权重
  规则自行推导的显式约定，不声称是传统法达的唯一做法，不复制第三方
  代码、表或字符串。

## 验证

- 桩测试（`tests/western_test.cpp`）：
  - 默认 `max_level = 2` 不生成 `children`（既有结果逐项不变）；
  - `max_level = 1` 的 9 个主周期无 `subperiods`，`firdaria_at` 无
    `subperiod`；
  - `max_level = 3` 且 `Equal`：每个 L2 生成 7 个 L3，从 L2 主星起沿
    迦勒底顺序循环，长度 = L2 时长 / 7，首末对齐 L2；节点主周期开启
    节点细分时同样核对；
  - `max_level = 3` 且 `AbProportional`：每个 L2 生成 9 个 L3，从 L2
    主星起沿本命九位主序列循环，长度按 75 年权重比例分配；日盘、夜盘
    与 AB 节点细分组合均核对；
  - `firdaria_at` 命中 L3 时返回 `subperiod` 与 `subsubperiod` 且统治者
    与所在 L3 一致；非法 `max_level = 4` 返回错误。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：`max_level = 3` 的 Equal
  与 AB+节点细分下逐 L2 核对 7/9 个 L3 的统治者、起止年龄与 TDB；
  `firdaria_at` 在 L3 起点返回对应 `subsubperiod`。
- 三套构建零警告、CTest（18/18、19/19、19/19）与 LAP 冒烟通过；
  Markdown 链接与 `git diff --check` 通过；应用界面与截图未改动。

## 后果

- 第 11 域仍为“部分”：法达已有 L1..L3 与两种细分口径；仍缺第四层、
  页面/LAP 接入与其他可选变体；25 域计数不变；
- 默认 `max_level = 2` 的所有调用与结果不变；只新增末尾字段、第三层
  子周期与对应查询字段/错误路径。
