# ADR-0219：西洋古典喜乐宫与昼夜宗派

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `ChartSect`、`SectMembership`、
  `SectStatus`、`PlanetarySect`、`SectSet`、`chart_sect_name`、
  `sect_membership_name`、`sect_status_name`、`planetary_sects`，
  以及 `PlanetaryJoy`、`PlanetaryJoySet`、`planetary_joy_house` 与
  `planetary_joys`；位于 `qizheng::western` 核心库；不修改 `Chart`、
  星历、宫位/相位、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[第三方功能缺口对照](../THIRD-PARTY-GAP.md) P1 第 9 项
  “古典尊贵与判断”中尚未补齐的“其他古典参数”
- 决定：喜乐宫采用常见传统表（日 9、月 3、水 1、金 5、火 6、木 11、
  土 12）并按本命宫头重算实际落宫；宗派按太阳几何高度判昼夜，七曜
  给出入宗/出宗/共的状态；水星固定为共，不按 oriental/occidental
  或 hayz 细分

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的古典尊贵与判断条目已
覆盖庙旺、三分/界/十度、评分与宫神星、接纳、定位星链、传递/收集、
夹宫、光线围攻、特殊度数、太阳附近状态与月空亡，但传统喜乐宫与
昼夜宗派仍是空白。这两项概念在公开传统资料中较常见：

- **行星喜乐（Joy）**：每颗可见行星在一个宫位中特别自在：太阳第 9、
  月亮第 3、水星第 1、金星第 5、火星第 6、木星第 11、土星第 12。
  喜乐是宫位关联，不是额外算分；不同传统存在差异表（例如把水星
  同时列在第 3、火星同时列在第 9 的版本），本仓库取最常见的表并在
  本 ADR 中固定。
- **昼夜宗派（Sect）**：太阳、木星、土星为昼生行星，月亮、金星、
  火星为夜生行星，水星为共有。昼生盘中的昼生行星、夜生盘中的夜生
  行星为入宗；反之为出宗；水星是共有的，不强制入宗/出宗。

本仓库不把喜乐、宗派直接并入尊贵评分；它们在公开讨论中常作为
独立状态与偶然尊贵的一部分出现，但各作者的加权方式不同。本轮先
提供可独立验证的领域状态，不改既有评分 API。

## 决定

1. 喜乐宫：
   - 新增 `PlanetaryJoy`：保存 `ClassicalRuler`、`joy_house`、
     `actual_house` 与 `in_joy`；
   - 新增 `PlanetaryJoySet`：`bodies` 按太阳、月亮、水星、金星、
     火星、木星、土星排列；
   - 新增 `planetary_joy_house(ClassicalRuler)`：返回九宫表，未知
     枚举或非古典行星返回 0；
   - 新增 `planetary_joys(chart)`：要求七古典行星齐全且黄经有限，
     `Chart::houses` 有限且覆盖七曜；实际宫位用
     `house_of_longitude(chart.houses, longitude)` 重新判定，不直接
     信任 `BodyPosition::house`。不读取速度、黄纬、角度、地点、
     地球定向或相位，不调用星历、不修改 `Chart`。外行星、交点与
     虚点不参与。
2. 昼夜宗派：
   - 新增 `ChartSect`（`Day`/`Night`）、`SectMembership`
     （`Diurnal`/`Nocturnal`/`Common`）、`SectStatus`
     （`InSect`/`OutOfSect`/`Common`）、`PlanetarySect` 与
     `SectSet`；
   - `planetary_sects(chart)` 沿用 `part_of_fortune` 的太阳几何高度
     判定（太阳高度 `> 0°` 为昼生）；日、木、土为昼生，月、金、火
     为夜生，水星为共；同宗派为入宗，异宗派为出宗，水星始终为共；
   - 需要太阳黄经/黄纬有限、地球定向与真黄赤交角有效、地点有效；
     不要求宫头、角度、其他行星、速度或相位，不调用星历、不修改
     `Chart`；
   - `chart_sect_name` 返回“昼”“夜”；`sect_membership_name` 返回
     “昼生”“夜生”“共”；`sect_status_name` 返回“入宗”“出宗”“共”；
     未知枚举为空。
3. 不包含：其他喜乐表变体、喜乐加权评分、偶然尊贵总分、宫位/日主/
   时主、hayz、oriental/occidental 细化水星宗派、宗派吉凶星
   （sect benefic/malefic）、交点/虚点参与、解释文本、盘面或 LAP。
   既有尊贵、评分、宫神星、接纳、太阳附近状态、月空亡与其他领域 API
   不变。

## 验证

- 桩测试：
  - 核对九宫表与未知枚举返回 0；
  - 用等宫宫头（0°/30°/…/330°）把七曜分别放在其喜乐宫中心，核对
    七曜顺序、`joy_house`、`actual_house` 与 `in_joy`；
  - 把七曜移到第二宫，核对全部不喜乐；太阳在第 9 宫头 240° 时仍为
    9 宫/喜乐，270° 时为 10 宫/不喜乐；
  - 修改 GMST、地点、角度、速度与 `BodyPosition::house` 不改变结果；
    缺太阳/土星、非有限黄经、宫头不覆盖或非有限时返回错误；
  - 用太阳在 0°、赤道、`GAST=0°` 构造昼盘，核对七曜宗派归属/状态与
    顺序；太阳改到 180° 构造夜盘，核对相反状态；水星始终为共；
  - 名字表与非法枚举、缺太阳、非有限太阳黄经/黄纬、非有限 GAST、
    非法黄赤交角与非法地点错误路径；修改角度/宫头/其他行星/速度
    不影响宗派。
- 真实 DE440s：
  - 用 `house_of_longitude` 独立重算七古典行星的实际宫位，核对
    `planetary_joys` 的宫号与喜乐标志；
  - 用 `classical_dignities` 的昼夜标志交叉核对
    `planetary_sects` 的宗派，并逐行核对宗派归属与入宗/出宗/共。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面。本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- “古典尊贵与判断”的“其他古典参数”新增喜乐宫与昼夜宗派两个独立
  领域 API；该项仍为“部分”，因为 oriental/occidental、偶然尊贵总分、
  宫位/日主/时主、hayz 与页面/LAP 尚未实现；
- 25 域总体计数保持**完整 8、部分 17、缺 0**；既有尊贵评分、宫神星、
  接纳、太阳附近状态、月空亡与其他领域 API 不受影响；
- 喜乐表只取常见版本；其他传统差异表属于显式扩展，不在默认结果中
  混用。

## 来源与边界

- 行星喜乐表、昼夜宗派归属与“水星共有”说明参考
  [A Practical Guide to Hellenistic Astrology](https://archive.org/stream/162899360praticalguidetohellenisticastrology/162899360-Pratical-Guide-to-Hellenistic-Astrology_djvu.txt)
  与 [行星 (占星術) — 维基百科](https://zh.wikipedia.org/wiki/行星_(占星術))；
  本仓库只取最常见喜乐表，其他差异表不混入默认结果；
- 本仓库按公开传统概念与自身 `Chart` 数据自行设计状态结构、宫头判定
  与错误边界，不复制其代码、数据表、字符串表或软件资源；偶然尊贵
  加权、hayz、oriental/occidental 与页面/LAP 不在本轮范围内。

## 后续

- 宗派半球（halb）与 hayz 已由
  [ADR-0221](0221-western-halb-hayz.md) 追加为独立领域 API（水星中性
  口径）；行星黄经相位（oriental/occidental）已由
  [ADR-0222](0222-western-planetary-phases.md) 追加为独立领域 API；
  偶然尊贵加权与页面/LAP 仍未实现。
