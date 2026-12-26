# ADR-0197：七政升殿（殿）状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`DignityState` 末尾追加 `Dian`，
  `kDignityStateCount` 为 7；新增带 `Mansion` 的
  `dignity_set(body, palace, mansion)` 重载，按“宿度主等于本星”判定
  升殿；不修改两参数 `dignity_set(body, palace)` 的六状态行为、
  `Chart`、应用界面、LAP 或截图
- 范围：`include/qizheng/dignity_types.hpp`、
  `include/qizheng/dignity.hpp`、`src/dignity.cpp`、`src/goodstar_dignity.inc`、
  `tools/generate_goodstar_dignity.py`、`tests/dignity_test.cpp`、
  `docs/DIGNITY.md`、`docs/CHART.md`、`docs/THIRD-PARTY-GAP.md`、
  `README.md`、`AGENTS.md`；不新增星历、数据文件或依赖
- 承接：[ADR-0006](0006-dignity-multiple-states.md) 的六状态宫支表、
  [ADR-0067](0067-qizheng-mansion-ruler-labels.md) 的度主映射、
  [ADR-0120](0120-qizheng-star-patterns-house-lords-dignity.md) 的星格
  升殿判定，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 4 节
  第 8 块
- 决定：在既有六状态之外增加独立的宿度“殿”状态；宫支表、Chart 与
  界面输出保持不变

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 4 节第 8 块
“庙旺喜乐怒”原为部分：GoodStar `dignity.json` 只提供垣、庙、旺、乐、
喜、怒六种按宫支查询的状态，没有独立的“殿”；备注也说明表与第三方
不同。

公开七政规则把入垣与升殿分开：

- 入垣只要求星曜到本宫；
- 升殿要求星曜落在本星的度下；例如“子宫太阴在危度为升殿，在虚、女度
  即非升殿”。

本仓库的 `mansion_ruler` 已给出二十八宿的宿度主（角木、亢金、房日、
心月等），星格参数化条目“星殿垣”也已经按“星所在宿的度主等于该星”
判断升殿（[ADR-0120](0120-qizheng-star-patterns-house-lords-dignity.md)）。
因此可把该规则提升为独立的领域状态，而不改变 GoodStar 六状态表。

## 决定

1. `DignityState` 在“怒”之后追加 `Dian`（殿），
   `kDignityStateCount = 7`；顺序为垣、庙、旺、乐、喜、怒、殿。
   前六种仍是 GoodStar 宫支表状态，殿是独立的宿度状态。
2. 保留两参数 `dignity_set(body, palace)`：只返回六种宫支表状态，
   行为与既有实现完全一致，不隐含宿度判断。
3. 新增三参数 `dignity_set(body, palace, mansion)`：
   - 先调用两参数重载取得六种宫支状态；
   - 若 `mansion_ruler(mansion) == body`，再置 `DignityState::Dian`；
   - 四余没有宿度主，不会升殿；日、月分别在房、虚、昴、星与
     心、危、毕、张宿升殿；
   - 无效星曜、宫支或宿返回错误。
4. 不设状态优先级或权重，殿可与宫支表状态并存；例如日在午宫星宿为
   垣、乐、殿，月在子宫危宿只升殿。
5. GoodStar 派生表仍来自 `dignity.json` 的六行；生成器把表维度固定为
   `[6]`，与七状态枚举解耦，避免为殿伪造第七行数据。
6. `Chart::bodies[].dignities` 和 `build_chart` 继续使用两参数重载，
   因此现有庙旺列、截图和 LAP 不变；本轮不把殿接入 `Chart`、应用庙旺
   列或 LAP。
7. 不实现失殿/失躔的独立领域状态、殿的轻重、强弱、加权、其他古籍
   异说或应用显示。

## 依据

- 入垣与升殿的区分、以及太阴在危宿升殿的算例，见《新刊理气详辩纂要
  三台便览通书正宗》：
  <https://www.shidianguji.com/mid-page/7555622386302943283>；
- 本仓库既有升殿判定与“宿度主等于本星”规则，见
  [ADR-0120](0120-qizheng-star-patterns-house-lords-dignity.md) 与
  `docs/DIGNITY.md`；
- 二十八宿度主沿用 [ADR-0067](0067-qizheng-mansion-ruler-labels.md)；
- GoodStar 六状态宫支表仍按 [ADR-0006](0006-dignity-multiple-states.md)
  与 `docs/GOODSTAR-DATA.md` 的许可链使用；本 ADR 不修改其数据；
- 本库只按公开规则自行编码，不复制第三方的代码、数据表、字符串表
  或资源。

## 验证

- `qizheng.dignity` 继续核对六种宫支表状态、多状态重叠、空集与非法枚举；
- 新增殿的名称检查，以及“11 曜 × 12 宫 × 28 宿”全量组合：三参数结果
  必须等于两参数结果再按宿度主是否等于本星加殿；
- 公开算例：太阴在子宫危宿升殿、虚/女宿不升殿；日在午宫星宿为
  垣、乐、殿，角宿不升殿；罗睺在午宫星宿不升殿；
- `qizheng.chart`、`qizheng.chart_jpl` 与现有应用/LAP 不改变；
  三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
  本地 Markdown 链接无缺失，应用界面与截图未改动。
