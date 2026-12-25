# ADR-0065：双轮西文盘的福点

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：流年自身、关系第二盘与推运本命盘的福点已加入
  视图；流年/推运信息块追加福点行，关系盘福点行并列两盘；双轮圆盘显示
  第二张盘的“福”标记。构建、测试与截图核对通过。
- 范围：`app/src/western_view_model.*`、`app/src/western_page.cpp`、
  `app/tests/app_test.cpp`；不改 `western::part_of_fortune` 领域实现、
  单轮盘、宫位/相位/速度或其他盘种
- 承接：[ADR-0062](0062-western-double-ring-layout.md)、
  [ADR-0064](0064-western-part-of-fortune.md)
- 说明：Java 占星盘的 `signs` 含“福”点仅作行为参照；本应用的双轮
  两张盘福点均复用 ADR-0064 的同一公式，在自己的视图对象上计算，
  不复制 Java 资源。

## 背景

ADR-0064 只在每个西文页面的主盘上计算并显示福点：

- 流年页显示本命福点，未显示流年自身福点；
- 关系盘只显示第一盘福点，未显示第二盘福点；
- 推运页显示推运福点，未显示本命福点。

这些视图模型在构造时其实都已生成对应的 `WesternViewModel`（流年的
`own_view`、关系盘的 `partner_view`、推运的 `natal_view`），只是没有
保留它们的福点字段。Java 占星盘把福点作为 `signs` 的一个点绘制；本应用
双轮页为每张盘分别显示福点，与双轮盘的其他点/宫位信息保持同一套口径。

## 决定

1. 视图模型字段：
   - `transit_own_fortune_available`/`transit_own_fortune_longitude_deg`/
     `transit_own_fortune`；
   - `relationship_partner_fortune_available`/
     `relationship_partner_fortune_longitude_deg`/
     `relationship_partner_fortune`；
   - `progression_natal_fortune_available`/
     `progression_natal_fortune_longitude_deg`/
     `progression_natal_fortune`；
   - 分别从流年自身视图、关系第二盘视图与推运本命视图的 `fortune` 三字段
     复制；格式化仍由 `sign_degree_text` 完成。
2. 左栏信息：
   - 关系盘顶部“福点”行在取得第二盘值时显示
     “一 <第一盘> / 二 <第二盘>”，与上升/中天行一致；
   - 流年“流年”信息块追加“流年福点”；推运“推运”信息块追加“本命福点”；
   - `draw_rows_block` 在行数超过 5 时把行高从 21 降为 18.5，保证
     流年/推运（空目标时 6 行）位于页脚分隔线上方；其他页面行数不变。
3. 圆盘标记（第二个“福”）：
   - 流年：内圈本命福点（已有），外圈加入流年自身福点；
   - 关系：内圈第一盘福点，外圈加入第二盘福点；
   - 推运：内圈加入本命福点，外圈为推运福点；
   - 太阳弧页、组合盘与单轮页面仍只显示主盘福点；所有第二“福”与主盘
     “福”共用点、引线、13 号粗体与标签避让车道（强调色）；
   - 福点仍不进入相位、宫位、速度或星曜表。
4. 测试与截图：
   - `qizheng.app` 更新空流年/空推运 6 行及带目标流年/推运 5 行的断言，
     核对“流年福点”“本命福点”行与视图字段一致；关系盘测试核对第二盘
     福点与 `partner_view` 一致；
   - 重拍 5 张双轮页面截图：流年、流年搜索、推运、逆向推运、关系盘；
     单轮本命截图保持逐像素相同，组合盘与四张面板截图不变。

## 来源与边界

- Java 参照：`ChartData.signs` 中的 `福`/`FORTUNE`；双轮页的福点由
  ADR-0064 的 `western::part_of_fortune` 在各视图对象上独立计算，
  不依赖 Java 双轮绘制实现。
- 未实现内容：太阳弧方向层的福点、组合盘两张源盘各自的福点、比较盘；
  福点不参与相位/宫位/速度表。

## 后果

- 流年、关系与推运双轮盘同时显示两张盘的福点，左栏与盘面信息可与 Java
  双轮布局对照；
- 流年/推运空目标时信息块有 6 行，通过降低行高保持原有页脚分隔线位置；
  其他页面与单轮盘的几何、行距和截图不受影响；
- 该补全只扩展视图层，不改变领域公式或其他星曜数据。
