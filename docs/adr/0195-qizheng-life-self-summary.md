# ADR-0195：七政命身宫度与主星摘要

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：新增 `BranchYinYang`、`branch_yin_yang`、
  `branch_yin_yang_name`、`PalaceDegree`、`LifeSelfSummary` 与
  `life_self_summary`；实现在 `qizheng::Core`；不修改 `Chart` 布局、
  排盘、星格、既有宫主/度主表、恩难表、应用界面、LAP 或截图
- 范围：`include/qizheng/life.hpp`、`include/qizheng/chart.hpp`、
  `src/life.cpp`、`src/chart.cpp`、`src/limit.cpp`、`tests/chart_test.cpp`、
  `tests/chart_jpl_test.cpp`、`docs/LIFE.md`、`docs/CHART.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`
- 承接：[ADR-0005](0005-self-palace-and-degree.md) 的命宫/身宫与
  命度/身度、[ADR-0058](0058-branch-rulers-and-ring-labels.md) 的宫主、
  [ADR-0067](0067-qizheng-mansion-ruler-labels.md) 的度主、
  [ADR-0145](0145-qizheng-fly-limit.md) 的宫支阴阳，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 4 节第 6、7 块
- 决定：新增独立的命身摘要，只读取已排好的 `Chart`；命主/身主打宫主，
  另给度主与宫支阴阳；不改变命度/身度坐标、身宫取法或恩难表

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 4 节把七政 12 块中的
第 6 块“命/身度、宿度、宫度”和第 7 块“命主/身主/阴阳”列为部分：

- 命度、身度与宿度已有 `LifePoint`/`SelfPoint`；
- 宫主、度主已有 `branch_ruler`/`mansion_ruler`，命主/身主也只在
  `star_patterns` 内作为参数化星格的取法；
- 没有同时给出命宫/身宫的宫支、宫度、宫主、度主与阴阳的独立输出。

公开古籍的通常口径是：

- “宫之所属是宫主也，宿之所属即度主也”；命宫有命宫之主与命度之主，
  身宫有身宫之主与身度之主；
- “凡太阳所到宫度是命，太阴所到宫度是身”，即命/身由宫位与度共同
  表示；
- 宫支阴阳按奇偶：子、寅、辰、午、申、戌为阳宫，丑、卯、巳、未、
  酉、亥为阴宫；本仓库的洞微飞限已使用这一口径。

本仓库已有上述数据与查表，可在不引入新星历、不添加数据表的前提下汇总。

## 决定

1. 在 `qizheng/life.hpp` 新增：
   - `BranchYinYang { Yin, Yang }`；
   - `branch_yin_yang(branch)`：有效宫支返回奇偶阴阳，无效宫支返回空值；
     `子`、`寅`、`辰`、`午`、`申`、`戌` 为阳，其余六支为阴；
   - `branch_yin_yang_name(...)`：返回“阴”或“阳”，无效枚举返回空串。
     “阴阳”仅指宫支本身，不从年干、昼夜或命主星性质另推，也不实现
     “阳男阴女”顺逆。洞微飞限的阴阳判断也改用该 helper，输出不变。
2. 在 `qizheng/chart.hpp` 新增：
   - `PalaceDegree{palace, yin_yang, palace_ruler, position,
     degree_ruler}`：宫支、宫支阴阳、宫主、宿度与度主；
   - `LifeSelfSummary{life, self}`：命宫与身宫各一个 `PalaceDegree`；
   - `life_self_summary(const Chart&)`：只读 `chart.life` 与
     `chart.self`，不调用 provider、不重算星盘、不修改 `Chart`。
3. 命主/身主取宫支主星（`palace_ruler`），与本仓库星格中命主/身主的
   既有取法一致；宿度主星另存为 `degree_ruler`，不把“度主”混入
   `palace_ruler`。
4. 坐标与取法保持现状：命度取 `LifePoint::position`（量天尺），身度取
   `SelfPoint::position`（太阴的授时历黄道宿度）；`self.palace` 仍按
   `SelfPalaceModel` 求出。本函数不改变两种身宫取法的结果，也不新增
   另一套宫内数字度数；“宫度”以宫支与命/身度的宿、入宿度共同表示。
5. 对命宫/身宫的宫支、宿、入宿度（360 度制）与古度做有效性检查：
   宫支与宿必须在枚举范围内，入宿度须有限且在 `[0, 360)`，古度须有限
   且非负；查表缺少宫主或度主时返回错误。错误统一带
   `life self summary` 上下文。
6. 本轮不实现五行生克制化、独立“殿”状态、现代 360° 宿制、其他身宫
   取法、恩难自动推导或新的盘种结构；也不改应用界面、LAP、截图或
   既有命宫/命度/宫主/度主 API。

## 依据

- 《张果星宗》“宫度主论”“身度主论”，见《古今图书集成·博物汇编·
  艺术典》卷五百七十六：
  <https://zh.wikisource.org/wiki/欽定古今圖書集成/博物彙編/藝術典/第576卷>；
  其中称“宫之所属是宫主也，宿之所属即度主也”，并称“以月离之度为
  身度主”。
- “凡太阳所到宫度是命，太阴所到宫度是身”，见《儒门崇理折衷堪舆
  完孝录》：
  <https://zh.wikisource.org/wiki/儒門崇理折衷堪輿完孝錄>。
- 洞微飞限的阳宫/阴宫用法见 [ADR-0145](0145-qizheng-fly-limit.md) 与
  《星学大成·洞微飞限歌》；十二支阴阳的明确表述另参考
  [《七政四余天星择日》讲义](https://wenku.baidu.com/view/58738128cf1755270722192e453610661ed95ae8.html)。
  本仓库只按公开规则自行编码，不复制第三方的代码、数据表、字符串表
  或资源。
- 宫主与度主查表沿用 [ADR-0058](0058-branch-rulers-and-ring-labels.md)、
  [ADR-0067](0067-qizheng-mansion-ruler-labels.md)；命宫/身宫的求法与
  命度/身度坐标沿用 [ADR-0005](0005-self-palace-and-degree.md)。
  恩难表与五行生克的关系保持 [ADR-0007](0007-helper-rows-and-inheritance.md)
  的决定，本 ADR 不把二者互推。

## 验证

- `qizheng.chart` 使用测试用 provider，核对：
  - 十二宫支的阴阳值与名称，以及无效宫支/枚举的空值；
  - `life_self_summary` 的命宫/身宫宫支、宫支阴阳、宫主、命度/身度
    的宿与入宿度、度主均与既有 `branch_ruler`/`mansion_ruler`、
    `Chart` 字段一致；
  - “生时逆酉”身宫取法下，摘要的 `self.palace` 与 `self.position`
    分别跟随该取法的身宫与太阴宿度；
  - 非法宫支、非法宿、非有限或越界入宿度、负/非有限古度均返回带
    `life self summary` 的错误。
- `qizheng.chart_jpl` 使用本机 DE440s，在 JD 2461000.5 的排盘上核对
  摘要与真实命宫/身宫、命度/身度及查表主星一致。
- `qizheng.limit` 的既有飞限用例继续通过，确认共用阴阳 helper 未改变
  阳宫/阴宫三合顺序。
- 改动为纯领域读操作，不改变排盘结果；三套构建、CTest、全部 29 条
  LAP 与文档链接检查按本仓库流程复核。
