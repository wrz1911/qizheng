# ADR-0217：西洋太阳附近状态（日核、焦伤与光束下）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `SolarProximityKind`、
  `SolarProximityOptions`、`SolarProximity`、`SolarProximitySet`、
  `solar_proximity_kind_name`、`solar_proximity_at` 与
  `solar_proximities`；位于 `qizheng::western` 核心库；不修改
  `Chart`、星历、宫位/相位、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[第三方功能缺口对照](../THIRD-PARTY-GAP.md) P1 第 9 项
  “古典尊贵与判断”中尚未实现的“其他古典参数”
- 决定：以星体与太阳的最短黄经角距判定日核、焦伤、光束下与无；
  默认阈值取 Lilly 口径 17′/8°30′/17°，阈值可显式覆盖，边界按
  从近到远的包含优先级处理

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的古典尊贵与判断条目已经
覆盖庙/旺/三分/界/十度、尊贵评分、宫神星、接纳、定位星链、传递/收集
光线、夹宫、光线围攻、特殊度与映点/赤纬，但太阳附近状态仍是空白。
传统资料用行星与太阳的角距区分几种状态：

- **日核（Cazimi / in the heart of the Sun）**：非常靠近太阳；
- **焦伤（Combust）**：被太阳灼伤；
- **光束下（Under the Sun's beams）**：仍在太阳光束范围内；
- 范围之外为 **无（Free）**。

Lilly 口径常取日核 17′、焦伤 8°30′、光束下 17°；不同作者的具体阈值
与边界开闭不完全一致。本仓库把阈值显式暴露为选项，并明确自己的边界
优先级，避免把某一种阈值隐藏在实现内部。

## 决定

1. 新增 `SolarProximityKind`：`Cazimi`、`Combust`、`UnderBeams`、
   `Free`；`solar_proximity_kind_name` 返回“日核”“焦伤”“光束下”“无”，
   未知枚举值为空。
2. 新增 `SolarProximityOptions`：默认 `cazimi_orb_deg = 17′`、
   `combust_orb_deg = 8°30′`、`beams_orb_deg = 17°`；三者须有限且满足
   `0 <= cazimi <= combust <= beams < 180`，否则返回错误。
3. 分类只使用星体黄经与太阳黄经的最短角距 `d`（`[0, 180]`）：
   - `d <= cazimi_orb_deg` → `Cazimi`；
   - 否则 `d <= combust_orb_deg` → `Combust`；
   - 否则 `d <= beams_orb_deg` → `UnderBeams`；
   - 否则 `Free`。
   即边界按从近到远的顺序包含，恰在阈值处归入更近的一级；不要求星体
   与太阳同星座，不读取黄纬、速度、宫头、角度、地点或地球定向。
4. 新增 `SolarProximity`：保存 `body`、`kind`、归一到 `[0, 360)` 的
   星体黄经 `longitude_deg` 与最短角距 `separation_deg`。
5. 新增 `SolarProximitySet`：保存太阳黄经、实际选项与九个非太阳星体的
   结果；`bodies` 顺序为月、水、金、火、木、土、天、海、冥（即
   `kBodyOrder` 去掉太阳）。
6. 新增 `solar_proximity_at`：纯黄经分类，拒绝太阳、地球与未知
   `Body`，要求两条黄经有限；不调用星历、不修改 `Chart`。
7. 新增 `solar_proximities(chart)`：要求 `Chart::bodies` 中太阳与九曜
   齐全且黄经有限；不读取速度、黄纬、宫头、角度、地点、相位、
   `Chart::aspects` 或地球定向，不调用星历、不修改 `Chart`。
8. 不包含交点、莉莉丝或其他虚点；不提供偶然尊贵加减分、oriental/
   occidental、空亡/游走、未来相位搜索、解释文本、盘面或 LAP。既有
   尊贵、评分、宫神星与其他领域 API 不变。

## 验证

- 桩测试：
  - 9 组边界：0°、17′、17′+ε、8°30′、8°30′+ε、17°、17°+ε、180°、
    359°/1° 回绕，核对分类、最短角距与归一化黄经；
  - `solar_proximity_at` 拒绝 Sun、Earth、未知 Body、非有限经度与各种
    非法阈值（负数、顺序颠倒、180°、非有限）；
  - 盘级盘核对太阳黄经回显、选项回显、九曜顺序与逐星分类；
  - 修改角度、宫头、GMST、黄纬与速度不改变结果；
  - 自定义选项（0.5°/3°/10°）与名称表；缺少 Sun/Mercury、非有限
    Sun/Moon 黄经与非法选项的错误路径。
- 真实 DE440s：
  - 用本命太阳与九曜黄经独立重算最短角距并按默认阈值分类，逐颗核对
    `body`、`kind`、`longitude_deg`、`separation_deg` 与太阳回显。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面。本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- “古典尊贵与判断”中的“其他古典参数”新增太阳附近状态领域 API；
  该项仍为“部分”，因为偶然尊贵评分、oriental/occidental、月空亡、
  interpret 文本与页面/LAP 尚未实现；
- 25 域总体计数保持**完整 8、部分 17、缺 0**；既有尊贵/评分/宫神星
  与其他领域 API 不受影响；
- 阈值与边界是本仓库显式选择的 Lilly 口径；其他传统作者的不同阈值
  可由调用方通过选项覆盖，不应把本默认值视为唯一历史口径。

## 来源与边界

- 日核 17′、焦伤 8°30′、光束下 17° 的阈值表参考
  [Cazimi and combustion](https://en.wikipedia.org/wiki/Cazimi_and_combustion)
  所整理的 William Lilly《Christian Astrology》（1647）口径；中文译名
  “日核”“焦伤”“光束下”采用常见译法，另有“燃烧/灼伤/日光下”等异译；
- 本仓库只按公开黄经角距定义自行实现分类、选项与错误边界，不复制任何
  代码、数据表、字符串表或软件资源；同星座要求、偶然尊贵加减分、
  oriental/occidental 与其他古典状态不在本轮范围内。

## 后续

- 行星黄经相位（oriental/occidental）已由
  [ADR-0222](0222-western-planetary-phases.md) 追加为独立领域 API；
  偶然尊贵基础评分已由
  [ADR-0223](0223-western-accidental-dignities.md) 引用本函数的太阳
  附近分类（含可覆盖阈值）；偶然尊贵的成相、互容、交点、恒星与围攻
  等其余项仍未实现。
