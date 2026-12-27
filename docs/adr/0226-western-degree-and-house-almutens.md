# ADR-0226：西洋任意度数、中天与宫头宫神星

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `DegreeAlmuten`、`HouseAlmutenSet`、
  `almuten_of_degree`、`midheaven_almuten` 与 `house_almutens`；位于
  `qizheng::western` 核心库；不修改 `Chart`、星历、宫位/相位、盘种、
  应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、相关 ADR 的后续说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0167](0167-western-dignity-scores-almuten.md) 的必然尊贵
  评分与五处宫神星、[ADR-0163](0163-western-essential-dignities.md) 的
  古典尊贵、[ADR-0225](0225-western-dignity-totals.md) 的尊贵合计
- 决定：以新 API 给出任意黄经、中天（MC）与十二宫宫头的宫神星，
  复用内部 `score_degree` 的必然尊贵权重；不实现日主/时主加权、宫位
  加权或宫神星加重，既有五处 `almuten_figuris` 结果不变

## 背景

第三方功能缺口中的“尊贵评分与宫神星”已实现 Lilly 必然尊贵权重评分
`dignity_scores` 以及太阳、月亮、上升、福点、出生前朔望五处宫神星
`almuten_figuris`（ADR-0167）。公开 Lilly 定义中“某宫宫神星是宫头度数
上尊贵最多者”，而既有实现不提供任意黄经或宫头的宫神星，也没有单独的
中天宫神星。

公开资料还提到日主（day ruler）与时主（hour ruler）的额外权重；例如
[Moira Dignities Backend Standard](https://raw.githubusercontent.com/wiki/TheDaniel166/moira/DIGNITIES_BACKEND_STANDARD.md)
与 [moira/dignities.py](https://github.com/TheDaniel166/moira/blob/main/moira/dignities.py)
中的日主 +7、时主 +6 明确标注“not traced to a source”。本项目不采用这类
来源不明的权重，也不实现宫位加权、宫神星加重或偶然尊贵参与。

## 决定

1. 新增 `DegreeAlmuten`：保存归一后的 `longitude_deg`、用于三分的
   `day_chart`、`ZodiacPosition zodiac`、七古典行星分数 `scores`（按日、
   月、水、金、火、木、土）与 `almutens`（并列最高者，按 `ClassicalRuler`
   枚举序）。
2. `almuten_of_degree(chart, longitude_deg, options)`：
   - 校验 `DignityOptions`、黄经有限；要求 `Chart` 中有太阳且黄经、
     黄纬有限，地球定向与真黄赤交角有效、地点有效；
   - 用既有 `sun_above_horizon` 判昼夜（太阳几何高度大于 0° 为昼），
     与 `dignity_scores`、`classical_dignities` 的宗派判定一致；
   - 对归一化黄经调用内部 `score_degree`，得到与 `dignity_scores` 相同的
     庙 +5/旺 +4/三分 +3/界 +2/十度 +1、陷 -5/弱 -4 及游走标记；分数与
     `dignity_scores` 在同一黄经处一致；
   - 不要求其他行星、宫头、角度、速度、相位或缓存宫位，不调用星历、
     不修改 `Chart`。
3. `midheaven_almuten(chart, options)`：要求 `Chart::angles.midheaven_deg`
   有限，转调 `almuten_of_degree`；不读取第 10 宫宫头。整宫制等宫位制下
   第 10 宫宫头可以不同于中天，二者分别由本函数与 `house_almutens` 给出。
4. `house_almutens(chart, options)`：返回 `HouseAlmutenSet`，对
   `Chart::houses.cusp_longitudes_deg[0..11]` 逐一转调 `almuten_of_degree`；
   任一宫头非有限即返回错误；`day_chart` 取第一个结果；不重新判定落宫、
   不要求七曜完整或宫头有序，不调用星历、不修改 `Chart`。
5. 不包含：日主/时主加权、宫位加权、宫神星加重、偶然尊贵、互容加分、
   交点/固定恒星、宫神星其他历史变体或页面展示；不改变既有五处
   `almuten_figuris` 的位置、权重或结果。

## 验证

- 桩测试覆盖白羊 0° 昼/夜盘分数与宫神星、白羊 21° 太阳与火星并列、
  360° 与负黄经归一化、GAST 翻转昼夜、与 `dignity_scores` 及自定义
  尊贵选项交叉核对、修改其他行星/宫头/角度/缓存宫位不影响结果、
  十二宫宫头逐一与 `almuten_of_degree` 一致、中天取
  `angles.midheaven_deg` 而非第 10 宫宫头，以及非有限黄经/MC/宫头、
  缺太阳、非有限太阳坐标/GAST/黄赤交角、非法地点与非法选项等错误路径；
- 真实 DE440s 测试以本命盘核对 `almuten_of_degree` 分数与
  `dignity_scores`、中天宫神星与 `angles.midheaven_deg`、十二宫宫头
  与 `almuten_of_degree`，并核对并列者按枚举顺序；
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 来源

- Lilly 对“宫神星（Almuten）”及“某宫宫神星是宫头度数上尊贵最多者”的
  定义参考 [The Works of Beaumont Fletcher（La-Fiske / Google Books
  PDF）](https://books.google.com/books/download/The_Works_of_Beaumont_Fletcher.pdf?id=95hTAAAAcAAJ&output=pdf#51)
  与 [Almuten of a house 的公开摘录](https://books.google.com/books/download/The_Works_of_Beaumont_Fletcher.pdf?id=95hTAAAAcAAJ&output=pdf#51)；
- 五处宫神星与宫头宫神星的口径参考
  [Almuten figuris: five places and dignity points](https://www.sidusvita.com/almuten)；
- 日主/时主额外权重（日主 +7、时主 +6）见
  [Moira Dignities Backend Standard](https://raw.githubusercontent.com/wiki/TheDaniel166/moira/DIGNITIES_BACKEND_STANDARD.md)
  与 [moira/dignities.py](https://github.com/TheDaniel166/moira/blob/main/moira/dignities.py)，
  其标注为无法追溯来源，故本项目不实现；
- 本仓库按公开定义与自身 `Chart` 数据独立设计类型、边界与验证，不复制
  其代码、数据表、字符串表或软件资源；不包含上述未实现项目、
  `Chart`/界面/LAP 接入或其他作者的差异表。
