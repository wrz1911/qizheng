# ADR-0043：应用清除第二盘 JD 时刻覆盖

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：第二盘面板在时刻来自命令行原始 JD 时显示
  “沿用第一盘时刻”按钮；点击即清除第二盘时间覆盖并恢复跟随第一盘，
  保留坐标覆盖与已打开的面板；`qizheng.app` 与真实 LAP/截图验证通过。
- 范围：第二盘面板的 JD 时刻清除、主程序重建流程、LAP 对象与文档；
  不改第一盘面板、组合盘宫头面板、领域算法或其他盘种
- 承接：[ADR-0038](0038-app-partner-input-panel.md)、
  [ADR-0037](0037-app-western-composite-chart.md)、
  [ADR-0039](0039-app-western-relationship-chart.md)
- 说明：按钮名为“沿用第一盘时刻”，是第二盘面板内的一个动作，不是新的
  面板、复选框或显示模式。

## 背景

ADR-0038 为保留成对 `--partner-jd-tdb`/`--partner-jd-ut1` 的原始 JD 精度，
约定面板时刻留空时“保持 JD 覆盖”，只有填写民用时才能覆盖。副作用是
一旦以 `--partner-jd-*` 启动，就无法在应用内把第二盘时刻改回“沿用第一盘”；
用户只能重启应用或填写第一盘对应的民用时。ADR-0038 把“直接清除 JD 覆盖”
列为待补齐的界面边界。

## 决定

1. 第二盘面板在打开时若 `state.partner_time_jd_override` 为真（当前第二盘
   时刻来自命令行原始 JD 覆盖），在“应用”“取消”右侧显示第三个
   `Button`“沿用第一盘时刻”（位于面板 `x+244, y+254`，140×36）；不是
   JD 覆盖时该按钮不绘制。说明行改为“当前第二盘时刻为命令行 JD 覆盖值；
   填写民用时覆盖，或点‘沿用第一盘时刻’。”
2. 点击该按钮触发独立请求（`ShellState::partner_clear_jd_requested`），
   由主程序 `apply_partner_clear_jd` 立即处理：
   - 清除第二盘时间覆盖：`PartnerSettings::civil_time`、`jd_tdb`、
     `jd_ut1` 全部复位，第二盘时刻改为跟随第一盘当前时刻；
   - 保留第二盘的纬度/经度覆盖，第一盘面板、参考地点、宫制与其他设置
     不变；
   - 重建第二盘请求、组合盘与关系盘视图，更新
     `partner_input_current`、`state.composite`/`state.relationship` 与
     shell 视图指针，并令 `state.partner_time_jd_override=false`；
   - 面板保持打开，清空时刻文本框与错误信息，按钮随即隐藏；此后该面板的
     空时刻与 ADR-0038 的普通留空语义一致（清空民用时覆盖、沿用第一盘）。
   - 若用户在点击前已在时刻框输入未提交的民用时草稿，该草稿被丢弃；
     按钮语义是明确的“改用第一盘时刻”，不会同时提交其它草稿字段。
3. 不新增命令行选项、不改变第一盘与第二盘共用宫制；`PartnerSettings`
   仍以 `std::optional` 区分未覆盖与覆盖值，没有新增“已清除”状态。
4. LAP：
   - 仅当第二盘面板打开且 JD 覆盖有效时投影
     `partner_input.clear_jd`（button，名称“沿用第一盘时刻”）；
   - `act` 点击与真实指针共用 `handle_shell_pointer`，随后主程序调用
     `apply_partner_clear_jd`；`render.snapshot`/`observe.snapshot` 在下一次
     绘制后反映按钮消失与 `state.partner_time_jd_override=false`。
5. 测试：
   - `qizheng.app`：JD 覆盖预填后点击 `clear_button` 设置请求并保持面板
     打开；其余 `partner_input` 校验与交互不变；
   - 真实 LAP：以 `--partner-jd-tdb 2457800.5 --partner-jd-ut1 2457800.5`
     与第二盘上海经纬度启动，初始组合盘第二盘时间为 `2017-02-16 00:00:00`；
     打开第二盘面板后 `state.partner_time_jd_override=true`、存在
     `partner_input.clear_jd`；点击后覆盖变为 `false`、按钮消失、面板
     保持打开、时刻框为空、第二盘时间在组合盘/关系盘都变为第一盘的
     `2025-08-01 04:00:00`，`state.partner_latitude`/
     `state.partner_longitude` 仍为 31.2304/121.4737；再点“应用”仍跟随
     第一盘；重开面板不再有清除按钮；填写民用时后正常覆盖，再清空并
     应用恢复跟随第一盘；
   - 真实快照核对带第三按钮的 JD 覆盖面板；旧的第二盘面板、组合盘、
     关系盘 LAP 回归保持通过。

## 后果

- ADR-0038 列出的“JD 覆盖只能由民用时覆盖”边界已关闭：第二盘面板现在
  可显式改用第一盘时刻，同时保留坐标覆盖；原始 JD 精度仍在未清除时保存。
- 清除动作立即生效且不关闭面板；不会弹出确认框，也不改变其他草稿字段。
- 本轮不实现第二盘坐标“沿用第一盘”逐项清除按钮（空坐标应用已可清除
  对应覆盖）、关系盘相位过滤/搜索、圆盘叠加第二盘宫头、比较盘或推运进阶；
  README、APP、WESTERN、LAP 与 AGENTS 的边界同步更新。

## 参考

- [APP.md](../APP.md)、[LAP.md](../LAP.md)、[WESTERN.md](../WESTERN.md)、
  [README.md](../../README.md)、[AGENTS.md](../../AGENTS.md)；
- [shell.hpp](../../app/src/shell.hpp)、[shell.cpp](../../app/src/shell.cpp)、
  [main.cpp](../../app/src/main.cpp)、[app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0038](0038-app-partner-input-panel.md)。
