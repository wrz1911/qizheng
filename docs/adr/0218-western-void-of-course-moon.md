# ADR-0218：西洋月空亡（Void of Course Moon）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `VoidOfCourseScope`、
  `VoidOfCourseOptions`、`VoidOfCourseAspect`、
  `VoidOfCourseResult`、`void_of_course_scope_name` 与
  `void_of_course_moon`；位于 `qizheng::western` 核心库；不修改
  `Chart`、星历、宫位/相位、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[第三方功能缺口对照](../THIRD-PARTY-GAP.md) P1 第 9 项
  “古典尊贵与判断”中“其他古典参数（oriental/occidental、月空亡等）”
- 决定：按“月亮离开当前星座前是否仍会入相托勒密五大相位”判定月
  空亡；提供传统七曜与现代含三王两种显式范围，用当前黄经速度线性
  推算未来精确相位，不实现 Lilly 的容许度变体与四星座例外

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的古典尊贵与判断条目已
覆盖大量古典判断，但“月空亡”仍未实现。公开资料对月空亡的核心定义
较为一致：**月亮在离开当前星座前，不再与任何参与星体形成主要
（托勒密）入相**，即为月空亡；月亮一进入下一星座便结束空亡。

常见变体包括：

- **传统口径**：参与星体为七古典行星（太阳、水、金、火、木、土，
  月亮自身除外）；
- **现代口径**：参与星体包含天王、海王、冥王；
- **Lilly 的容许度口径**：用各星体的 moiety/半容许度判定“接触”，
  另有月亮落在金牛、巨蟹、射手、双鱼时的例外说明；
- 部分作者使用半刑、补八分相等次相位；常见主要定义只计合、六合、
  刑、拱、冲五个托勒密相位。

本仓库不在本轮合并所有历史变体，而是实现最清晰、可独立单测的公开
主定义，并把参与星体范围显式化。

## 决定

1. 新增 `VoidOfCourseScope`：`Traditional`（只含太阳、水、金、火、
   木、土）与 `Modern`（追加天王、海王、冥王）；月亮自身不参与比较。
   `void_of_course_scope_name` 返回“传统”“现代”，未知枚举为空。
2. 新增 `VoidOfCourseOptions`，范围默认 `Traditional`；范围非法返回
   错误。
3. 新增 `VoidOfCourseAspect`：保存 `body`、`AspectKind`、精确相位时的
   有向黄经差 `target_separation_deg = (body − Moon) mod 360` 与从星盘
   时刻起的天数 `days_from_chart`。新增 `VoidOfCourseResult`：保存范围、
   是否空亡、月亮黄经/速度、按月亮速度到下一星座边界的
   `sign_exit_days` 与可选的 `next_aspect`。
4. 判定：用 `Chart` 中月亮与参与星体的当前黄经及视黄经速度，按恒定
   速度线性推算未来时刻；对每颗参与星体检查 `(body − Moon)` 何时等于
   0°/60°/90°/120°/180°/240°/270°/300°（合/六合/刑/拱/冲及其两个
   方向）。若存在严格早于星座边界时刻的入相，则取最早者返回，否则
   记为月空亡。精确相位恰落在星座边界时**不**算离开星座前。
5. 当前恰在精确相位上时，同相位的“下一次”视为相对黄经再走满一圈；
   不把已完美的当前相位当作入相。相对速度绝对值不大于 `1e-12°/天` 的
   星体不产生未来入相。
6. 需要月亮、所选范围内的星体齐全，黄经与速度有限，月亮黄经速度严格
   大于 0；范围非法、缺星或非有限输入返回错误。不读取上升/中天、
   宫头、角度、地点、`Chart::aspects`、相位容许度、地球定向或黄纬，
   不调用星历、不修改 `Chart`。
7. 不包含 Lilly 的 moiety/半容许度口径、当前是否在容许度内的判定、
   月亮在金牛/巨蟹/射手/双鱼的例外、次相位、交点/莉莉丝、其他古典
   状态、解释文本、盘面或 LAP。既有太阳附近状态与其他领域 API 不变。

## 验证

- 桩测试：
  - 月亮 10°、速度 13°/天、传统六星分别位于相对差 30°/82°/110°/
    140°/210°/260°，核对下一星座边界 20/13 天与空亡结果；现代范围
    加入三王后仍为空亡；
  - 把太阳放在相对差 65° 处，核对 5/12 天后精确六合、`next_aspect`
    的星体/相位/目标差/天数与非空亡；现代范围同样结果；
  - 仅天王星在相对差 65° 处时，传统为空亡、现代为非空亡并返回天王；
  - 太阳当前恰在精确六合（分离中）不产生未来入相，结果为空亡；
  - 月亮在 29°、星座边界仅 1/13 天时，未来相位在边界后不计数；
  - 修改角度、宫头、GMST 与相位表不改变结果；名称表与范围非法、
    缺 Moon/Mercury、非有限黄经/速度、零或负月亮速度、非有限外行星
    在传统范围被忽略/现代范围报错等错误路径。
- 真实 DE440s：
  - 传统与现代两种范围分别独立重算月亮边界时间和每颗参与星体的
    未来精确相位，核对最早星体、相位种类、目标差与天数；
  - 核对返回的 `days_from_chart` 处实际线性黄经差等于目标差；
  - 核对月亮黄经、速度与星座边界回显。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面。本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- “古典尊贵与判断”的“其他古典参数”新增月空亡领域 API；该项仍为
  “部分”，因为 Lilly 容许度口径、星座例外、次相位、oriental/occidental、
  偶然尊贵评分与页面/LAP 尚未实现；
- 25 域总体计数保持**完整 8、部分 17、缺 0**；既有太阳附近状态、
  尊贵/评分/宫神星与其他领域 API 不受影响；
- 未来相位用当前黄经速度线性推算，不是逐时刻星历搜索；对月亮停留
  一个星座（约 2.5 天）内的判断是显式近似，后续若需要更高精度或容许度
  /moiety 口径，必须新增选项或 provider 搜索接口，而不是改变本结果语义。

## 来源与边界

- 月空亡“离开星座前无托勒密入相”的定义及传统/现代参与星体范围
  参考
  [The Astrology Podcast — Defining the Void of Course Moon](https://theastrologypodcast.com/transcripts/ep-292-transcript-defining-the-void-of-course-moon/)
  与公开项目
  [stellium 的 VOC 定义说明](https://github.com/katelouie/stellium/blob/feac0669/src/stellium/engines/voc.py)；
- Lilly《Christian Astrology》（1647）的 moiety/容许度接触定义与
  金牛/巨蟹/射手/双鱼例外属于公开传统变体，本仓库仅记录差异、不在
  本轮实现；
- 本仓库只按公开定义与自身 `Chart` 黄经/速度数据自行设计恒定速度
  搜索、边界规则与错误处理，不复制其代码、数据表、字符串表或软件
  资源；其他作者的历史变体与页面/LAP 不在本轮范围内。

## 后续

- Lilly 容许度变体由 [ADR-0228](0228-western-void-of-course-lilly-orb.md)
  追加：`VoidOfCourseModel::LillyOrb` 在星座后 12° 按 12.5° 应用容许度
  对其余星座首十度行星追加判定；默认 `Perfection` 与既有字段行为不变。
- 8.5° 分离条件与 Lilly 共同半容许度（moiety）模型由
  [ADR-0249](0249-western-void-of-course-moiety.md) 的
  `LillySeparating` 与 `LillyMoiety` 提供；本 ADR 的精确成相口径不变。
