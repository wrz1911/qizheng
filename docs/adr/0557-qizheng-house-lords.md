# ADR-0557：七政十二人事宫宫主星与宫主飞入宫派生 API

- 状态：已接受（2026-12-31）
- 实现状态（2026-12-31）：`include/qizheng/chart.hpp` 新增 `HouseLordInfo`、`house_lord_branch` 与 `house_lords`；`src/chart.cpp` 实现（`qizheng_core`）；应用 `ChartViewModel` 新增 `house_lords_summary`/`house_lords_lines`/`house_lords_text` 并由 `make_chart_view_model` 填充，只读 LAP 新增 `state.house_lords` 与 `state.house_lords_list`；`tests/chart_test.cpp` 与 `app/tests/app_test.cpp` 新增测试；同步 `docs/HOUSES.md`、`README.md`、`AGENTS.md`；不改 `Chart` 核心字段、既有星格规则或视觉
- 范围：上述文件与文档；不新增数据或 CMake 目标
- 关联：复用 `branch_ruler`（宫支主星表）与 `branch_of_house`/`house_of`（十二人事宫映射，见 `docs/HOUSES.md`），与 `star_patterns` 中“财田官福妻嗣宫主”等宫主取法完全同源

## 背景

`docs/HOUSES.md` 原记“尚未实现”：宫主星（命主、财主、官主等派生关系）只有十二宫支主星查表 `branch_ruler`。实际上七政十二人事宫宫主的规则明确：某人、事宫落某宫支，该人事宫的宫主星即为该宫支的宫主 `branch_ruler`；宫主星在本命盘中落入的宫支再经 `house_of` 可求得其飞入的人事宫。本轮将该派生关系正式提供为类型安全的公共领域 API 并接入只读 LAP。

## 决定

1. `HouseLordInfo` 字段：`house`（人事宫 `House` 枚举）、`palace_branch`（该人事宫所在宫支 `branch_of_house(house, life_palace)`）、`lord`（宫主星`branch_ruler(palace_branch)`，只可能为七政日、月、五星之一，不含四余）、`lord_branch`（宫主星在 `Chart::bodies` 中记录的所在宫支）、`lord_house`（宫主飞入的人事宫 `house_of(lord_branch, life_palace)`）。
2. `house_lord_branch(house, life_palace)`：返回指定人事宫与命宫支对应的宫主星（不查 `Chart`），错误前缀 `house lord`；非法 `House`（序号 ≥ 12）或非法 `life_palace` 报错。
3. `house_lords(chart)`：按 `House` 枚举 0..11 顺序返回 `std::array<HouseLordInfo, kHouseCount>`（命宫主、财帛主、兄弟主、田宅主、男女主、奴仆主、夫妻主、疾厄主、迁移主、官禄主、福德主、相貌主）。宫支合法性按 `[0, kEarthlyBranchCount)`（0..11，亥为合法值 11）校验；宫主星位置在 `chart.bodies` 中按 `body == lord` 查找；任一宫支或宫主无效、或命宫支非法时返回带 `house lords` 上下文的错误，不修改 `Chart`、不调用星历。
4. 应用与只读 LAP：
   - `ChartViewModel` 新增 `house_lords_summary`、`house_lords_lines`（12 条）与 `house_lords_text`；由 `make_chart_view_model` 调 `house_lords` 填充，失败留空不影响排盘（与既有 `wuxing_summary` 模式一致）；
   - 每条文本格式 `<宫名> <宫支> 主<星字> 入<落宫名>`（如 `命宫 申 主水 入奴仆`），摘要 `十二宫主 · 命主<星字>入<命主落宫名>`；
   - 只读 LAP 新增 `state.house_lords`（`十二宫主`）与 `state.house_lords_list`（`十二宫主列表`）；不改页面、盘种、布局或绘制。
5. 测试与真实 LAP：
   - `chart_test`：命宫在寅的经典十二宫逆布表精确核对（寅丑子亥戌酉申未午巳辰卯 12 宫支逐一比对），精确宫主锚点：命宫寅主木（Jupiter）、财帛丑主土（Saturn）、官禄巳主水（Mercury）；实盘 12 项 `house_lords` 逐字段与独立`branch_of_house`/`branch_ruler`/`house_of` 核对；非法枚举/地支报错。
     该测试最初抓出了实现中误用 `>= EarthlyBranch::Hai` 把亥宫（11）判为越界的边界 bug（宫主飞入亥宫时失败），修正为 `>= kEarthlyBranchCount` 后通过；
   - `app_test`：对照领域结果独立拼装 12 条文本与摘要并核对 `entries_text`（`house_lords_text`）；
   - 真实 LAP 读取：摘要 `十二宫主 · 命主水入奴仆`，12 条 165 字符（首条 `命宫 申 主水 入奴仆`，第二条 `财帛 未 主月 入奴仆`，末条 `相貌 酉 主金 入奴仆`），无残留窗口。
6. 三套构建（含严格告警 `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 串行执行 19/19、20/20、20/20（`qizheng.chart` 0.08 秒、`qizheng.chart_jpl` 4.56 秒、`qizheng.app` 7.96 秒）；文档相对链接 6772 个 0 缺失；`git diff --check` 通过。
7. 范围与边界：只含宫主派生与落宫关系，不含宫位强弱评分、宫主生克评分、其他流派宫主异说或视觉界面变更。

## 参考

- 《果老星宗》卷一《十二宫例》与 `docs/HOUSES.md` 的宫序逆布规则。
- 本仓库 `branch_ruler` 地支宫主表与 `branch_of_house`/`house_of` 实现。
