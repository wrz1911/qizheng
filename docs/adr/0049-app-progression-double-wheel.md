# ADR-0049：应用推运双轮与推运→本命相位

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：`WesternViewModel` 增加
  `progression_natal_bodies`、`progression_cross_aspects` 与
  `progression_lines`；推运视图复用关系盘 10×10 匹配生成推运→本命
  跨盘相位；页面增内圈本命并在中心/相位表合并列出推运自身与跨盘相位；
  `qizheng.app`、真实 LAP 与顺向/逆向推运截图验证通过。
- 范围：推运视图模型、双轮圆盘、相位表/说明文字与文档；不改推运时刻
  的宫位/角度重算、次限公式、目标字段、盘种菜单或现有 LAP 状态
- 承接：[ADR-0034](0034-app-western-progression-chart.md)、
  [ADR-0044](0044-western-converse-progression.md)、
  [ADR-0035](0035-western-relationship-domain.md)
- 说明：本轮把“本命/推运双轮、本命→推运相位”接到既有推运页，不新增
  盘种、显示模式或面板字段；推运宫位/角度仍按次限推运时刻重算。

## 背景

ADR-0034 的推运页是单轮布局：圆盘与右侧十曜、相位都来自推运时刻重建的
`Chart`，并在页面中明确不显示本命内圈或本命↔推运相位。项目后续待办把
“本命与推运双轮、本命→推运相位”列为推运进阶项。Java 版把次限推运作为
单轮模式（`hasSingleWheelMode()` 只对次限推运返回真），因此本次扩展保留
其“推运时刻重算宫位/角度”的核心语义，只增加本命内圈与跨盘相位，不改变
推运盘作为宫位参照系的口径。

## 决定

1. 视图模型：
   - `WesternViewModel` 增加
     `std::array<WesternBodyRow, kBodyCount> progression_natal_bodies`
     （内圈本命十曜）、`std::vector<WesternAspectRow>
     progression_cross_aspects` 与
     `std::vector<WesternProgressedLine> progression_lines`；其他盘种保持
     默认空；
   - `make_western_progression_view_model` 在按既有逻辑重建推运
     `Chart` 后，另行以同一 provider 构建本命视图，保存其十曜作为内圈；
     再调用 `western::build_relationship_chart(推运盘, 本命盘,
     RelationshipOptions{aspect_orbs})`（容许度取本命请求的
     `ChartOptions::aspect_orbs`），把结果中的 `base→partner` 相位作为
     推运→本命跨盘相位。关系盘匹配本身不调用星历；另建本命视图会通过
     同一 provider 再建一次本命盘，不改变次限时间键或宫位/角度计算；
   - 跨盘文本以“推”开头（如“推月→日 冲相 179.5°/0.5°”），与自身相位
     （沿用原“日月 …”）区分；`progression_lines` 保存推运星体、本命星体
     与相位类型。
2. 页面：
   - 推运页改为双轮圆盘：内圈为 `progression_natal_bodies`，外圈为
     `view.bodies`（推运十曜）；星座、宫头、上升/中天与宫数仍取推运盘；
     中心先画推运盘内部相位线（原逻辑），再叠加半透明的推运→本命
     连线（复用相位颜色、alpha × 0.55、0.7×scale），零长度连线不画；
   - “推运相位”表合并推运自身相位与推运→本命跨盘相位，自身在前、跨盘
     在后；标题显示“推运相位（自身 N · 跨盘 M）”，表头为“自身 / 推→本命
     相位 角距/容许度”；超过 48 条时改用三列并压缩行高；
   - 说明第 4-6 行改为“内圈本命，外圈推运；宫头/角度按推运时刻。”
     “中心线含推运自身与推运→本命相位。”“相位表按自身与推运→本命
     分别标出。”；
   - 不显示本命自身相位表，也不在推运页显示本命自己的宫位/上升/中天；
     空目标（年龄 0）与逆向目标仍按原语义工作，页面在年龄 0 时内圈与
     外圈重合、跨盘相位照常列出。
3. LAP/菜单：不新增盘种或字段；`chart_menu.progression`、共享目标字段、
   `state.progression`、逆向年龄与不可用边界保持不变。顺向/逆向推运
   LAP 重新截图，验证双轮、合并相位表与说明文字。
4. 测试：
   - `qizheng.app` 的推运视图测试增加：内圈十曜与本命视图逐项一致；
     空目标与 30 年目标的跨盘相位条数、连线数与
     `build_relationship_chart(推运盘, 本命盘)` 一致；跨盘行以“推”开头并
     带“→”；
   - 真实 LAP 沿用 `--chart-kind progression` 流程，增加双轮页面与
     “自身 19 · 跨盘 44”“自身 13 · 跨盘 43”截图核对（后两项为当前
     示例数据的结果，不作为领域常量）。
5. 边界：不提供推运日期范围搜索、本命自身相位表、推运星体之间的额外
   分层、跨盘相位过滤/排序或推运与流年/其他盘种的混合显示。

## 后果

- 推运页同时给出本命内圈、推运外圈、推运自身相位与推运→本命相位；
  “推运盘面/推运十二宫宫头/推运十曜”及信息行仍以推运盘为参照，Java
  版次限单轮的宫位/角度语义保持不变。
- 合并相位表在示例中有 63/56 条，超过 48 条自动改用三列；行高与字体由
  既有表格逻辑压缩，截图核对无溢出。
- 不新增面板、盘种菜单项或 LAP 状态；后续若要增加推运日期搜索、相位
  过滤或按盘种显示本命自身相位，应另写 ADR。

## 参考

- [APP.md](../APP.md)、[LAP.md](../LAP.md)、[WESTERN.md](../WESTERN.md)、
  [README.md](../../README.md)、[AGENTS.md](../../AGENTS.md)；
- [western_view_model.hpp](../../app/src/western_view_model.hpp)、
  [western_view_model.cpp](../../app/src/western_view_model.cpp)、
  [western_page.cpp](../../app/src/western_page.cpp)、
  [app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0034](0034-app-western-progression-chart.md)、
  [ADR-0044](0044-western-converse-progression.md)、
  [ADR-0035](0035-western-relationship-domain.md)。
