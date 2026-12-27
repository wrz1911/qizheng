# ADR-0271：西洋宫头映点与对映点

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `HouseCuspAntiscion`、
  `HouseCuspAntiscionSet` 与 `house_cusp_antiscia(chart)`；按 `Chart`
  十二宫头逐一求映点/对映点的黄经、星座与落宫；不修改 `Chart`、
  既有映点/赤纬 API、应用选择器、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0164](0164-western-antiscia-declination.md) 的映点/对映点
  定义与十二锚点位置 API，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “映点与赤纬”缺口中的
  “不含宫头映点”
- 决定：新增十二宫头映点/对映点 API：对每个宫头黄经 `λ`，
  映点 `(180° − λ) mod 360°`、对映点 `(360° − λ) mod 360°`，返回源
  与反射点的黄经、星座及按本命宫头判定的落宫，顺序为第 1..12 宫

## 背景

映点与赤纬领域已有：

- `antiscion_longitude_deg` / `contra_antiscion_longitude_deg` 的纯公式；
- `antiscion_positions(chart)`：十曜、上升、中天的映点/对映点黄经、
  星座与落宫；
- `antiscion_contacts(chart, options)`：十二锚点之间的映点直接接触。

缺口清单记录“不含宫头映点”。宫头是十二个固定的黄道点，与锚点
集合（十曜、上升、中天）不同；为它们单独求映点/对映点并报告落宫，
可以补齐这一缺口，同时不改变既有锚点位置与接触语义。

映点定义沿用既有约定：以 0° Cancer 与 0° Capricorn 的至点轴为镜像，
映点 `(180° − λ) mod 360°`，对映点为映点的 180° 对点
`(360° − λ) mod 360°`；落宫由 `house_of_longitude` 按本命宫头判定。
本决定不引入新的反射公式、容许度或接触判定。

## 决定

1. 在 `qizheng/western.hpp` 新增：
   - `HouseCuspAntiscion`：`house`（1..12）、`longitude_deg`、
     `zodiac`、`antiscion_longitude_deg`、
     `contra_antiscion_longitude_deg`、`antiscion_zodiac`、
     `contra_antiscion_zodiac`、`antiscion_house`、
     `contra_antiscion_house`；
   - `HouseCuspAntiscionSet`：`std::array<HouseCuspAntiscion,
     kHouseCount> positions`；
   - `house_cusp_antiscia(const Chart& chart)`。
2. 计算规则：
   - 宫头取 `Chart::houses.cusp_longitudes_deg[0..11]`（第 1 宫到
     第 12 宫），源黄经归一化；
   - 使用既有 `antiscion_longitude_deg` 与
     `contra_antiscion_longitude_deg` 求映点/对映点；
   - 源与反射点星座由 `zodiac_position` 求；落宫由
     `house_of_longitude` 对同一组宫头求；
   - 结果 `positions[i]` 对应第 `i+1` 宫头，`house` 回显 1..12。
3. 需要十二宫头有限且 `house_of_longitude` 覆盖源宫头与全部映点/
   对映点（未覆盖时 `house_of_longitude` 的错误带宫号上下文返回）；
   不调用星历、不修改 `Chart`、不写入相位/宫位/盘种或界面；不计算
   宫头与其他锚点的接触，也不判断对反射点的六合/刑/拱/冲相位。

## 验证

- `tests/western_test.cpp`：以等宫十二宫头构造桩盘，核对
  `positions[i]` 的宫号、源黄经/星座、映点与对映点黄经/星座，以及按
  等宫公式独立算出的落宫（`floor(normalize(λ)/30°)+1`）；
- 错误路径：非有限宫头与宫头不覆盖反射点（全零宫头）返回错误；
- 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档链接
  扫描无缺失，`git diff --check` 通过。

## 后果

- 宫头映点与对映点进入领域层；既有 `antiscion_positions`、
  `antiscion_contacts`、赤纬位置/平行反平行与恒星赤纬 API 不变。
- 尚未接入 `Chart`、相位表、盘面或 LAP；不包含宫头映点与其他锚点的
  接触、对反射点的其他相位、宫头赤纬、恒星赤纬（另有 ADR-0269/0270）
  或页面。

## 来源与边界

映点/对映点的至点轴镜像定义与十二锚点位置 API 来自
[ADR-0164](0164-western-antiscia-declination.md)；本决定只把同一
定义复用到十二宫头，不改变既有锚点集合、容许度或接触规则。
