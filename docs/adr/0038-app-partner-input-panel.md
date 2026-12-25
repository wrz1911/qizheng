# ADR-0038：应用第二盘输入面板

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：顶部新增“第二盘”按钮与固定 540×310 的第二盘
  输入面板；组合盘第二盘时刻/坐标支持面板填写、清空沿用第一盘与 JD
  覆盖；`qizheng.app` 纯逻辑测试与真实 LAP/截图验证通过。
- 范围：第二盘时刻/坐标输入、覆盖值保存与组合盘重建、LAP 投影；不改动
  第一盘 540×610 七字段面板或领域算法
- 承接：[ADR-0018](0018-in-app-time-location-input.md)、
  [ADR-0035](0035-western-relationship-domain.md)、
  [ADR-0036](0036-western-composite-domain.md)、
  [ADR-0037](0037-app-western-composite-chart.md)
- 说明：第二盘面板是独立的固定浮层，不是第二个页面或显示模式；仍保持
  每盘单一整页浅色界面。

> 后续：[ADR-0039](0039-app-western-relationship-chart.md) 接入关系盘后，
> 第二盘面板与 `PartnerSettings` 同时服务组合盘和关系盘；第二盘面板
> 提交同时重建组合盘与关系盘，并更新 `state.composite`/
> `state.relationship`。本 ADR 的第一盘面板、覆盖值与 JD 覆盖语义不变。
>
> 后续：[ADR-0043](0043-app-partner-clear-jd.md) 为 JD 时刻覆盖增加
> “沿用第一盘时刻”按钮，可直接清除 JD 时间覆盖并恢复跟随第一盘；本 ADR
> 的“留空保持 JD”默认语义仍保留。

## 背景

ADR-0037 已把组合盘接入应用，但第二盘只能由 `--partner-*` 启动参数给出；
第一盘面板固定 540×610、七个字段，再加入第二盘的时刻与经纬度会超出窗口
高度，并且第二盘不需要四柱用时、流年虚岁、返照/共享目标或昼夜等字段。
本轮为第二盘单独增加一个顶部入口与浮层，同时把“未填写的第二盘字段沿用
第一盘”从启动时的静态默认改为可随第一盘变化的实际跟随语义。

## 决定

1. 顶部栏在“时间/地点”按钮右侧增加 libliui `Button`“第二盘”（尺寸与
   其他顶部按钮一致）。打开固定 540×310 面板，布局为：第二盘时刻文本框 +
   UTC/UT1 分段、第二盘纬度文本框、第二盘经度文本框、说明行、错误/快捷键
   行，以及“应用”“取消”按钮。面板定位在“第二盘”按钮下方并限制在窗口
   边界内，不随盘面缩放。
2. 第二盘面板与盘种菜单、第一盘“时间/地点”面板互斥：打开其中一个会关闭
   其余浮层；点击面板外、取消或 `Esc` 关闭并丢弃草稿。面板打开时接管
   键盘，Tab/Shift+Tab 在三个文本字段间循环，回车应用。
3. 字段语义：
   - 第二盘时刻使用与第一盘相同的 `YYYY-MM-DDTHH:MM:SS` 民用时格式；
     时间基准分段只用于本面板填写的民用时，并记住选择；
   - 第二盘时刻填空：若当前第二盘时刻来自成对的原始 JD 覆盖值，则保持
     该 JD 值；否则清除第二盘时刻覆盖并沿用第一盘当前时刻；
   - 第二盘纬度/经度填空：清除对应坐标覆盖并沿用第一盘当前坐标；填写
     时校验有限性与范围（纬度 −90 < φ < 90，经度 −180…180）；
   - 错误显示“第二盘时刻格式无效：…”“第二盘时刻换算失败：…”“第二盘
     纬度格式无效…”“第二盘纬度超出范围…”“第二盘经度…”并保持面板打开，
     不改变已提交覆盖值。
4. 主程序保存 `PartnerSettings` 覆盖值（民用时/时间基准、成对 JD、纬度、
   经度）。有效第二盘请求由当前第一盘请求与覆盖值构造：
   - 未覆盖的时刻或坐标取**当前**第一盘对应值，因此修改第一盘后面板或
     启动时未覆盖的第二盘字段会跟随；
   - 显式覆盖字段在修改第一盘、切换盘种或修改第一盘面板时保持不变；
   - 两盘共用第一盘当前的宫制；第二盘时刻覆盖时显式换算 TT，未覆盖时
     沿用第一盘的 TDB/UT1/TT。
