# ADR-0052：七政四余星格首批明确规则与数据导入

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：GoodStar `styles.json` 固定提交原文件已导入；
  `StarPatternMatch` 与 `star_patterns(chart)` 已实现首批 38 条明确规则；
  `qizheng.chart` 测试覆盖中立命盘、逐条正例、顺序与反例；
  其余条目尚未实现；应用界面后由 ADR-0053 接入。2026-12-26 由
  ADR-0074 扩充至 52 条（第二批 14 条）。
- 范围：星格数据导入、38 条可由当前 `Chart` 直接判定的规则与领域 API；
  不改 `Chart` 构建、命盘字段、应用页面、输入面板或 LAP
- 承接：[ADR-0001](0001-license-ephemeris-data.md)、
  [ADR-0006](0006-dignity-multiple-states.md)、
  [ADR-0010](0010-shensha-tables-and-rules.md)
- 说明：GoodStar `styles.json` 是带古籍出处的参考条目集，不是机读规则；
  首批只实现定义明确且不需要新增输入或解释性判断的 38 条，不把未实现
  条目当成已支持。

## 背景

目标中的七政四余回补清单包含“星格”。原 `docs/GOODSTAR-DATA.md` 与
README 把星格列为尚未导入的 GoodStar 数据。GoodStar `qizheng-data`
的 `data/styles.json`（固定提交 `cca4d5b...`，v1.0.0）包含 144 个命名
星格与 7 组按宫/星/神煞名组合的条目；每个条目只有名称、古籍 `sources`
与少量 `otherReadings`，没有结构化的条件或权重。其文本中除明确提到
星曜宫支、宿度或人事宫者外，还大量需要生月、昼夜、命/身度、神煞、
相位、用神、庙旺强弱等额外条件。

项目此前已实现的 `Chart` 含十一曜宫支/宿度/人事宫、命宫/命度、身宫/
身度与大限起岁，但不含时令、昼夜或神煞组合状态。直接为全部 144 条
编写判定会引入未经验证的解释；因此本轮先导入完整原文件，并把可由
现有字段唯一判定的 38 条编码为规则，其余保留为后续工作。

## 决定

1. 数据：
   - 将固定提交 `cca4d5b4c23e5298b96c6f4dbe46bf5dfd566bf3` 的
     `data/styles.json` 逐字节复制为
     `third_party/goodstar/styles.json`；SHA-256
     `b67ed8b1e7b6bab310fd35fa5e7dcd5625f76cbe837a473de25b0ebd09271fca`；
   - 保留 144 个命名星格、7 组参数化条目及 `sources`/`otherReadings`
     原文；不复制 Moira GPL 资源，不改变 GoodStar 内容；CC BY 4.0
     署名见 `NOTICE.md`、`third_party/goodstar/README.md` 与
     `docs/GOODSTAR-DATA.md`；
   - 不生成 C++ 全量字符串表；原文件供后续规则扩展与查阅。
2. 领域 API：
   - 新增 `include/qizheng/star_pattern.hpp` 与 `src/star_pattern.cpp`，
     并加入 `Qizheng::Core`；
   - `StarPatternMatch{name, rule}`：名称为 GoodStar 标准名，规则为当前
     实现的条件摘要；
   - `std::vector<StarPatternMatch> star_patterns(const Chart& chart)`
     按固定规则表顺序返回命中条目；不依赖 provider，不修改 `Chart`；
   - 结果不合并重复条件（不同名称可同时命中），不判断吉凶或强度。
3. 首批规则（38 条）：
   - 宫支/人事宫类 32 条：七政入垣、四余独步、土在木宫、土好宝瓶、
     土居水地、土日合照、土荧相会、太白居垣、岁星居垣、日居日位、
     日居月位、日月居垣、日陷奴宫、月到日宫、木入土室、木入金乡、
     木孛符印、木罗会合、水临双女、水乘火位、水居土室、水清宝瓶、
     火到金乡、火土会牛、火居水地、火旺南离、荧惑居垣、辰星居垣、
     金乘火位、金在木宫、金骑人马、镇星居垣。其中四余独步核对
     炁孛罗计四宫互异；日陷奴宫取 `House::Servants`；金骑人马取
     `life.palace == 寅`；
   - 宿度类 6 条：日到日躔、日月升殿、日躔月度、月入月垣、月升月殿、
     月躔日宿；**日月升殿**按同组原文 #48/#64 取“日度=星虚房昴、
     月度=张危毕心”；
   - 多星同宫条目（土日合照、土荧相会、火土会牛、木孛符印、木罗会合）
     已包含在宫支类 32 条内；与其它条件重叠时不去重合并；
   - 规则与古原文对应见 [docs/STAR_PATTERNS.md](../STAR_PATTERNS.md)；
     若正文要求命宫、月度等，已按表格注明取义；未在表中列出的条目不在
     本批范围。
4. 边界：
   - 不判断生月、昼夜、命/身度、神煞、相位、用神、庙旺加权、吉凶等级；
   - 不实现 7 组参数化条目（如“日月拱某宫”“命入某宫”）和其余 106 个
     条目；这些需要先为对应原典建立明确输入/规则；
   - 不新增应用页面、星格面板或 LAP 对象；应用当前不显示星格；
   - `Chart` 构建仍不自动计算星格；调用方显式调用 `star_patterns`。
5. 测试（在现有 `qizheng.chart` 中）：
   - 构造避开全部首批条件的中立命盘，要求返回空；
   - 为 38 条规则逐一建立最小条件命盘，要求命中对应名称、所有结果名称
     属于规则表、顺序严格递增且规则文本非空；
   - 反例：只设置太阳入午等单星条件不命中“七政入垣”；四余共宫不命中
     “四余独步”。

## 后果

- 仓库现在保留完整星格数据，并可直接调用首批 38 条规则；其余 106 条与
  7 组参数化条目的实现边界清晰，避免“导入数据即视为全部支持”。
- 领域仍不依赖外部文件读取；规则是类型化 C++ 条件，符合项目惯例。
- 本 ADR 不改变应用界面；星格结果后由 ADR-0053 接入七政整页摘要。
  README、GOODSTAR-DATA、NOTICE、AGENTS 与新增 STAR_PATTERNS 文档同步
  更新。

## 参考

- [STAR_PATTERNS.md](../STAR_PATTERNS.md)、
  [GOODSTAR-DATA.md](../GOODSTAR-DATA.md)、
  [README.md](../../README.md)、[NOTICE.md](../../NOTICE.md)、
  [AGENTS.md](../../AGENTS.md)；
- [third_party/goodstar/styles.json](../../third_party/goodstar/styles.json)、
  [star_pattern.hpp](../../include/qizheng/star_pattern.hpp)、
  [star_pattern.cpp](../../src/star_pattern.cpp)、
  [chart_test.cpp](../../tests/chart_test.cpp)；
- [ADR-0001](0001-license-ephemeris-data.md)。
