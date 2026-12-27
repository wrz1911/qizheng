# ADR-0222：西洋行星黄经相位（oriental/occidental）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `PlanetaryPhaseKind`、
  `PlanetaryPhase`、`PlanetaryPhaseSet`、
  `planetary_phase_kind_name`、`planetary_phase_at` 与
  `planetary_phases`；位于 `qizheng::western` 核心库；不修改 `Chart`、
  星历、宫位/相位、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[第三方功能缺口对照](../THIRD-PARTY-GAP.md) P1 第 9 项“古典尊贵与
  判断”中尚未补齐的“其他古典参数”
- 决定：只对五颗古典可见行星（水、金、火、木、土）按黄经序判定
  oriental/occidental：从行星黄经顺行到太阳黄经的角距小于 180° 为
  Oriental，大于 180° 为 Occidental，合/冲边界为 Undetermined

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的古典尊贵与判断条目仍列
“其他古典参数（oriental/occidental、Lilly 容许度月空亡变体等）”。
上一轮已加入昼夜宗派、喜乐宫与 halb/hayz，但行星相对太阳的东出/
西入（oriental/occidental）仍无独立 API。公开资料对这项概念有几种
相关口径：

- **行星黄经序（标准古典口径）**：行星在黄道序上先于太阳（行星黄经
  更低、太阳仍在其前方行将不到 180°）为 oriental，常称晨星；后于
  太阳为 occidental，常称昏星。Mästlin 的规则把它表述为位于太阳度数
  与对冲度数之间、逆黄道序半圈的行星为 oriental；近代词典与后世
  手册也有“升起/落下早于太阳 / 晚于太阳”的表述，对黄道附近的行星与
  黄经序口径一致。
- **月球另有口径**：DeVore 一类资料把月亮称为 oriental 指其光度渐盈
  （朔至望），occidental 指渐亏（望至朔），不是五曜的行星相位。
- **升落时刻 / 赤纬口径**：严格按实际升落时刻或升落次序判断会受
  赤纬、地理纬度与可见度影响；有的讨论还涉及偕日升落与可见弧。本轮
  不采用。
- **优等/劣等行星的吉凶极性**：Lilly 等传统对优等行星（火、木、土）
  与劣等行星（水、金）给 oriental/occidental 相反的吉凶判读与加权；
  本轮不并入评分，只给出东出/西入状态。
- **精确合/冲**：行星与太阳黄经相同或相差 180° 时，既非先于也非后于，
  无法按黄经序判定，应显式记为未定而不是强行归入一类。

## 决定

1. 新增 `PlanetaryPhaseKind`（`Oriental`/`Occidental`/`Undetermined`）、
   `PlanetaryPhase`（`body`、`kind`、归一化 `longitude_deg`、
   `forward_separation_deg`）、`PlanetaryPhaseSet`（归一化
   `sun_longitude_deg` 与 `bodies`，顺序固定为水、金、火、木、土）与
   `planetary_phase_kind_name`（“东出”“西入”“未定”，未知枚举为空）。
2. 新增 `planetary_phase_at(body, body_longitude_deg, sun_longitude_deg)`：
   - 只接受水星、金星、火星、木星、土星；太阳、月亮、地球、外行星与
     未知 `Body` 返回错误；
   - 两条黄经必须有限；`forward = normalize_degrees(sun - body)`；
   - `forward` 在 `(0 + ε, 180 - ε)` 为 Oriental，在
     `(180 + ε, 360 - ε)` 为 Occidental，其余（合/冲边界）为
     Undetermined，`ε = 1e-12°`；
   - 返回归一化行星黄经与 `forward`，不读取黄纬、速度、宫头、角度、
     地点或地球定向，不调用星历。
3. 新增 `planetary_phases(chart)`：从 `Chart` 读取太阳与五曜的黄经调用
   上述规则；需要太阳与五曜齐全且黄经有限；结果顺序固定为水、金、火、
   木、土；不读取速度、黄纬、宫头、角度、地点、相位、地球定向或
   `Chart::aspects`，不调用星历、不修改 `Chart`。
