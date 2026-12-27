# ADR-0233：西洋 al-Biruni 围合（Al-Biruni Besiegement）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `AlBiruniBesiegementKind`、
  `AlBiruniBesiegementPair`、`AlBiruniBesiegement`、
  `AlBiruniBesiegementOptions` 与 `al_biruni_besiegements`；位于
  `qizheng::western` 核心库；不修改 `besiegements`、
  `benefic_besiegements`、`ray_besiegements`、`Chart`、星历、盘种、
  应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、相关 ADR 的后续说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0187](0187-western-besiegement.md) 的身体夹宫、
  [ADR-0191](0191-western-ray-besiegement.md) 的 Sahl 光线围攻、
  [ADR-0230](0230-western-benefic-besiegement.md) 的吉星围合
- 决定：按 al-Biruni《占星学入门》§500 的公开转述，实现星座层面的
  身体围困（同星座居中与前后相邻星座），夹持星对由调用方显式选择
  凶星或吉星；不评分、不并入偶然尊贵、不改变既有围困 API

## 背景

本项目已实现三种围攻口径，都以黄经距离或当前相位为基础：

- [ADR-0187](0187-western-besiegement.md)：火星、土星身体夹宫，目标
  位于两凶星之间的黄经区段，两侧间距各不超过默认 12°；
- [ADR-0230](0230-western-benefic-besiegement.md)：金星、木星吉星
  围合，几何与默认 12° 容差相同；
- [ADR-0191](0191-western-ray-besiegement.md)：Sahl 光线围攻，目标
  从一颗凶星以合/刑/冲分离并向另一颗入相。

公开的 al-Biruni 口径描述星座层面的围困：一颗行星位于某星座，另外
两颗行星分别在它前一个与后一个星座（例如目标在 sign 1，夹持星在
sign 2 与 sign 12）；或三颗行星在同一星座时，黄经居中的那颗被称为
身体围困。该口径不依赖黄经距离容差（相邻星座的两侧间距可接近 60°），
也不能由现有的 12° 距离判断覆盖；同星座居中在 12° 内没有要求，在
12° 外也不应排除。公开转述还区分两颗凶星之间（效果凶）与两颗吉星
之间（效果好）。

本轮只实现这两个“身体围困”形态；al-Biruni 的六合/刑光线围困、
Porphyry 的两侧 7° 距离、救应/解除与其他历史分支仍不实现。

## 决定

1. 新增 `AlBiruniBesiegementKind`：
   - `SameSign`：三颗行星在同一星座，目标黄经严格位于两颗夹持星之间；
   - `NeighbouringSigns`：目标位于某星座，两颗夹持星分别位于它的
     前一个与后一个星座（可互换）。
2. 新增 `AlBiruniBesiegementPair`：`Malefics`（火星、土星，默认）与
   `Benefics`（金星、木星）；由 `AlBiruniBesiegementOptions::pair`
   显式选择。
3. 新增 `AlBiruniBesiegement`：
   - `target`：被围困的古典行星（夹持星之外的五颗）；
   - `behind`/`ahead`：沿黄经倒退/前进一侧的夹持星；
   - `kind`：同星座或相邻星座；
   - `behind_gap_deg` 为 `(target − behind) mod 360`，
     `ahead_gap_deg` 为 `(ahead − target) mod 360`。
4. 新增 `al_biruni_besiegements(chart, options)`：
   - `SameSign` 要求目标与两颗夹持星在同一星座，且目标黄经严格位于
     两者之间；目标与某夹持星同经（差为 0）时不报告；
   - `NeighbouringSigns` 要求目标星座为 `S`，两颗夹持星分别位于
     `(S − 1) mod 12` 与 `(S + 1) mod 12` 星座；同星座与相邻星座两种
     情况互斥；
   - 不要求同星座内没有其他行星，也不要求夹持星是最近邻；不检查
     相位/光线（al-Biruni 的六合/刑光线口径另计）、救应/解除、距离
     容差、接纳、偶然尊贵或分值；
   - 只读取 `Chart::bodies` 中七古典行星的归一化黄经；不读取
     `Chart::aspects`、速度、宫头、角度、地点或地球定向，不调用星历、
     不修改 `Chart`；外行星、交点与虚点不参与；
   - 结果按 `target` 的 `Body` 枚举序排列，每个目标最多一条；七古典
     黄经非有限、缺少七古典之一或 `pair` 非已定义枚举值时返回错误。
5. 不评分、不并入 `accidental_dignities` 或 `dignity_totals`；不改变
   既有 `besiegements`、`benefic_besiegements` 与 `ray_besiegements`。

## 验证

- 桩测试覆盖：
  - 同星座：凶星在前/在后互换、目标黄经严格居中、两个目标（Sun 与
    Moon）按 `Body` 枚举序返回、目标在夹持星之外不报告、目标与
    夹持星同经不报告、夹持星分处同星座与相邻星座不报告；
  - 相邻星座：两颗夹持星分处目标星座前后两星座、方向互换、跨 0°
    环绕、同侧不报告、吉星对（相邻星座与同星座各一例）；
  - 隔离：速度、其他星体黄纬、外行星黄经、角度与宫头设为 NaN 后
    结果不变；非有限七古典黄经、缺古典行星与非法 `pair` 返回错误；
- 真实 DE440s 对真实本命盘以七古典黄经独立重算凶星与吉星两对的
  al-Biruni 围困，逐字段比较 `target`/`behind`/`ahead`/`kind` 与
  两侧间隙；
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 来源

- al-Biruni《占星学入门》§500 的公开转述（相邻星座与同星座身体
  围困、双凶/双吉）参考
  [Moira Lexicon: Besiegement](https://moira-astro.com/lexicon/besiegement)；
  “目标在 sign 1 被 sign 2 与 sign 12 的行星环绕；三颗同星座时黄经
  居中者为身体围困”的转述参考
  [Skyscript Astrology Forum](https://skyscript.co.uk/forums/viewtopic.php?t=156)
  中引述的 al-Biruni 段落；原书为 al-Biruni, *The Book of Instruction
  in the Elements of the Art of Astrology*（trans. R. Ramsay Wright,
  Luzac, 1934）, §500；
- 现有身体夹宫、吉星围合与 Sahl 光线围攻的几何沿用
  [ADR-0187](0187-western-besiegement.md)、
  [ADR-0230](0230-western-benefic-besiegement.md) 与
  [ADR-0191](0191-western-ray-besiegement.md)；
- 本仓库按公开描述与自身 `Chart` 黄经数据独立实现几何与验证，不
  复制其代码、数据表、字符串表或资源；不包含 Porphyry 两侧 7° 距离、
  al-Biruni 六合/刑光线、救应/解除、其他历史分支、`Chart`/界面/LAP
  接入或其他作者的差异表。


## 后续

- al-Biruni 的光线围困（“besieged by the rays”：前后各一颗夹持星以
  同一六合或刑成相）由
  [ADR-0234](0234-western-al-biruni-ray-besiegement.md) 的
  `al_biruni_ray_besiegements` 提供；本 ADR 的星座层面身体围困不变。
- 围困的干预/解救光线判定由
  [ADR-0235](0235-western-enclosure-interventions.md) 的
  `enclosure_interventions` 提供；本 ADR 的身体围困规则不变。
