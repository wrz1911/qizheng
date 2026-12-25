# ADR-0064：西文福点（Part of Fortune）

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：领域新增 `western::part_of_fortune`；西文页面
  左栏“盘面”块增加“福点”行，圆盘按主盘星曜组加入强调色“福”标记；
  日/夜生公式与非法输入测试、真实窗口截图核对通过。
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `app/src/western_view_model.*`、`app/src/western_page.cpp` 及
  `tests/western_test.cpp`；不改宫位、相位、速度、星曜表其他行、LAP
  状态或七政四余页面
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0059](0059-western-house-name-labels.md)、
  [ADR-0063](0063-western-ascendant-midheaven-markers.md)
- 说明：Java 占星盘的“福”标记与 `Calculate.computeSpecial(SE_FORTUNE)`
  仅作行为参照；公式按公开占星定义独立实现，不复制 Java/SWE 代码或数据。
- 后续：流年自身、关系第二盘与推运本命福点已由
  [ADR-0065](0065-western-double-wheel-fortune.md) 补齐。

## 背景

Java 占星盘的 `signs` 列表含 `福`（`FORTUNE`，索引 14），
`Calculate.computeSpecial(SE_FORTUNE)` 使用：

```text
gap = moon - sun                 (日生)
gap = sun - moon                 (夜生，night_fortune_mode = 1)
fortune = ascendant + gap (mod 360)
```

Java 以日出/日落时刻判断昼夜，并在帮助图 `help/astro.png` 中显示盘面
“福”点。当前 qizheng 没有福点：西文圆盘、左栏与表格均不显示该点。

## 决定

1. 领域：
   - `include/qizheng/western.hpp` 新增
     `std::expected<double, std::string> part_of_fortune(const Chart&)`；
   - 查找 `Chart` 中的太阳、月亮；校验位置、真黄赤交角、GAST、地点与
     上升点均为合法有限值；
   - 由太阳视黄经/黄纬与真黄赤交角换算出赤经、赤纬，再用地方视恒星时
     求太阳几何高度；高度 `> 0°` 为日生，否则为夜生；
   - 日生用 `asc + moon - sun`，夜生用 `asc + sun - moon`，归一到
     `[0, 360)`；不计算视差、大气折射或太阳上缘，也不修改 `Chart`；
   - 日/夜边界采用几何高度零点，和 Java 的日出/日落口径在近地平线处
     可能有几角分到约半度的差别。
2. 应用视图：
   - `WesternViewModel` 构造时调用 `western::part_of_fortune(chart)`，保存
     `fortune_available`、`fortune_longitude_deg` 与格式化文本 `fortune`
     （星座度数，如“天蝎 22°36′”）；失败时文本为“—”且不显示该行；
   - 左栏“盘面”块在“上升/中天/宫制”后增加“福点”行（关系盘以“一 ……”
     前缀标明第一盘）；行高由 22 调为 19，以在下一节标题前容纳四行；
   - `draw_body_markers` 增加可选 `ExtraBodyMarker`；“福”与星曜共用
     点、引线、13 号粗体与标签避让车道，颜色用 `ThemeColor::accent`；
   - 单轮写进 `view.bodies` 组；双轮写进主盘所属组（流年/关系/太阳弧为
     内圈，推运为外圈）；第二盘/流年盘自身的福点暂不显示；
   - 福点不进入相位计算、宫位表、速度表或其他表格行。
3. 测试与截图：
   - `qizheng.western` 用人工盘（升 100°、日 0°、月 90°、赤道地点）核对
     日生 190°、夜生 10°，并验证非法黄赤交角报错；
   - 默认 18/18、应用 19/19 与严格警告构建 19/19；
   - 重拍全部 15 张含西文圆盘的页面/面板截图，核对左栏四行、盘内“福”
     标记不压星曜标签/相位线/宫名；双轮页只显示主盘福点。

## 来源与边界

- Java 行为参照：`ChartData` 的 `signs`/`FORTUNE` 与
  `Calculate.computeSpecial(SE_FORTUNE)`、`initSpecial`、
  `night_fortune_mode=1`、`help/astro.png` 中的福点显示。
- 公式是公开占星学定义；日夜判定由本仓库自己的太阳高度公式计算，
  独立于 Java/SWE。
- 未实现内容：流年盘、关系盘第二盘、比较盘的福点；福点参与相位/宫位
  或其他表格；四余、凯龙/小行星与虚构点。

## 后果

- 西文页面能看到 Java 占星盘已有的福点数值与“福”盘面标记，且日夜
  判定、输入校验与 API 边界有独立测试；
- 左栏盘面块多一行（行距略紧），所有西文截图随之更新；其他数据与
  布局几何不变；
- 福点只作当前主盘的展示点，不参与任何领域判断或相位连线。
