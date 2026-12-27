# ADR-0212：西洋法达 AB 比例子周期

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `FirdariaSubperiodMethod`；在
  `FirdariaOptions` 中新增 `subperiod_method`（默认 `Equal`）、在
  `FirdariaSet` 中记录采用的子周期方法；扩展现有 `firdaria_periods` 与
  `firdaria_at`；不修改 `Chart`、既有默认七等分结果、主周期/节点位、
  相位、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0161](0161-western-firdaria.md) 的法达主/子周期、节点位与
  七等分子周期，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 11 域
  “法达”的现代 AB 比例法缺口
- 决定：在既有法达接口上增加显式的 AB 比例子周期方法；默认仍古典
  七等分，AB 要求包含节点、节点主周期仍不细分，并以本命九位主序列从
  主周期统治者处轮转作为九位子周期的明确约定

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 11 域已有法达主/子周期、
昼夜序、节点位置、是否包含节点与 1/2 轮重复，但明确尚无现代 AB 比例
法。古典法达把每颗行星主周期分成七个等长行星子周期，从主周期统治者
起沿迦勒底顺序循环；节点主周期不细分。现代 AB 比例法则把子周期改成
按各统治者自身法达年数加权，并让南北交点参与子周期：

- 每位参与者的时长为主周期年数乘该参与者自身法达年数再除以 75；
- 参与者为七古典行星加南北交点，共九位；
- 该方法是现代少数派变体，不是古典法达的通行规则。

公开资料没有把节点在九位子周期中的轮转位置、以及节点主周期是否细分
写成唯一无歧义的算法说明。本仓库不把某一现代软件的实现当作传统标准，
而是在结果和 ADR 中明确本实现采用的约定。

## 决定

1. 新增 `FirdariaSubperiodMethod { Equal, AbProportional }`。
   `FirdariaOptions` 末尾追加 `subperiod_method`，默认
   `FirdariaSubperiodMethod::Equal`，保持既有七等分子周期与所有结果数量、
   顺序、边界不变。`FirdariaSet` 记录本次采用的子周期方法；`firdaria_at`
   沿用相同选项。
2. AB 比例法只接受 `include_nodes=true`；否则返回错误，避免出现有节点
   主周期却没有节点子周期参与的含混表。非法 `subperiod_method` 枚举值
   返回错误。节点主周期在两种方法下都不生成子周期；本实现不新增节点
   主周期的细分规则。
3. 对每颗行星主周期，取本次主周期序列（七曜加南北交点，已经由昼夜与
   `node_placement` 排定）并从主周期统治者处循环，得到九位参与者。
   这明确规定了节点在子周期中的相对位置：沿用本命主序列的节点位置，
   不做独立的子周期节点排序。该约定是本仓库的显式实现选择，不声称是
   所有公开 AB 资料的唯一版本。
4. 九个自周期的时长为主周期年数乘该参与者法达年数再除以 75；边界按
   累计年数推进，最后一项目标结束年龄强制等于主周期结束，避免浮点
   累计误差造成年度缺口。每个子周期保存统治者、起止年龄与起止 TDB；
   起止 TDB 仍由 `chart.request.jd_tdb + age * year_days` 计算。
5. 默认 `Equal` 仍严格保持既有行为：行星主周期七个等长行星子周期，
   从主周期统治者起按七曜迦勒底顺序循环；节点主周期无子周期。AB 方法
   不改变主周期顺序、节点位置选项、昼夜判定、年长、轮数或 `firdaria_at`
   的左闭右开查询语义。
6. 不调用星历、不修改 `Chart`、不写入相位、盘种、LAP 或界面；不新增
   第三层细分、无节点 AB 版本或其他现代变体。

## 验证

- 桩测试：
  - 默认结果的 `subperiod_method` 为 `Equal`，既有七等分子周期测试不变；
  - 日生盘 AB：太阳主周期九位顺序为
    Sun, Venus, Mercury, Moon, Saturn, Jupiter, Mars, North Node,
    South Node；太阳主周期内各段为 `主周期年数 × 参与者年数 / 75`，
    首尾与相邻边界一致；
  - 金星主周期从金星起轮转九位参与者；夜生盘默认节点置后时月亮主周期
    从月亮起按夜生序列轮转；夜生 `AfterMars` 下火星主周期的节点紧随
    火星，验证 AB 沿用主序列的节点位置；
  - `firdaria_at` 在 AB 子周期边界返回对应统治者；节点主周期仍无子周期；
  - AB 与 `include_nodes=false` 组合、非法 `subperiod_method` 返回错误。
- 真实 DE440s：
  - 核对 AB 结果的 `subperiod_method`、主周期数量与 75 年总长；
  - 每个行星主周期有九个连续子周期，顺序与本命主序列从主周期统治者
    处轮转一致，时长满足 75 年权重公式，起止年龄/TDB 连续且首尾贴合
    主周期；
  - 节点主周期无子周期；核对 `firdaria_at` 在 AB 子周期边界定位正确。
- 三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
  本地 Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- 第 11 域“法达”在默认七等分之外新增显式 AB 比例法；仍为“部分”，因为
  节点主周期的细分规则、无节点 AB 版本、第三层细分与盘面/LAP 集成尚未
  实现；25 域总体计数保持**完整 8、部分 17、缺 0**；
- 默认法达调用、既有测试与其他领域 API 不受影响；调用方必须显式设置
  `subperiod_method=AbProportional` 才会得到九位加权子周期；
- AB 的节点顺序约定已固化在本 ADR 与结果结构中；后续若采用另一种公开
  顺序，应新增显式选项而不是改变既有 AB 语义。

## 来源与边界

AB 比例法的“主周期年数 × 参与者自身年数 / 75”和七曜加南北交点共九位
参与者，参考
[Modified Fardars or Firdariyyah](https://www.aswinsubramanyan.com/post/modified-fardars-or-firdaria)；
节点参与、节点主周期不细分与主/子周期顺序的历史综述参考
[Firdaria: Sources, Values, and Contested Points](https://raw.githubusercontent.com/katelouie/stellium/refs/heads/main/docs/methodology/research/firdaria.md)
与 [Firdaria](https://en.wikipedia.org/wiki/Firdaria)。本仓库只按公开规则
自行实现，不复制其代码、数据表、字符串表或资源；AB 是公开的现代少数派
变体，本 ADR 的九位轮转与节点主周期不细分是显式项目约定，不声称与
任何商业软件或所有 AB 资料一致。

## 后续

- 节点主周期在经典七等分法下的可选细分由
  [ADR-0251](0251-western-firdaria-node-subperiods.md) 的
  `include_node_subperiods` 提供；AB 法与本选项同时使用返回错误，
  本 ADR 的 AB 子周期口径不变。
