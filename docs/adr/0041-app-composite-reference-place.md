# ADR-0041：应用组合盘参考地点宫头法输入

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：顶部新增“参考地点”按钮与固定 540×310 的
  “组合盘宫头”面板；参考地点法由面板显式选择并填写第三地点；组合视图
  模型传递 `CompositeOptions`，页面与 LAP 状态标出宫头方法；`qizheng.app`
  纯逻辑测试与真实 LAP/截图验证通过。
- 范围：组合盘的宫头方法与参考地点输入、视图构建参数、LAP 投影；不改
  关系盘、第一盘/第二盘面板尺寸与字段、领域算法或其他盘种
- 承接：[ADR-0040](0040-western-composite-reference-place.md)、
  [ADR-0038](0038-app-partner-input-panel.md)、
  [ADR-0037](0037-app-western-composite-chart.md)、
  [ADR-0039](0039-app-western-relationship-chart.md)
- 说明：参考地点是独立于第一盘、第二盘的第三地点；不是新的盘种、显示
  模式或第二盘覆盖值。

## 背景

ADR-0040 已让 `build_composite_chart` 支持 `reference_place`（Java 版的
“Reference place”宫头法），但组合盘页面仍只传默认 `CompositeOptions`。
Java 版在关系盘/组合盘对话框中用 `composite_method` 选择中点或参考地点，
参考地点来自 `compute(d_birth, d_now, d_loc, tip)` 的第三个地点 `d_loc`，
并在参考地点上按合成中天重算宫头。应用需要让用户显式选择方法并给出参考
地点，不能把它偷偷绑定到第一盘或第二盘。

第二盘面板固定 540×310，只容纳第二盘时刻/坐标；第一盘面板固定
540×610，也不适合再加入不参与第一盘的组合盘方法。因此新增一个独立的
“参考地点”入口，保持每盘单一整页、面板互斥的既有交互。

## 决定

1. 顶部栏在“第二盘”右侧增加 libliui `Button`“参考地点”，打开固定
   540×310 的“组合盘宫头”面板。面板与盘种菜单、第一盘面板、第二盘面板
   互斥；点击菜单按钮、另一面板按钮或面板外关闭其它浮层；点击面板外、
   “取消”或 `Esc` 关闭并丢弃草稿。面板打开时接管键盘，Tab/Shift+Tab 在
   两个文本字段间循环，回车应用。第一盘面板保持 540×610、七字段，第二盘
   面板保持 540×310、三字段。
2. 面板内容：
   - 宫头方法分段控件：“中点”/“参考地点”；
   - 参考地点纬度、经度文本框（打开时从已提交设置预填，固定四位小数；
     未保存过参考地点时为空）；
   - 说明/错误行与“应用”“取消”按钮。
   参考地点是第三地点，不受第一盘或第二盘坐标修改影响；参考地点法下
   两个文本框都必填，中点法下可留空。参考地点经度只保留地点语义，不
   参与宫头计算（领域语义见 ADR-0040）。
3. 输入模型与解析：
   - 新增 `CompositeInputCurrent`、`CompositeInputDraft`、
     `ParsedCompositeInput` 与 `parse_composite_input`；
   - 纬度与经度必须同时为空或同时给出；非空时必须为范围内的有限十进
     制经纬度，错误显示“参考地点纬度格式无效…”“参考地点纬度超出
     范围…”“参考地点经度…”并保持面板打开且不改动已提交设置；
   - 选择参考地点法但参考地点为空时显示“参考地点宫头法需要填写参考地点
     纬度与经度”；中点法不使用参考地点，但非空字段仍会校验并保存，便于
     稍后切回参考地点法；清空两个字段并应用可清除已保存参考地点；
   - 设置独立保存：切换盘种、修改第一盘（包括宫制）或第二盘不会重置
     方法或参考地点。第一盘宫制变化时，参考地点法的宫头按当前共享宫制
     重建。
4. 主程序与视图：
   - `CompositeSettings` 保存 `use_reference_place` 与
     `std::optional<GeoLocation> reference_location`；构建
     `CompositeOptions` 时把当前第一盘宫制填入
     `CompositeReferencePlace::house_system`；
   - `make_western_composite_view_model` 增加可选
     `const western::CompositeOptions&` 参数（默认空，保持既有调用与
     中点宫头法）；有 `reference_place` 时视图标记
     `composite_reference_place` 并填写
     `composite_reference_location_text`（如“22.32°,114.17°”）；
   - 组合盘页副标题在参考地点法下为“组合中点盘 · 参考地点宫头 · 宫制”，
     “组合”块说明行为“参考地点 22.32°,114.17°”，说明栏第 4 行改为
     “宫头：按参考地点重算；上升/中天取该地点实际值。”；中点法页面文字
     除顶部提示外保持不变；
   - 面板提交只重建组合盘并更新 `western_composite_view`；第一盘或第二盘
     提交也会按当前组合设置重建组合盘；关系盘不受组合参考地点设置影响。
   - 提交通过校验但领域排盘失败（如参考地点为极区 Placidus）时，与第二盘
     面板一致：保存已校验设置、关闭面板、组合盘页显示不可用说明；
     格式/范围错误则留在面板，不保存。