4. 不包含：太阳与月亮（月亮盈亏口径另论）、外行星、交点/莉莉丝/中点、
   出入相、实际升落时刻/赤纬/纬度、偕日升落与可见度、优等/劣等行星的
   吉凶极性或加减分、水星有效宗派（`planetary_sects`/`planetary_hayz`
   仍保持水星为共/中性）、解释文本、页面或 LAP。

## 验证

- 桩测试：
  - 纯函数核对顺行角距 10°/350°/180°/0°、359°/1° 回绕、负黄经与
    超 360° 输入的归一化；核对 1e-13 未定、1e-9 确定以及 180° 两侧
    的边界容差；
  - 盘级核对五曜顺序、太阳/行星黄经与顺行角距；修改角度、宫头、GMST、
    黄纬、速度、缓存宫位、月亮或外行星黄经不改变结果；名称表与未知
    枚举；
  - 错误路径覆盖纯函数拒绝太阳/月亮/地球/外行星/未知 `Body`、非有限
    黄经，以及盘函数缺太阳/水星/土星、非有限太阳/水星/土星黄经；
  - 真实 DE440s：独立重算太阳与五曜的顺行角距并判定东出/西入/未定，
    逐颗核对顺序、归一化黄经与角距。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- 古典尊贵与判断的“其他古典参数”新增行星黄经相位（oriental/
  occidental）独立领域 API；该项仍为“部分”，因为偶然尊贵总分、宫位/
  日主/时主、Lilly 容许度月空亡变体与页面/LAP 尚未实现；
- 25 域总体计数保持**完整 8、部分 17、缺 0**；既有太阳附近状态、宗派、
  喜乐、hayz、尊贵与其他领域 API 不受影响；
- 固定黄经序口径；实际升落时刻/赤纬、偕日升落可见度、月亮盈亏与
  优等/劣等行星吉凶加权若需要应另加显式选项或新 API，不混入默认结果；
- 不将水星晨昏星状态回写 `planetary_sects` 或 `planetary_hayz`，保持
  既有水星为共/中性的口径。

## 来源与边界

- 行星的 oriental/occidental 定义（升起/落下早于或晚于太阳；月亮按
  盈亏）参考
  [Encyclopedia of Astrology — Nicholas DeVore](https://archive.org/stream/encyclopediaofastrologynicholasdevore/Encyclopedia%20of%20Astrology%20-%20Nicholas%20DeVore_djvu.txt)；
- 黄经序判据（太阳度数与对冲度数之间、逆黄道序半圈为 oriental）参考
  [Mästlin, Epitome Astronomiae](https://publikationen.uni-tuebingen.de/xmlui/bitstream/handle/10900/170129/M%c3%a4stlin%20Epitome%200-5%20dt_A.pdf?sequence=1&isAllowed=y)；
- 水星在太阳之前度数为晨星、之后为昏星的示例参考
  [Canopy: Sect in Astrology](https://canopyastro.com/sect-in-astrology.html)；
- 优等/劣等行星吉凶极性差异（水、金与火、木、土相反）的实现说明参考
  [moira/dignities.py](https://github.com/TheDaniel166/moira/blob/main/moira/dignities.py)；
- 本仓库按公开定义与自身 `Chart` 数据自行设计 API、判定与验证，不复制
  其代码、数据表、字符串表或软件资源；不包含月亮盈亏、升落时刻/赤纬、
  偕日升落、优等/劣等行星评分、水星有效宗派、`Chart`/相位/盘种接入、
  界面或 LAP。

## 后续

- 优等/劣等行星的东出/西入极性已由
  [ADR-0223](0223-western-accidental-dignities.md) 的偶然尊贵基础评分
  引用（火、木、土东出 +2/西入 -2，水、金西入 +2/东出 -2）；本 ADR
  的结果与边界不变；月亮盈亏在偶然尊贵中另有计分，本 ADR 不新增
  月亮相位分类。
