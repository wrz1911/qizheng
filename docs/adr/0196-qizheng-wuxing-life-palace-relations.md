# ADR-0196：七政五行生克与命宫恩用仇难

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：新增 `include/qizheng/wuxing.hpp`、
  `src/wuxing.cpp`、`WuXingRelation`、`WuXingRelationSet`、
  `wuxing_relation_name`、`wuxing_generates`、`wuxing_overcomes`、
  `chart_body_wuxing`、`life_palace_wuxing` 与
  `life_palace_wuxing_relations`；实现在 `qizheng::Core`；不修改
  `helper_set`、恩难表、`Chart`、星格、应用界面、LAP 或截图
- 范围：`CMakeLists.txt`、`include/qizheng/wuxing.hpp`、`src/wuxing.cpp`、
  `tests/helper_test.cpp`、`docs/WUXING.md`、`docs/HELPERS.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增数据文件、
  星历、依赖或页面
- 承接：[ADR-0007](0007-helper-rows-and-inheritance.md) 的恩难表边界、
  [ADR-0058](0058-branch-rulers-and-ring-labels.md) 的宫主与宫支五行，
  以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 4 节第 9 块
- 决定：新增独立的命宫五行生克/恩用仇难领域 API；十宫按生克，午未按
  太阳/太阴专表；不回填、不替换现有恩难表

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 4 节把七政第 9 块
“五行生克制化”列为缺，备注为“当前只有恩/难表；不自动从五行生克推导
恩难”。现有 `helper_set` 来自 GoodStar `life-helpers.json`，只实现
数据中实际存在的恩、难两行；ADR-0007 已决定不把表与五行生克自动互推。

公开七政命宫口径给出了完整关系：

- 生我者为恩，我生者为用，我克者为仇，克我者为难；
- 子丑属土、寅亥属木、卯戌属火、辰酉属金、巳申属水；
- 午宫立命属太阳、未宫立命属太阴，各有专表；
- 公开命宫表只用五曜四余（水、金、火、木、土与罗、计、孛、炁），
  不列日、月，也不列同我（比和）。

因此可以把“五行生克→恩用仇难”做成独立领域 API，同时保持恩难表原样。

## 决定

1. 新增 `qizheng/wuxing.hpp`（`qizheng_core`）：
   - `WuXingRelation { En, Yong, Chou, Nan }` 与
     `wuxing_relation_name`；
   - `wuxing_generates(from, to)` / `wuxing_overcomes(from, to)` 给出
     五行相生、相克判断；
   - `WuXingRelationSet` 以位集合保存恩、用、仇、难四类目标星曜，
     位序与 `ChartBody` 一致，提供 `mask`/`contains`/`empty`；
   - `chart_body_wuxing` 返回五曜四余的五行：水星水、金星金、火星火、
     木星木、土星土；四余随正曜（罗火、计土、孛水、炁木）；日、月不在
     普通五行表内，返回空值；
   - `life_palace_wuxing` 给出子丑土、寅亥木、卯戌火、辰酉金、巳申水；
     午、未返回空值；
   - `life_palace_wuxing_relations` 给出十二宫恩用仇难。
2. 普通十宫按“生我、我生、我克、克我”由宫五行与五曜四余生克求集合；
   午宫按太阳（恩金水、用火罗、仇土计、难木气），未宫按太阴（恩金、
   用木气、仇火罗、难土计）。集合只含五曜四余，不含日、月与同我。
3. 保持 [ADR-0007](0007-helper-rows-and-inheritance.md)：
   `helper_set` 不改、不补行、不自动互推；本模块也不读取
   `helper_set`，不以新表回写旧表。两套口径分别以“本星”“命宫”
   为键，调用方需自行选择；测试只检查旧表已有的非空恩、难是新表对应
   集合的子集，不强行让二者相等。
4. 本模块只实现正五行与命宫恩用仇难映射。不实现四时宜忌、节气当令
   用星、恩用仇难强弱、恩受制/仇伤恩等组合判断、变五行/十干化禄、
   坐山化气五行、`Chart` 接入、应用页面或 LAP。
5. 错误与空值：无效元素/星曜/宫支返回空值或错误；`life_palace_wuxing_relations`
   的无效宫支错误带 `life palace wuxing` 上下文；关系名称无效枚举返回
   空串。与 `helper_set` 一样，空集合按空值处理。

## 依据

- “生我者为恩，克我者为难，我克者为仇，我生者为用”及各命宫恩用仇难，
  见《七政四余天星择日高级班授课讲义》公开转载：
  <http://www.secmail360.cn/e/a-3748.html>；
- 十二宫五行与“恩用仇难”的宫度定局，见《儒门崇理折衷堪舆完孝录》：
  <https://zh.wikisource.org/wiki/%E5%84%92%E9%96%80%E5%B4%87%E7%90%86%E6%8A%98%E8%A1%B7%E5%A0%AA%E8%BC%BF%E5%AE%8C%E5%AD%9D%E9%8C%84>；
- “制难为用、党难为仇”的生克解释，见《神道大编象宗华天五星》：
  <https://www.shidianguji.com/mid-page/7555620483921297459>；
- 五曜四余与“余星随正曜”沿用 [ADR-0007](0007-helper-rows-and-inheritance.md)
  与 `docs/HELPERS.md` 的既有来源；
- 本仓库只按公开规则自行编码，不复制第三方的代码、数据表、字符串表
  或资源。

## 验证

- `qizheng.helper` 核对五行相生/相克的 25 组元素对、关系名称、五曜四余
  五行（日、月与无效值返回空值）、普通十宫五行（午、未返回空值）、
  十二宫全部恩用仇难位集合，以及集合中不含日、月；
- 核对每个宫支的 `helper_set(branch_ruler(宫支))` 中已有的恩、难集合
  是 `life_palace_wuxing_relations` 对应集合的子集，确认两套口径不冲突；
- 覆盖无效元素、星曜、宫支、关系枚举、空集合的 `mask`/`contains`/
  `empty` 行为，以及午宫太阳专表与未宫太阴专表；
- 本模块不接触星历或 `Chart` 排盘，不改变已有测试结果；三套构建零警告、
  CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过，本地 Markdown 链接
  无缺失，应用界面与截图未改动。