5. LAP：
   - 对象：`topbar.composite_reference`，面板打开时的
     `composite_input.method.midpoint`/`.method.reference_place`、
     `composite_input.latitude`、`composite_input.longitude`、
     `composite_input.apply`、`composite_input.close`；
   - 状态：`state.composite_panel_open`、`state.composite_input_error`、
     `state.composite_input_focus`、`state.composite_input_method`（草稿）、
     `state.composite_house_method`（已提交）、
     `state.composite_reference_latitude`/`state.composite_reference_longitude`
     （已提交的显式参考地点，空表示未保存）；
   - `act`/`input.inject` 与真实窗口输入走同一指针/文本/键盘状态机，
     面板内“应用”与回车共用 `apply_composite_input`。
6. 测试：
   - `qizheng.app` 核对 `parse_composite_input` 的中点空值、保存参考地点、
     参考地点必填、经纬度须同时填写及格式/范围错误；组合视图的参考地点
     副标题、`composite_reference_place`、参考地点文本、“说明”行、与直接
     领域结果一致的宫头/角度/星体黄经以及极区失败；面板打开预填、两个
     字段焦点与 Tab、文本插入/退格、方法分段、应用/回车、取消、`Esc`、
     外部点击、与第一盘/第二盘面板及盘种菜单/盘种选择互斥、中点法预填；
   - 真实 LAP：从组合盘的中点法开始，打开面板选择参考地点法并验证空地点
     报错保持面板；填写香港经纬度并应用后 `state.composite_house_method`
     为 `reference_place`、参考地点文本与 `state.composite` 的“参考地点”
     说明更新；修改第一盘时刻后参考地点法保持不变；重开面板预填；非法
     纬度保持面板与已提交值；`Esc` 取消；第二盘面板替换参考地点面板；
     切回中点法后说明恢复；清空参考地点并应用中点法后已提交参考地点为空；
     真实快照核对参考地点按钮、面板与组合盘参考地点页；
   - 领域与真实星历测试见 ADR-0040。

## 后果

- 组合盘现在可在应用内切换中点宫头法与参考地点宫头法；参考地点是显式
  第三地点，默认中点法行为不变，启动参数与 LAP 只提供面板入口，没有
  新增命令行参数。
- 顶部栏多一个常驻“参考地点”按钮；所有盘种共享顶部栏，但该面板只影响
  组合盘。旧截图全部不再反映四按钮顶栏，本轮重拍相关截图。
- 参考地点没有城市库、预设列表或自动推导（如“初次见面地点”）；后续
  [ADR-0045](0045-app-composite-reference-presets.md) 增加了“取第一盘地点/
  取第二盘地点”两个预设按钮（不含城市库）。它只是
  经纬度输入。第二盘面板与参考地点面板都采用“已校验但排盘失败时保存
  设置并显示不可用”的口径。
- 本轮不实现比较盘、第二盘 JD 覆盖直接清除、关系盘相位过滤/搜索或第二盘
  宫头/上升单独展示；相应边界在 README、WESTERN、APP、LAP 与 AGENTS 中
  同步更新。

## 参考

- [APP.md](../APP.md)、[LAP.md](../LAP.md)、[WESTERN.md](../WESTERN.md)、
  [README.md](../../README.md)、[AGENTS.md](../../AGENTS.md)；
- [shell.hpp](../../app/src/shell.hpp)、[shell.cpp](../../app/src/shell.cpp)、
  [chart_input.hpp](../../app/src/chart_input.hpp)、
  [chart_input.cpp](../../app/src/chart_input.cpp)、
  [western_view_model.hpp](../../app/src/western_view_model.hpp)、
  [western_view_model.cpp](../../app/src/western_view_model.cpp)、
  [western_page.cpp](../../app/src/western_page.cpp)、
  [main.cpp](../../app/src/main.cpp)、[app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0040](0040-western-composite-reference-place.md)、
  [ADR-0038](0038-app-partner-input-panel.md)。
