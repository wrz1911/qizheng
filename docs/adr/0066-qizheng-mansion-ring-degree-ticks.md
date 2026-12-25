# ADR-0066：七政二十八宿环度数刻度

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：`draw_mansion_band` 在二十八宿带的内外缘各
  增加一圈按实际黄经排布的 1°/5° 刻度；五张七政页面截图重拍并核对
  无压字。构建、测试与截图核对通过。
- 范围：`app/src/wheel.cpp`、`app/src/wheel.hpp` 与七政截图；
  不改宿界、宿度、宫界、星曜标签、大限环或最外圈刻度
- 承接：[ADR-0055](0055-qizheng-shensha-ring.md)、
  [ADR-0058](0058-branch-rulers-and-ring-labels.md)、
  [ADR-0061](0061-qizheng-branch-trigram-ring.md)
- 说明：Java 七政传统盘截图中的二十八宿带只作行为与布局参照；刻度由
  本仓库既有黄经角度换算与自有绘制代码生成，不复制 Java 代码或资源。

## 背景

Java 七政传统盘在二十八宿带的两侧各有一圈密集刻度：宿名仍为单字，
刻度沿宿带内缘和外缘分布。当前 qizheng 的 `draw_mansion_band` 只画
宿界线与宿名，最外圈另有 1°/5° 刻度；二十八宿带的内外缘是空的。

## 决定

1. 在 `WheelGeometry` 增加四个宿带刻度半径：
   - 内缘短刻度 `0.353R`、长刻度 `0.346R`（自内缘 `0.36R` 向内）；
   - 外缘短刻度 `0.457R`、长刻度 `0.464R`（自外缘 `0.45R` 向外）。
2. `draw_mansion_band` 在宿界线之后、宿名之前画两圈刻度：
   - 遍历绝对黄经 `0..359`，使用与最外圈相同的 `angle_from_lambda`
     与 `point_at`；
   - 每 5° 用长刻度，其余用短刻度；内、外两圈各画一条；
   - 颜色 `rgb(0xaab3c6)`、线宽 `0.75 * scale`，与最外圈细刻度一致。
3. 保持宿界线、两层宿名标签半径（`0.426R`/`0.392R`）、星曜标签与
   最外圈刻度不变；刻度只占宿带边缘的空隙，宿名仍位于带内。
4. 不改领域 `Mansion`、宿度数据、`mansion_start_longitudes_deg` 或
   任何排盘结果；这是纯渲染补全。

## 验证

- 默认构建 `ctest` 18/18、应用构建 19/19、严格警告构建 19/19 且无
  警告；
- 重新抓取 `qizheng-app-2025.png`、`qizheng-flow-year-2025.png`、
  `qizheng-four-pillars-2025.png`、`qizheng-chart-menu-2025.png`、
  `qizheng-input-panel-2025.png` 五张 2430×1320 截图，核对两圈刻度
  与宿名、宫名、星曜/神煞标签、最外圈刻度不互相压字；
- Markdown 链接检查无缺失，`git diff --check` 通过。

## 来源与边界

- Java 参照：`help/traditional.png` 中二十八宿带两侧的刻度；
- 本仓库实现：`app/src/wheel.cpp` 的 `geometry_for` 与
  `draw_mansion_band`；
- 未实现内容：度主层的额外标注、宿度数字标签、二十四山/罗盘层；
  流年神煞环仍待后续。

## 后果

- 七政盘的二十八宿带具有与 Java 传统盘同类的度数参照，宿名仍保持
  单字；
- 新增刻度只画在宿带边缘空隙，不改变任何数据与交互；五张七政截图
  随本轮更新，其余七政与西洋截图不受影响。
