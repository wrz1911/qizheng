# ADR-0221：西洋宗派半球（halb）与 hayz

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `PlanetaryGender`、`PlanetaryHayz`、
  `HayzSet` 与 `planetary_hayz`；共享的太阳几何高度逻辑抽为
  `geometric_altitude_deg`；位于 `qizheng::western` 核心库；不修改
  `Chart`、星历、宫位/相位、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0219](0219-western-planetary-joys-and-sect.md) 的昼夜宗派，
  以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) P1 第 9 项“古典尊贵与
  判断”中尚未补齐的“其他古典参数”
- 决定：采用 al-Biruni 常见口径的 halb（按本命昼夜决定的行星半球）与
  hayz（halb 加行星自身性别与星座性别一致），水星为共用中性口径，
  不判 halb/hayz

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的古典尊贵与判断条目仍列
“其他古典参数（oriental/occidental、Lilly 容许度月空亡变体、hayz 等）”。
上一轮已加入昼夜宗派（`planetary_sects`），但宗派半球（halb）与 hayz
仍无独立 API。公开资料对这两项概念有以下常见口径：

- **halb（ḥalb，“一半”）**：行星位于与其宗派相合的半球。al-Biruni 的
  规则被 Frawley 与后世手册转述为：昼生行星在昼盘位于地平线上、夜盘
  位于地平线下（与太阳同侧）；夜生行星在昼盘位于地平线下、夜盘位于
  地平线上（与太阳异侧）。
- **hayz（ḥayyiz，“自己的领域”）**：在 halb 基础上，行星还位于与自身
  性别一致的星座。阳性星座为白羊、双子、狮子、天秤、射手、水瓶
  （火/风、奇数），阴性星座为金牛、巨蟹、处女、天蝎、摩羯、双鱼
  （土/水、偶数）；太阳、火星、木星、土星为阳性行星，月亮、金星为
  阴性行星，水星为中性/共。
- 存在差异口径：有的现代摘要把“星座性别”按行星宗派（昼生→阳、夜生→
  阴）而非行星自身性别处理（这会把夜生但阳性的火星判为需要阴星座）；
  有的口径另加“星盘宗派须与行星宗派一致”的第三项测试；还有的按水星
  晨昏星（oriental/occidental）补判其有效宗派。

本轮固定第一组口径（al-Biruni/Frawley 的 halb 半球规则 + 行星自身
性别），不并入其他差异口径，以保持可单测且可追溯。

## 决定

1. 新增 `PlanetaryGender`（`Masculine`/`Feminine`/`Neutral`）与
   `PlanetaryHayz`：保存 `ruler`、`membership`、`gender`、归一到
   [0, 360) 黄经后的 `sign`、`altitude_deg`、`above_horizon`、`halb`
   与 `hayz`；`HayzSet` 保存 `sect`（沿用 `ChartSect`）与 `bodies`
   （按日、月、水、金、火、木、土排列）。
2. 新增 `planetary_hayz(chart)`：
   - 昼夜沿用太阳几何高度（`> 0°` 为昼生）；
   - 由视黄经/视黄纬、真黄赤交角、地方视恒星时与地理纬度求每曜球面
     几何高度（`atan2`/高度公式，不修正折射）；高度恰为 0° 时视为地平
     线下；
   - 昼生行星在昼盘要求高度 > 0°、夜盘要求高度 < 0°；夜生行星相反；
     满足为 `halb=true`；
   - `hayz` 在 `halb` 基础上要求星座性别与行星自身性别一致：太阳、火星、
     木星、土星需阳星座，月亮、金星需阴星座；
   - 水星 `membership=Common`、`gender=Neutral`，`halb=false`、
     `hayz=false`；不按晨昏星阶段补判；
   - 需要七曜位置齐全、各曜黄经与黄纬有限、太阳坐标有限、地球定向与
     真黄赤交角有效、地点有效；不读取宫头、角度、速度或相位，不调用
     星历、不修改 `Chart`；
   - 不并入“星盘宗派须与行星宗派一致”的变体、按行星宗派取星座性别的
     差异口径、解释文本、页面或 LAP。
3. 把原先 `sun_above_horizon` 内的赤道/高度几何抽为共享
   `geometric_altitude_deg(chart, longitude_deg, latitude_deg)`；
   `sun_above_horizon` 改为对其返回值 `> 0` 的判断，既有昼夜/福点/宗派
   结果不变。新的 `planetary_hayz` 复用同一几何口径。

## 验证

- 桩测试：
  - 以太阳 0°、赤道、`GAST=0°` 构造昼盘，太阳 180° 构造夜盘；核对
    七曜顺序、宗派归属、行星自身性别、星座、地平线上下与 halb/hayz；
    覆盖 halb 真/假与 hayz 真/假各组合；补月亮/火星同在阳性星座的
    对照，固定“行星自身性别”口径；
  - 将行星高度与 `local_space_lines` 的结果交叉核对；改变 `GAST`
    验证高度/昼夜会变化；
  - 修改角度、宫头、速度、缓存宫位或非古典外行星不改变结果；错误
    路径覆盖缺太阳/卫星、非有限太阳/行星坐标、非有限 `GAST`、非法
    黄赤交角与地点；
  - 真实 DE440s：用 `local_space_lines` 的高度与独立几何计算逐颗核对
    halb/hayz，并与 `planetary_sects` 的宗派交叉核对。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- 古典尊贵与判断的“其他古典参数”新增宗派半球与 hayz 独立领域 API；
  该项仍为“部分”，因为 oriental/occidental、偶然尊贵总分、宫位/日主/
  时主、Lilly 容许度月空亡变体与页面/LAP 尚未实现；
- 25 域总体计数保持**完整 8、部分 17、缺 0**；既有 `planetary_sects`、
  喜乐、尊贵、评分与相位 API 不受影响；
- 采用单一公开口径；其他 halb/hayz 差异规则（行星宗派取星座性别、
  星盘宗派一致第三测试、水星按晨昏星补判）若需要应另加显式选项或
  新 API，不混入默认结果。

## 来源与边界

- halb/hayz 的半球规则与 al-Biruni/Frawley 转述参考
  [Canopy: Sect in Astrology](https://canopyastro.com/sect-in-astrology.html)
  与 [Skyscript: Halb and Hayz](https://www.skyscript.co.uk/forums/viewtopic.php?p=9285)；
- “行星自身性别与星座性别匹配、火星为阳性但属夜生”参考
  [Augurine: Hayz & Halb Calculator](https://www.augurine.com/tools/hayz-calculator)；
- al-Biruni 第 496 节口径中水星为中性、不虚构 hayz 判定的实现说明参考
  [moira/dignities.py](https://github.com/TheDaniel166/moira/blob/main/moira/dignities.py)；
- 中世纪三种宗派形式与 hayz 的历史概述参考
  [Astrology of sect — Wikipedia](https://en.wikipedia.org/wiki/Astrology_of_sect)；
- 本仓库按公开规则与自身 `Chart` 几何自行设计 API、判定与验证，不复制
  其代码、数据表、字符串表或软件资源；不包含 oriental/occidental、
  水星晨昏星、行星宗派取星座性别等差异口径，也不接入 `Chart`、相位、
  盘种、界面或 LAP。

## 后续

- 行星黄经相位（oriental/occidental，含水星晨昏星状态）已由
  [ADR-0222](0222-western-planetary-phases.md) 追加为独立领域 API；
  不改变本 ADR 的水星中性口径，`planetary_sects` 与 `planetary_hayz`
  的结果不变；行星宗派取星座性别等差异口径仍未实现。
