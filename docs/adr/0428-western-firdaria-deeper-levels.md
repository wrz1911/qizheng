# ADR-0428：西洋法达第五、六层细分

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 的
  `FirdariaOptions::max_level` 接受 1..6，`FirdariaMoment` 末尾追加
  `std::vector<FirdariaSubperiod> deeper_subperiods`；`src/western.cpp`
  的 `firdaria_at` 由固定三层嵌套改为按 `options.max_level` 逐层下钻的
  循环，第五、六层匹配子周期依次压入 `deeper_subperiods`；
  `tests/western_test.cpp` 与 `tests/chart_jpl_test.cpp` 增加桩盘/真实
  DE440s 五、六层验证；`app/tests/app_test.cpp` 的法达视图非法 `max_level`
  断言由旧的 5 改为 7（新上限 6）；不修改既有 1..4 结果、`Chart`、星历、
  盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `app/tests/app_test.cpp`、`docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、
  `README.md`、`AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0161](0161-western-firdaria.md) 的法达周期与
  [ADR-0320](0320-western-firdaria-fourth-level.md) 的第四层细分（同
  `Equal` 七等分 / `AbProportional` 九位比例递归），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 11 域“第五层及以上
  未实现”

## 背景

法达领域已有 1..4 层细分：`FirdariaSubperiod::children` 按父层统治者与
同一细分方法递归生成，第四层由 ADR-0320 提供，`firdaria_at` 以固定嵌套
循环返回 `subperiod`/`subsubperiod`/`subsubsubperiod`。缺口第 11 域仍记
“第五层及以上未实现”。递归构建本身已按 `max_level` 泛化，本轮把上限
扩到 1..6，并把 `firdaria_at` 的匹配改成逐层循环，使第五、六层可查询；
层数越高，子周期数按 `Equal` 7 倍、`AbProportional` 9 倍指数增长，故
明确限定在 6 层。

## 决定

1. `FirdariaOptions::max_level` 接受 1..6（默认仍为 2）；1..4 的既有
   结果不变；7 及以上报 `firdaria max_level must be in 1..6`。
2. 第 5、6 层沿用父层方法递归生成 `children`：`Equal` 从父周期主星起
   沿迦勒底顺序七等分；`AbProportional` 从父周期主星起沿本命九位主序列
   循环、以参与者法达年数/75 比例九分；首段起点对齐父周期起点、末段
   终点对齐父周期终点，年龄与 TDB 同式；节点主周期同规则；达到
   `max_level` 的层 `children` 为空。
3. `FirdariaMoment` 末尾追加
   `std::vector<FirdariaSubperiod> deeper_subperiods`：
   `max_level = 5` 时 `deeper_subperiods[0]` 为第五层匹配子周期，
   `max_level = 6` 时 `deeper_subperiods[1]` 为第六层匹配子周期；未达到
   对应层级为空；既有 `subperiod`/`subsubperiod`/`subsubsubperiod`
   字段与语义不变。
4. `firdaria_at` 改为沿 `subperiod` → `children` 逐层匹配（第 3..max_level
   层），第 3、4 层写入既有字段，第 5、6 层依次压入
   `deeper_subperiods`；左闭右开与其余前提、错误不变。
5. 不调用星历、不修改 `Chart`、不写入相位、盘种或界面；应用法达视图与
   LAP 默认 `max_level = 2`，新层不进入既有应用/LAP 字段。

## 验证

- 桩盘（`tests/western_test.cpp`）：`max_level = 5` 的 Equal 周期表核对
  L2→L3→L4→L5 每层各 7 项的 `children` 结构与 L5 `children` 为空；
  `firdaria_at` 在 1 岁目标返回 L2/L3/L4 与 `deeper_subperiods.size() == 1`，
  其第五层与父 L4 的一个子项统治者/起点一致且包含目标；`max_level = 6`
  时 L6 非空、L6 `children` 为空，`deeper_subperiods.size() == 2` 且第六
  层与第五层子项一致；AB 比例法 `max_level = 5` 每层 9 项、第五层
  `children` 为空且 `firdaria_at` 返回 1 个更深子周期；`max_level = 7`
  报错。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：对真实本命盘重复五、六层
  结构与 `deeper_subperiods` 路径核对。
- `app/tests/app_test.cpp` 的法达视图非法 `max_level` 断言改为 7，
  专项 `qizheng.app` 通过 8.24 秒。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 法达细分从 L4 扩到 L6，`firdaria_at` 可返回第五、六层路径；
  `FirdariaMoment` 因新增 vector 字段改变结构布局，调用方需按项目源码
  重新构建。
- 第 7 层及以上不提供（每层按 7/9 倍指数增长，内存与时间不可控）。
- 应用法达视图、LAP 与页面未新增层级展示；视觉细节另由人工配合。

## 来源与边界

- 法达主/子周期、昼夜序、节点与 AB 比例法沿用 [ADR-0161](0161-western-firdaria.md)、
  [ADR-0212](0212-western-firdaria-ab-subperiods.md)、
  [ADR-0251](0251-western-firdaria-node-subperiods.md) 与
  [ADR-0258](0258-western-firdaria-ab-node-subperiods.md)；
- 第三、四层的递归方法沿用 [ADR-0260](0260-western-firdaria-third-level.md)
  与 [ADR-0320](0320-western-firdaria-fourth-level.md)；
- 本轮只采用既有公开数学/年代规则自行扩展与验证，不复制第三方代码、
  表格、示例数据或字符串，不新增外部数据或来源。
