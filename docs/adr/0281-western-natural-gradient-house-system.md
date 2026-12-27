# ADR-0281：西洋自然梯度（Natural Gradient）宫制

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`HouseSystem` 末尾追加 `NaturalGradient`；
  `house_cusps` 新增该分支；应用视图模型仅补名称映射 `"Natural Gradient"`；
  不修改 `Chart`、既有宫制结果、输入面板选择器、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `app/src/western_view_model.cpp`、`tests/western_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0268](0268-western-carter-poli-equatorial-house-system.md) 与
  [ADR-0280](0280-western-apc-house-system.md) 的宫制追加流程，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 宫制列表中的罕见宫制缺口
- 决定：新增 `HouseSystem::NaturalGradient`：宫头固定为从白羊 0° 起
  每 30° 一宫（`cusp[i] = 30° × i`），不依赖 LAST、真黄赤交角或纬度；
  仍沿用 `house_cusps` 的公共输入校验

## 背景

宫制领域已实现 20 种（Placidus、整宫、Porphyry、Equal、Alcabitius、
Campanus、Regiomontanus、Koch、Equal(MC)、Morinus、Topocentric、Vehlow、
Meridian、Pullen SD/SR、Sripati、Krusinski、Savard-A、Carter
Poli-Equatorial、APC；ADR-0155、ADR-0157、ADR-0241、ADR-0242、ADR-0265、
ADR-0266、ADR-0267、ADR-0268、ADR-0280）。缺口清单仍记录“更多少见宫制”。

自然梯度（Natural Gradient）宫制把黄道按自然黄道顺序从白羊 0° 起等分：
第 1 宫头固定为 0° 白羊，第 2 宫头 30° 金牛，依此类推；它等价于以
春分点为起点的等宫制，不随上升点、中天或纬度转动。公开的宫制列表常
以 “Natural Gradient” 或 “Equal houses from 0° Aries” 称呼这一口径。
本决定只增加该固定口径的领域入口与名称映射，作为等宫制的另一参考系。

## 决定

1. `HouseSystem` 枚举末尾追加 `NaturalGradient`（不改变既有枚举值）；
   `house_cusps` 新增对应分支：
   - `cusp_longitudes_deg[i] = normalize(30.0 * i)`（i = 0..11），
     即 0°、30°、…、330°；
   - 不读取 LAST、真黄赤交角与纬度参与计算，但仍经过
     `house_cusps` 的公共校验（LAST 有限、ε ∈ (0,90)、φ ∈ (−90,90)）。
2. 应用 `house_system_name` 仅补 `"Natural Gradient"` 名称映射；输入
   面板与 LAP 的宫制选择器仍只提供 Placidus/整宫制，不改变界面或截图。
3. 处理边界：若星盘后续执行恒星黄道转换（`sidereal_chart`/`ChartOptions`
   恒星模式），宫头按既有规则整体减去 ayanamsa；本宫制本身不计算
   ayanamsa、不调用星历、不修改 `Chart`、不写入相位表或宫位表。
4. 测试（`qizheng.western`）：
   - LAST 0/123.456、真黄赤交角 23.4/10、纬度 0/40/−30/89 组合下核对
     12 宫头恒为 0..330 且互不影响；
   - `house_of_longitude` 将 0°→1、30°→2、359°→12；
   - 非有限 LAST、真黄赤交角 0、纬度 90° 返回错误。
5. 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档链接
   扫描无缺失，`git diff --check` 通过。

## 后果

- 宫制增至 21 种（枚举末尾追加，既有值、结果与 API 行为不变）；
  应用输入面板与 LAP 的选择器仍只提供 Placidus/整宫制。
- 仍未实现 Horizontal/Azimuthal、Sunshine（Treindl/Makransky）、
  Gauquelin 36 分区等少见宫制；自然梯度的恒星/岁差细节由调用方按
  既有恒星盘转换处理，本宫制不引入额外数据。

## 来源与边界

“Natural Gradient = 从 0° 白羊起等宫”的公开定义只含宫头等分事实；
本实现用一行算术 `30° × i` 自行表达，未复制第三方代码、数据表或
字符串；公共校验、星盘构建与宫位落宫沿用既有实现。
