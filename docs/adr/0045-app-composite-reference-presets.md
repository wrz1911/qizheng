# ADR-0045：应用组合盘参考地点预设

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：“组合盘宫头”面板增加“取第一盘地点”和
  “取第二盘地点”两个快捷按钮；点击会填入当前生效地点并选择参考地点法，
  仍由“应用”提交；`qizheng.app`、真实 LAP 与面板截图验证通过。
- 范围：组合盘宫头面板的参考地点输入快捷方式、面板布局与 LAP 对象；
  不改参考地点法的领域语义、面板尺寸、第一/第二盘面板或组合盘页
- 承接：[ADR-0040](0040-western-composite-reference-place.md)、
  [ADR-0041](0041-app-composite-reference-place.md)
- 说明：预设只是把已存在的两盘生效地点填入参考地点文本框，不引入城市
  库、第三份数据或自动提交。

## 背景

ADR-0041 的“组合盘宫头”面板只提供空的参考地点文本框，用户需要手工
复制第一盘或第二盘的经纬度。组合盘参考地点常被用来研究“在某一地点
重算宫头”，把当前两盘地点作为起点是常见用法；而项目没有城市库/地点
搜索数据，也不应为此引入未获许可的数据。面板在“应用/取消”右侧已有
可用空间，适合放两个显式预设。

## 决定

1. `CompositeInputCurrent` 增加 `first_location` 与 `second_location`
   字段，保存当前第一盘、第二盘在组合盘重建时实际生效的地点（第二盘
   未覆盖的坐标仍取第一盘）；它们不是用户可编辑的覆盖设置，只供预设读取。
   主程序在初始构建、第一盘提交、第二盘提交、第二盘 JD 清除与参考地点
   提交后刷新这两个字段。
2. 组合盘宫头面板在“应用”“取消”右侧增加两个 `Button`：
   - “取第一盘地点”（layout `first_preset_button`）
   - “取第二盘地点”（layout `second_preset_button`）
   面板打开时把 `CompositeInputCurrent` 的两处地点复制到
   `ShellState` 的 `composite_first_location`/`composite_second_location`。
3. 点击预设按钮是草稿操作：
   - 把参考地点纬度/经度文本框写入对应地点的四位小数文本（与面板预填
     格式一致）；
   - 把宫头方法草稿切换为“参考地点”（`composite_use_reference=true`）；
   - 清空面板错误，不关闭面板、不提交，也不修改已保存的参考地点；
   - 光标移到两个文本框末尾。焦点保持原状，预设按钮不进入 Tab 循环。
   用户仍需点击“应用”或回车才提交；点击“取消”或 `Esc` 丢弃草稿。
4. 预设读取的是打开面板时捕获的生效地点：切换盘种或修改第一/第二盘后
   重新打开面板即使用最新地点；如果第二盘坐标覆盖变化，第二盘预设随之
   更新。第一/第二盘面板、参考地点法领域计算、组合盘页与关系盘均不变。
5. LAP：组合盘宫头面板打开时新增
   `composite_input.preset.first`（名称“取第一盘地点”）与
   `composite_input.preset.second`（名称“取第二盘地点”）；`act` 点击
   与真实指针共用状态机，随后 `state.composite_input_method` 变为
   `reference_place`，两个 `composite_input.latitude`/`.longitude` 字段值
   更新，`state.composite_house_method`/`state.composite` 在点击应用前
   不变。
6. 测试：
   - `qizheng.app`：组合盘面板测试设置第一盘 39.9042/116.4074、第二盘
     31.2304/121.4737；点击第一预设得到两位四位小数文本并选中参考地点法，
     点击第二预设替换为第二盘地点；
   - 真实 LAP：以第一盘北京、第二盘上海启动；打开面板确认两个预设
     对象；点击第一预设 → `state.composite_input_method=reference_place`、
     字段 39.9042/116.4074，`state.composite_house_method` 仍为
     `midpoint`；应用后变为 `reference_place`、组合盘说明“参考地点
     39.90°,116.41°”；重开后点击第二预设 → 字段 31.2304/121.4737，应用后
     说明“参考地点 31.23°,121.47°”；在第二盘面板把第二盘经度改为
     120.0000 并应用，重开组合盘宫头面板点击第二预设 → 经度为 120.0000，
     应用后说明“参考地点 31.23°,120.00°”；真实快照核对带预设按钮的
     面板与默认值；
   - 原参考地点手工输入 LAP 脚本回归通过；领域测试不变。

## 后果

- 参考地点的起点可以从第一盘或第二盘当前生效地点一键带入，减少手工
  复制；预设仍显式经过“应用”，不会隐式改变组合盘。
- 预设只覆盖“取已有两盘地点”这一常见路径；城市库、可搜索地点列表、
  历史参考地点记忆与“取两盘地点中点”等仍待后续。
- 面板仍为 540×310，新增两个按钮位于原按钮右侧，不改变面板高度或其他
  面板布局；组合盘参考地点面板截图已重拍。
- 本轮不实现关系盘相位过滤/搜索、圆盘叠加第二盘宫头、比较盘、主限或
  太阳弧角；README、APP、LAP、WESTERN 与 AGENTS 的边界同步更新。

## 参考

- [APP.md](../APP.md)、[LAP.md](../LAP.md)、[WESTERN.md](../WESTERN.md)、
  [README.md](../../README.md)、[AGENTS.md](../../AGENTS.md)；
- [chart_input.hpp](../../app/src/chart_input.hpp)、
  [shell.hpp](../../app/src/shell.hpp)、[shell.cpp](../../app/src/shell.cpp)、
  [main.cpp](../../app/src/main.cpp)、[app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0041](0041-app-composite-reference-place.md)。