5. 提交第二盘面板只校验并保存第二盘覆盖值，再重建组合盘视图与
   `state.composite`，不重建第一盘视图；组合盘构建失败（例如第二盘
   Placidus 在极区不可定义）时覆盖值仍保存、组合盘页显示不可用。第一盘
   面板提交时按当前覆盖值重新构造第二盘请求，再重建组合盘（以及其余
   既有视图）。
6. 第二盘面板暂不提供直接清除“命令行 JD 时刻覆盖”的按钮：打开面板时
   时刻字段为空并标注“JD 覆盖；留空保持”，留空应用保持 JD，填写民用时
   才覆盖。要恢复沿用第一盘，可在启动时不提供 `--partner-jd-*`，或填写
   第一盘对应的民用时（第一盘使用 UTC/UT1 民用时输入时）。该边界写入
   APP/WESTERN 文档。
7. LAP 新增 `topbar.partner`、`partner_input.time`/`.latitude`/
   `.longitude`/`.basis.utc`/`.basis.ut1`/`.apply`/`.close` 对象，以及
   `state.partner_open`、`state.partner_input_error`、
   `state.partner_input_focus`、`state.partner_time_basis`、
   `state.partner_time_jd_override`、`state.partner_time_text`、
   `state.partner_latitude`、`state.partner_longitude` 状态；覆盖值为
   显式覆盖文本而非生效值。七盘种菜单、`chart_menu.composite` 与
   `state.composite` 保持不变。
8. 测试：
   - `qizheng.app` 核对 `parse_partner_input` 的合法/留空/非法时刻与
     坐标用例；第二盘面板打开预填、三字段焦点与 Tab 循环、文本插入/
     退格、UTC/UT1 分段、应用/回车、取消、`Esc`、外部点击、与第一盘面板
     及盘种菜单/盘种选择互斥，以及 JD 覆盖预填；
   - 真实 LAP：从 `--chart-kind composite`（第二盘默认跟随第一盘）打开
     第二盘面板填写时刻/坐标，核对两盘 UT1/地点、覆盖值状态；修改第一盘
     时显式覆盖保持；清空三个字段后恢复跟随并在第一盘再次变化时跟随；
     非法时刻/纬度显示对应错误并保持面板；`Esc` 取消不改状态；以
     `--partner-jd-*` 启动时留空应用保持 JD、填写民用时覆盖；
   - 重拍顶部七盘种菜单、第一盘输入面板、组合盘页与第二盘面板截图。

## 后果

- 组合盘的第二盘可在应用内编辑，启动参数继续作为初始覆盖值；第一盘面板
  保持 540×610、七字段不变。
- 关系盘应用页已由 [ADR-0039](0039-app-western-relationship-chart.md)
  接入，并复用本 ADR 的第二盘面板与 `PartnerInputCurrent`；第二盘面板
  提交因此同时重建组合盘与关系盘。关系盘页面、互落宫位与跨盘相位由
  ADR-0039 定义。
- JD 覆盖在第二盘面板中只能被民用时覆盖，不能直接恢复沿用第一盘；
  这保留了原始 JD 精度且避免空值与“保持 JD”语义冲突，但需要未来界面
  设计（例如“沿用第一盘”按钮）来补齐。
- 切换盘种或修改第一盘不再影响已显式保存的第二盘字段；未覆盖字段保持
  动态跟随，避免组合盘的第二盘滞留旧的第一盘值。

## 参考

- [APP.md](../APP.md)、[LAP.md](../LAP.md)、[WESTERN.md](../WESTERN.md)、
  [README.md](../../README.md)、[AGENTS.md](../../AGENTS.md)；
- [shell.hpp](../../app/src/shell.hpp)、[shell.cpp](../../app/src/shell.cpp)、
  [chart_input.hpp](../../app/src/chart_input.hpp)、
  [chart_input.cpp](../../app/src/chart_input.cpp)、
  [main.cpp](../../app/src/main.cpp)、[app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0037](0037-app-western-composite-chart.md)、
  [ADR-0018](0018-in-app-time-location-input.md)。
