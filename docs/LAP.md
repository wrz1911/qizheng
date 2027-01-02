# 应用 LAP 调试与观察接口

应用在启动时传入 `--agency SOCKET` 会创建一个
[libliui Agency Protocol（LAP）](https://github.com/wrz1911/libliui)
host 与 Unix socket。LAP 是开发/验收接口：不传 `--agency` 时应用不创建
host、World、定时 tick 或额外线程，正常界面与领域计算不受影响。

接入决定见 [ADR-0017](adr/0017-lap-debug-and-observation.md)。
四柱用时的面板接入见
[ADR-0020](adr/0020-app-four-pillars-integration.md) 与
[SIZHU.md](SIZHU.md)。
卦气与昼夜输入见
[ADR-0023](adr/0023-app-guaqi-and-day-night.md) 与
[SHENSHA.md](SHENSHA.md)。

## 构建依赖

启用 `QIZHENG_BUILD_APP` 后额外需要：

- libliui 的 `liblibliui_core.so`、`liblibliui_ui.so`、
  `liblibliui_agency.so`、`liblibliui_agency_host.so`、
  `liblibliui_canvas_agency.so` 与 `liblibliui_log.so`（libliui 上游在
  `4f08b77d` 基线起把日志总线下沉为独立共享库，`core`/`ui`/`canvas_agency`
  均公开依赖 `libliui_log`；见
  [ADR-0561](adr/0561-upstream-libliui-lap03-adaptation.md)）；
- `nlohmann_json`（LAP JSON 解析/输出）；
- `xkbcommon`（把 LAP 的 `key` 名称解析成 keysym）。

三者都只进入应用构建；默认领域构建与测试不依赖它们。许可记录见
[NOTICE.md](../NOTICE.md)。

## 启动与连接

从仓库根目录使用 libliui 的本地客户端（它会自动给应用加 `--agency`）：

```sh
# 启动、抓一份快照并截图，然后结束进程
../libliui/scripts/lap probe \
  --app build-app/app/qizheng_app \
  --capture /tmp/qizheng-lap.png --pretty

# 保留应用/World，供后续多步调用
../libliui/scripts/lap run \
  --app build-app/app/qizheng_app \
  --socket /tmp/qizheng-lap.sock \
  --pid-file /tmp/qizheng-lap.pid --pretty
```

从没有继承 Wayland 会话环境的工具 shell 启动时，需要显式提供
`XDG_RUNTIME_DIR`、`WAYLAND_DISPLAY`（本机为 `/run/user/1000` 与
`wayland-1`）以及必要时 `DBUS_SESSION_BUS_ADDRESS`。

关闭常驻实例：

```sh
../libliui/scripts/lap stop --pid-file /tmp/qizheng-lap.pid
```

## 能力

host 的 grant 提供：

`observe`、`act`、`input`、`command`、`render`。

没有提供 `atspi` 投影，也没有启用 `time` 能力。

## 语义对象与状态

每次绘制后，应用把当前界面投影到 CanvasAgency，节点位于
`qizheng:canvas` 下。坐标均为窗口内容逻辑像素：

| 节点 | 角色 | 动作 | 含义 |
|---|---|---|---|
| `qizheng:object:topbar.chart_kind` | button | `click` | 顶部“盘种”按钮；打开/收起盘种菜单 |
| `qizheng:object:topbar.time_location` | button | `click` | 顶部“时间/地点”按钮；打开/收起第一盘输入面板 |
| `qizheng:object:topbar.partner` | button | `click` | 顶部“第二盘”按钮；打开/收起第二盘输入面板 |
| `qizheng:object:topbar.composite_reference` | button | `click` | 顶部“参考地点”按钮；打开/收起组合盘宫头/参考地点面板 |
| `qizheng:object:topbar.transit_search` | button | `click` | 流年/推运/太阳弧页存在；顶部按钮名分别为“流年搜索”/“推运搜索”/“太阳弧搜索”；历史 ID 沿用 `transit_search`；打开/收起对应日期范围搜索面板 |
| `qizheng:object:topbar.relationship_filter` | button | `click` | 关系盘页存在；顶部“相位筛选”按钮；打开/收起跨盘相位筛选面板；其他盘种不创建该节点 |
| `qizheng:object:chart_menu.qizheng` | menu_item | `click` | 菜单展开时才存在；切到七政四余，当前项带 checked |
| `qizheng:object:chart_menu.western` | menu_item | `click` | 菜单展开时才存在；切到西洋占星，当前项带 checked |
| `qizheng:object:chart_menu.solar_return` | menu_item | `click` | 菜单展开时才存在；切到太阳返照，当前项带 checked |
| `qizheng:object:chart_menu.lunar_return` | menu_item | `click` | 菜单展开时才存在；切到太阴返照，当前项带 checked |
| `qizheng:object:chart_menu.transit` | menu_item | `click` | 菜单展开时才存在；切到流年，当前项带 checked |
| `qizheng:object:chart_menu.progression` | menu_item | `click` | 菜单展开时才存在；切到推运，当前项带 checked |
| `qizheng:object:chart_menu.composite` | menu_item | `click` | 菜单展开时才存在；切到组合盘，当前项带 checked |
| `qizheng:object:chart_menu.relationship` | menu_item | `click` | 菜单展开时才存在；切到关系盘，当前项带 checked |
| `qizheng:object:chart_menu.solar_arc` | menu_item | `click` | 菜单展开时才存在；切到太阳弧角，当前项带 checked |
| `qizheng:object:chart_menu.comparison` | menu_item | `click` | 菜单展开时才存在；切到比较盘，当前项带 checked |
| `qizheng:object:input.time` | text_field | `click` | 面板打开时才存在；星盘时刻文本，点击聚焦；字段内滚轮步进草稿 |
| `qizheng:object:input.local_time` | text_field | `click` | 面板打开时才存在；四柱用时（北京时间）文本；字段内滚轮步进草稿 |
| `qizheng:object:input.year_pillar` | text_field | `click` | 面板打开时才存在；显式年柱（如甲子或拼音）；留空沿用当前，四柱用时非空时忽略 |
| `qizheng:object:input.month_branch` | text_field | `click` | 面板打开时才存在；显式月支（如寅或拼音）；留空沿用当前，四柱用时非空时忽略 |
| `qizheng:object:input.hour_branch` | text_field | `click` | 面板打开时才存在；显式时支（如戌或拼音）；留空沿用当前，四柱用时非空时忽略 |
| `qizheng:object:input.year_pillar.prev` | button | `click` | 面板打开时才存在；显式年柱草稿减一，四柱用时非空时带 disabled |
| `qizheng:object:input.year_pillar.next` | button | `click` | 面板打开时才存在；显式年柱草稿加一，四柱用时非空时带 disabled |
| `qizheng:object:input.month_branch.prev` | button | `click` | 面板打开时才存在；显式月支草稿减一，四柱用时非空时带 disabled |
| `qizheng:object:input.month_branch.next` | button | `click` | 面板打开时才存在；显式月支草稿加一，四柱用时非空时带 disabled |
| `qizheng:object:input.hour_branch.prev` | button | `click` | 面板打开时才存在；显式时支草稿减一，四柱用时非空时带 disabled |
| `qizheng:object:input.hour_branch.next` | button | `click` | 面板打开时才存在；显式时支草稿加一，四柱用时非空时带 disabled |
| `qizheng:object:input.year_pillar.pick` | button | `click` | 打开年柱选择菜单；四柱用时非空时带 disabled |
| `qizheng:object:input.month_branch.pick` | button | `click` | 打开月支选择菜单；四柱用时非空时带 disabled |
| `qizheng:object:input.hour_branch.pick` | button | `click` | 打开时支选择菜单；四柱用时非空时带 disabled |
| `qizheng:object:input.picker.N` | menu_item | `click` | 选择菜单展开时才存在；N 为当前菜单的 0 起序号，点击写入对应年柱/月支/时支草稿；当前阶段由 state.input_picker 指示 |
| `qizheng:object:input.latitude` | text_field | `click` | 面板打开时才存在；纬度文本 |
| `qizheng:object:input.longitude` | text_field | `click` | 面板打开时才存在；经度文本 |
| `qizheng:object:input.flow_age` | text_field | `click` | 面板打开时才存在；流年虚岁文本（留空不标） |
| `qizheng:object:input.flow_now` | button | `click` | 面板打开时才存在；按当前本地年份与星盘出生年份把当前虚岁写入流年虚岁草稿并聚焦，不自动应用 |
| `qizheng:object:input.return_target` | text_field | `click` | 面板打开时才存在；返照目标时刻文本（留空取下一返照） |
| `qizheng:object:input.target_time` | text_field | `click` | 面板打开时才存在；流年/推运/太阳弧共享目标时刻文本（留空取星盘时刻） |
| `qizheng:object:input.basis.utc` | radio_button | `click` | 面板打开时才存在；时刻基准 UTC |
| `qizheng:object:input.basis.ut1` | radio_button | `click` | 面板打开时才存在；时刻基准 UT1 |
| `qizheng:object:input.house.placidus` | radio_button | `click` | 面板打开时才存在；西洋宫制 Placidus |
| `qizheng:object:input.house.whole_sign` | radio_button | `click` | 面板打开时才存在；西洋宫制整宫制 |
| `qizheng:object:input.day.day` | radio_button | `click` | 面板打开时才存在；卦气用昼生 |
| `qizheng:object:input.day.night` | radio_button | `click` | 面板打开时才存在；卦气用夜生 |
| `qizheng:object:input.apply` | button | `click` | 面板打开时才存在；提交草稿并重建七政、西洋本命、返照与流年视图 |
| `qizheng:object:input.close` | button | `click` | 面板打开时才存在；取消并关闭面板 |
| `qizheng:object:partner_input.time` | text_field | `click` | 第二盘面板打开时才存在；第二盘民用时刻文本 |
| `qizheng:object:partner_input.latitude` | text_field | `click` | 第二盘面板打开时才存在；第二盘纬度文本 |
| `qizheng:object:partner_input.longitude` | text_field | `click` | 第二盘面板打开时才存在；第二盘经度文本 |
| `qizheng:object:partner_input.basis.utc` | radio_button | `click` | 第二盘面板打开时才存在；第二盘民用时基准 UTC |
| `qizheng:object:partner_input.basis.ut1` | radio_button | `click` | 第二盘面板打开时才存在；第二盘民用时基准 UT1 |
| `qizheng:object:partner_input.apply` | button | `click` | 第二盘面板打开时才存在；提交第二盘覆盖值并重建组合盘与关系盘 |
| `qizheng:object:partner_input.close` | button | `click` | 第二盘面板打开时才存在；取消并关闭面板 |
| `qizheng:object:partner_input.clear_jd` | button | `click` | 第二盘面板打开且第二盘时刻为命令行 JD 覆盖值时才存在；立即清除第二盘时间覆盖并改用第一盘时刻（保留坐标覆盖与面板） |
| `qizheng:object:composite_input.method.midpoint` | radio_button | `click` | 组合盘宫头面板打开时才存在；选择中点宫头法 |
| `qizheng:object:composite_input.method.reference_place` | radio_button | `click` | 组合盘宫头面板打开时才存在；选择参考地点宫头法 |
| `qizheng:object:composite_input.latitude` | text_field | `click` | 组合盘宫头面板打开时才存在；参考地点纬度文本 |
| `qizheng:object:composite_input.longitude` | text_field | `click` | 组合盘宫头面板打开时才存在；参考地点经度文本 |
| `qizheng:object:composite_input.preset.first` | button | `click` | 组合盘宫头面板打开时才存在；把参考地点填为第一盘生效地点并切到参考地点法（草稿，不提交） |
| `qizheng:object:composite_input.preset.second` | button | `click` | 组合盘宫头面板打开时才存在；把参考地点填为第二盘生效地点并切到参考地点法（草稿，不提交） |
| `qizheng:object:composite_input.apply` | button | `click` | 组合盘宫头面板打开时才存在；提交方法/参考地点并重建组合盘 |
| `qizheng:object:composite_input.close` | button | `click` | 组合盘宫头面板打开时才存在；取消并关闭面板 |
| `qizheng:object:transit_search.start` | text_field | `click` | 搜索面板打开时才存在；起始时刻文本 |
| `qizheng:object:transit_search.end` | text_field | `click` | 搜索面板打开时才存在；结束时刻文本 |
| `qizheng:object:transit_search.body.sun` | radio_button | `click` | 搜索面板打开时才存在；流年/推运/太阳弧星体太阳 |
| `qizheng:object:transit_search.body.moon` | radio_button | `click` | 搜索面板打开时才存在；流年/推运/太阳弧星体月亮 |
| `qizheng:object:transit_search.body.mercury` | radio_button | `click` | 搜索面板打开时才存在；流年/推运/太阳弧星体水星 |
| `qizheng:object:transit_search.body.venus` | radio_button | `click` | 搜索面板打开时才存在；流年/推运/太阳弧星体金星 |
| `qizheng:object:transit_search.body.mars` | radio_button | `click` | 搜索面板打开时才存在；流年/推运/太阳弧星体火星 |
| `qizheng:object:transit_search.body.jupiter` | radio_button | `click` | 搜索面板打开时才存在；流年/推运/太阳弧星体木星 |
| `qizheng:object:transit_search.body.saturn` | radio_button | `click` | 搜索面板打开时才存在；流年/推运/太阳弧星体土星 |
| `qizheng:object:transit_search.body.uranus` | radio_button | `click` | 搜索面板打开时才存在；流年/推运/太阳弧星体天王星 |
| `qizheng:object:transit_search.body.neptune` | radio_button | `click` | 搜索面板打开时才存在；流年/推运/太阳弧星体海王星 |
| `qizheng:object:transit_search.body.pluto` | radio_button | `click` | 搜索面板打开时才存在；流年/推运/太阳弧星体冥王星 |
| `qizheng:object:transit_search.apply` | button | `click` | 搜索面板打开时才存在；按草稿搜索 |
| `qizheng:object:transit_search.prev` | button | `click` | 搜索面板打开时才存在；上一页；首页时带 disabled 标志 |
| `qizheng:object:transit_search.next` | button | `click` | 搜索面板打开时才存在；下一页；末页时带 disabled 标志 |
| `qizheng:object:transit_search.close` | button | `click` | 搜索面板打开时才存在；取消并关闭面板 |
| `qizheng:object:relationship_filter.aspect.all` | radio_button | `click` | 关系盘相位筛选面板打开时才存在；相位分组草稿“全部”；当前项带 checked |
| `qizheng:object:relationship_filter.aspect.hard` | radio_button | `click` | 同上；相位分组草稿“合冲刑”（合相/冲相/刑相） |
| `qizheng:object:relationship_filter.aspect.soft` | radio_button | `click` | 同上；相位分组草稿“六合拱”（六合/拱相） |
| `qizheng:object:relationship_filter.body.all` | radio_button | `click` | 同上；星体草稿“全部”（不限星体） |
| `qizheng:object:relationship_filter.body.sun` | radio_button | `click` | 同上；星体草稿“日”（匹配跨盘相位任一侧） |
| `qizheng:object:relationship_filter.body.moon` | radio_button | `click` | 同上；星体草稿“月” |
| `qizheng:object:relationship_filter.body.mercury` | radio_button | `click` | 同上；星体草稿“水” |
| `qizheng:object:relationship_filter.body.venus` | radio_button | `click` | 同上；星体草稿“金” |
| `qizheng:object:relationship_filter.body.mars` | radio_button | `click` | 同上；星体草稿“火” |
| `qizheng:object:relationship_filter.body.jupiter` | radio_button | `click` | 同上；星体草稿“木” |
| `qizheng:object:relationship_filter.body.saturn` | radio_button | `click` | 同上；星体草稿“土” |
| `qizheng:object:relationship_filter.body.uranus` | radio_button | `click` | 同上；星体草稿“天” |
| `qizheng:object:relationship_filter.body.neptune` | radio_button | `click` | 同上；星体草稿“海” |
| `qizheng:object:relationship_filter.body.pluto` | radio_button | `click` | 同上；星体草稿“冥” |
| `qizheng:object:relationship_filter.apply` | button | `click` | 关系盘相位筛选面板打开时才存在；请求按草稿重建关系盘，面板随后关闭 |
| `qizheng:object:relationship_filter.close` | button | `click` | 关系盘相位筛选面板打开时才存在；取消并关闭面板 |

状态节点：

| 节点 | 含义 |
|---|---|
| `state.chart_kind` | `qizheng`、`western`、`solar-return`、`lunar-return`、`transit`、`progression`、`composite`、`relationship`、`solar-arc` 或 `comparison` |
| `state.chart_kind_label` | 当前盘种中文名 |
| `state.menu_open` | 盘种菜单是否展开 |
| `state.wheel_tip` | 七政/西洋（含比较盘双列）星曜圆点、西洋单/双轮与比较盘双列星名标签、西洋与比较盘双列星座带/宫位环、西洋与比较盘双列升/中天标记、西洋与比较盘双列中心摘要、西洋与比较盘双列相位线、七政星名标签、星格外环、神煞环、流年神煞环、大限起岁环、大限年格行限、二十八宿带、十二宫环标签与中心摘要点击提示文本；空表示无提示 |
| `state.input_open` | 时间/地点面板是否展开 |
| `state.input_error` | 提交校验/换算错误；空字符串表示无错误 |
| `state.input_focus` | 文本框焦点：`none`、`time`、`local_time`、`year_pillar`、`month_branch`、`hour_branch`、`latitude`、`longitude`、`flow_age`、`return_target`、`target_time` |
| `state.input_picker` | 干支选择菜单状态：`none`、`year_stem`、`year_branch`、`month_branch` 或 `hour_branch` |
| `state.input_time_basis` | 面板当前选中的 UTC/UT1（草稿选择） |
| `state.input_house_system` | 面板/输入草稿宫制规范 id（与 `state.house_system` 同一取值集合；面板选择器仍只提供 Placidus/整宫制，CLI 可设置其余宫制） |
| `state.input_day_birth` | 面板当前选中的昼夜（草稿选择）：`day`/`night` |
| `state.partner_open` | 第二盘面板是否展开 |
| `state.partner_input_error` | 第二盘提交校验/换算错误；空字符串表示无错误 |
| `state.partner_input_focus` | 第二盘文本框焦点：`none`、`time`、`latitude`、`longitude` |
| `state.partner_time_basis` | 第二盘面板当前选中的 UTC/UT1（草稿选择） |
| `state.partner_time_jd_override` | 打开第二盘面板时第二盘时刻是否来自命令行 JD 覆盖值 |
| `state.partner_time_text` | 当前第二盘覆盖时刻文本（民用时；空表示沿用第一盘或 JD 覆盖） |
| `state.partner_latitude` | 当前第二盘覆盖纬度文本（四位小数；空表示沿用第一盘） |
| `state.partner_longitude` | 当前第二盘覆盖经度文本（四位小数；空表示沿用第一盘） |
| `state.composite_panel_open` | 组合盘宫头/参考地点面板是否展开 |
| `state.composite_input_error` | 组合盘宫头提交校验错误；空字符串表示无错误 |
| `state.composite_input_focus` | 组合盘宫头文本框焦点：`none`、`latitude`、`longitude` |
| `state.composite_input_method` | 组合盘宫头面板草稿选择：`midpoint`/`reference_place` |
| `state.composite_house_method` | 已提交的组合盘宫头法：`midpoint`/`reference_place` |
| `state.composite_reference_latitude` | 已提交的参考地点纬度文本（四位小数；空表示未保存） |
| `state.composite_reference_longitude` | 已提交的参考地点经度文本（四位小数；空表示未保存） |
| `state.transit_search_open` | 搜索面板是否展开 |
| `state.transit_search_mode` | 当前搜索模式：`transit`、`progression`、`solar_arc` 或非搜索页的 `none` |
| `state.transit_search_error` | 搜索草稿校验/换算/搜索错误；空字符串表示无错误 |
| `state.transit_search_focus` | 搜索文本框焦点：`none`、`start`、`end` |
| `state.transit_search_body` | 搜索分段当前选中的星体序号（0 起，日到冥） |
| `state.transit_search_page` | 当前结果页，如 `1/8`；尚无结果或零事件时为空 |
| `state.transit_search` | 当前页模式已提交结果的摘要与全部事件行；以“；”连接，无匹配结果时为空 |
| `state.has_civil_time` | 当前已提交输入是否带民用时文本 |
| `state.time_text` | 已提交民用时文本（`YYYY-MM-DD HH:MM:SS`） |
| `state.time_basis` | 已提交时间基准：`utc`/`ut1` |
| `state.latitude` | 已提交纬度（四位小数） |
| `state.longitude` | 已提交经度（四位小数） |
| `state.house_system` | 已提交宫制规范 id：`placidus`、`whole_sign`、`porphyry`、`equal`、`alcabitius`、`campanus`、`regiomontanus`、`koch`、`equal_mc`、`morinus`、`topocentric`、`vehlow`、`meridian`、`pullen_sd`、`pullen_sr`、`sripati`、`krusinski`、`savard_a`、`carter`、`apc`、`natural_gradient`、`horizontal`、`sunshine_treindl` 或 `sunshine_makransky`（默认 `placidus`；对应 `--house-system` 全部 24 种） |
| `state.day_birth` | 已提交昼夜：`day`/`night` |
| `state.local_time_text` | 已提交四柱用时文本；空表示沿用显式年/月/时柱 |
| `state.four_pillars_active` | 四柱用时是否正在驱动七政年/月/时柱 |
| `state.four_pillars` | 当前四柱（`甲子 丙寅 …`）；未启用时为空 |
| `state.pillars_shensha_bridge` | 四柱历法层桥接的神煞摘要（`四柱神煞桥接 · <年柱>年 <月支>月 <时支>时 · 99 表`）；未启用四柱用时或桥接失败时为空（ADR-0559） |
| `state.pillars_shensha_bridge_list` | 四柱神煞桥接 6 条文本（桥接输入、空亡孤虚、四煞、隔角、十二长生两行，以 ` · ` 连接）；未启用或失败时为空 |
| `state.pillars_huayao_bridge` | 四柱历法层桥接的化曜摘要（`四柱化曜桥接 · <年柱>年 <月支>月 · 命宫 <支>`，命宫支取命盘 `life.palace`）；未启用四柱用时或失败时为空（ADR-0559） |
| `state.pillars_huayao_bridge_list` | 四柱化曜桥接 5 条文本（桥接输入与科甲、寿元、禄元、马元，以 ` · ` 连接）；未启用或失败时为空 |
| `state.rule_subtitle` | 当前七政规则摘要（`显式 …` 或 `四柱 …`） |
| `state.guaqi` | 当前七政卦气摘要（如 `昼生 · 乾·亥 → 日宫卯 → 逆8步 → 壬 → 禄亥`） |
| `state.life_self` | 命宫与身宫宫度摘要（`命宫 宫支 · 宫主 X · 度主 Y · 身宫 宫支 · 宫主 X · 度主 Y`）；视图不可用或计算失败时为空 |
| `state.life_self_list` | 命宫、身宫两条完整文本（`命宫/身宫 宫支 阴阳 宫主 X 度主 Y 宿度 古度`，以 ` · ` 连接）；视图不可用或计算失败时为空 |
| `state.wuxing_relations` | 命宫五行与恩用仇难摘要（`命宫 宫支 五行 · 恩 … · 用 … · 仇 … · 难 …`；午/未命宫记作太阳/太阴）；视图不可用或计算失败时为空 |
| `state.wuxing_relations_list` | 恩、用、仇、难四条完整文本（`关系名 星曜…`，星曜以 `、` 连接，以 ` · ` 连接）；视图不可用或计算失败时为空 |
| `state.dian` | 七政升殿摘要（`升殿 N 曜` 或 `无升殿`）；视图不可用或计算失败时为空 |
| `state.dian_list` | 升殿条目（`星曜单字 宿名`，按 `ChartBody` 顺序，以 ` · ` 连接）；无升殿或视图不可用时为空 |
| `state.star_patterns` | 当前七政命盘命中的星格名（应用传入已提交月支、昼夜与活动年柱，月相取命盘日月黄经差，年支神煞取 GoodStar 神煞表），按规则表顺序以 `、` 连接；无命中或七政视图不可用时为空 |
| `state.star_pattern_natures` | 与 `state.star_patterns` 同序的吉/忌/未分，以 `、` 连接；无命中或七政视图不可用时为空 |
| `state.star_pattern_summary` | 当前七政星格左栏分组摘要，按吉格/忌格/未分分行，行间以换行连接；无命中时为无命中文本，七政视图不可用时为空 |
| `state.modern_mansion_starts` | 七政视图现代 360° 宿度（标准今距星）的 28 个起点黄经（度，三位小数，以 `, ` 分隔）；星历/地球定向失败或视图不可用时为空 |
| `state.modern_mansions` | 十一曜的现代 360° 宿度，每曜一行“星名 宿名 入宿度”（两位小数，如 `日 角 1.23`）；紫气等无实测黄经或该曜计算失败为 `—`；现代宿度不可用或视图不可用时为空 |
| `state.flow_age` | 已应用的当前流年虚岁；未选择时为空字符串 |
| `state.current_date` | 七政视图重建时的本机本地公历日期（`YYYY-MM-DD`）；未提供当前本地日期时为空 |
| `state.current_lunar` | 同一日期的农历文本（如 `农历丙午年十一月十八`）；未提供当前日期或转换失败时为空 |
| `state.current_year_pillar` | 按同一当前本地日期由 `four_pillars` 求得的年柱（如 `丙午`）；年柱以立春为界，可能与农历年不同；未提供当前日期或四柱失败时为空 |
| `state.current_lunar_month_day` | 同一当前日期的农历月日（如 `十一月十八`），是 `state.current_lunar` 的后缀；未提供当前日期或转换失败时为空 |
| `state.current_age` | 视图重建时的当前虚岁（当前本地年份 − 星盘 UT1 出生年份 + 1）；当前日期或出生年份缺失、或结果小于 1 时为空 |
| `state.current_limits` | 当前虚岁的限文本，按“童限、小限、月限、飞限”顺序以 ` · ` 连接；缺项省略，全部为空时为空 |
| `state.flow_year` | 已应用流年的年柱（如 `戊寅`）；未选择时为空 |
| `state.flow_limit_house` | 当前流年虚岁所在的大限宫名（如 `相貌`）；未选择时为空 |
| `state.flow_child_limit` | 当前流年虚岁的童限宫（如 `童限 戌`）；未选择或超过童限止岁时为空 |
| `state.flow_small_limit` | 当前流年虚岁的小限宫（如 `小限 午`）；未选择时为空 |
| `state.flow_month_limit` | 当前虚岁等于流年虚岁时按当前农历月求得的月限宫（如 `月限 午`）；其他流年虚岁或未选择时为空 |
| `state.flow_fly_limit` | 当前流年虚岁的飞限宫（如 `飞限 酉` 或 `飞限 酉、戌 各半年`）；未选择时为空 |
| `state.flow_shensha` | 当前流年十二神煞按子至亥排列，如 `吊客 子 · 病符 丑 · … · 天德 亥`；未选择时为空 |
| `state.flow_after_shensha` | 当前流年驾后七神煞按有标签的宫支排列，如 `丑 红鸾 · 寅 披头 · … · 申 血刃、浮沉、解神`；未选择时为空 |
| `state.flow_extra_shensha` | 当前流年补全年支 19 项神煞按有标签的宫支排列，如 `子 灾杀 · 丑 寡宿、天杀 · … · 亥 劫杀`；未选择时为空 |
| `state.flow_aux_shensha` | 当前流年年干/甲子六项神煞按有标签的宫支排列，如 `子 游奕 · 丑 天乙 · 巳 禄勋 · 午 天厨、羊刃、擎天`；未选择时为空 |
| `state.return_target_text` | 已提交的返照目标时刻文本；空表示取下一返照 |
| `state.target_time_text` | 已提交的流年/推运/太阳弧目标时刻文本；空表示取星盘时刻 |
| `state.solar_return` | 太阳返照信息（本命/返照/目标/相差/说明）；不可用时为空 |
| `state.lunar_return` | 太阴返照信息（本命/返照/目标/相差/说明）；不可用时为空 |
| `state.transit` | 流年信息（本命/流年/流年上升/流年中天/留空说明）；不可用时为空 |
| `state.mundane_chart` | 天象单盘信息（`天象单盘 · 宫制 · UT1 民用时 · 地点`）；不可用时为空 |
| `state.mundane_chart_bodies` | 天象单盘十曜（`星体名 星座度数 宫位`，以 ` · ` 连接）；不可用时为空 |
| `state.mundane_chart_aspects` | 天象单盘星体间相位文本，以 ` · ` 连接；不可用时为空 |
| `state.progression` | 推运信息（本命/目标/推运/年龄/留空说明）；不可用时为空 |
| `state.tertiary_progression` | 三限推运（T I）信息（本命/目标/推运/月数/本命福点/留空说明）；视图不可用时为空 |
| `state.tertiary_progression_aspects` | 三限推运→本命跨盘相位文本，以 ` · ` 连接；无相位或视图不可用时为空 |
| `state.tertiary_ii_progression` | 三限 T II/minor 推运信息（本命/目标/推运/年数/本命福点/留空说明）；视图不可用时为空 |
| `state.tertiary_ii_progression_aspects` | 三限 T II/minor 推运→本命跨盘相位文本，以 ` · ` 连接；无相位或视图不可用时为空 |
| `state.primary_directions` | 主限方向族汇总（角度/星对/黄道平行/宫头/联合/世界/世界反平行/赫尔墨斯点/辅助点/映点/宫头映点/月虚点（真交点）/恒星/中点/扩展中点，各为 `标签 N 条 · 直接弧 min°–max°`，以 ` · ` 连接）；主限视图不可用时为空 |
| `state.primary_angle_directions` | 主限四角方向 40 条逐条文本（`日→中天 直接 … 逆向 …`，以 ` · ` 连接）；主限视图不可用时为空 |
| `state.primary_angle_years` | 主限四角方向 40 条按时间键换算的年数与符号 TDB 日期（`日→中天 直接 X.XXX 年（JD N.NNN） 逆向 Y.YYY 年（JD M.MMM）`，逆向年数非负，以 ` · ` 连接）；主限视图不可用时为空 |
| `state.primary_direction_options` | 主限选项回显（时间键名称 · 年速率 · 回归年天数 · 坐标口径，如 `Ptolemy 键 · 1.000000°/年 · 365.2422 天/年 · 实际位置`；Naibod 为 `Naibod 键 · 0.985647°/年 · …`，Cardan 为 `Cardan 键 · 0.986667°/年 · …`，其他速率为 `自定义速率`）；主限视图不可用时为空 |
| `state.regiomontanus_directions` | Regiomontanus 极球法星体间主限摘要（`十曜 · 90 条 Regiomontanus 极球法主限弧`）；视图不可用时为空 |
| `state.regiomontanus_directions_list` | Regiomontanus 极球法星体间主限 90 条文本（`太阳→月亮 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.regiomontanus_cusp_directions` | Regiomontanus 极球法十曜至十二宫头主限摘要（`十曜 · 12 宫头 · 120 条 Regiomontanus 极球法主限方向`）；视图不可用时为空 |
| `state.regiomontanus_cusp_directions_list` | Regiomontanus 极球法十曜至十二宫头主限 120 条文本（`太阳→第1宫 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.regiomontanus_lunar_point_directions` | Regiomontanus 极球法十曜至六月球虚点主限摘要（`十曜 · 6 月球虚点 · 60 条 Regiomontanus 极球法主限弧`）；视图不可用时为空 |
| `state.regiomontanus_lunar_point_directions_list` | Regiomontanus 极球法十曜至六月球虚点主限 60 条文本（`太阳→北交点 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.regiomontanus_antiscion_directions` | Regiomontanus 极球法十曜至十曜映点与对映点主限摘要（`十曜 · 20 映点 · 200 条 Regiomontanus 极球法主限弧`）；视图不可用时为空 |
| `state.regiomontanus_antiscion_directions_list` | Regiomontanus 极球法十曜至十曜映点与对映点主限 200 条文本（`太阳→太阳 映点 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.regiomontanus_house_cusp_antiscion_directions` | Regiomontanus 极球法十曜至十二宫头映点与对映点主限摘要（`十曜 · 24 宫头映点 · 240 条 Regiomontanus 极球法主限弧`）；视图不可用时为空 |
| `state.regiomontanus_house_cusp_antiscion_directions_list` | Regiomontanus 极球法十曜至十二宫头映点与对映点主限 240 条文本（`太阳→第1宫 映点 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.regiomontanus_lot_directions` | Regiomontanus 极球法十曜至七赫尔墨斯点主限摘要（`十曜 · 7 赫尔墨斯点 · 70 条 Regiomontanus 极球法主限弧`）；视图不可用时为空 |
| `state.regiomontanus_lot_directions_list` | Regiomontanus 极球法十曜至七赫尔墨斯点主限 70 条文本（`太阳→福点 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.regiomontanus_auxiliary_point_directions` | Regiomontanus 极球法十曜至四辅助点主限摘要（`十曜 · 4 辅助点 · 40 条 Regiomontanus 极球法主限弧`）；视图不可用时为空 |
| `state.regiomontanus_auxiliary_point_directions_list` | Regiomontanus 极球法十曜至四辅助点主限 40 条文本（`太阳→宿命点 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.regiomontanus_midpoint_directions` | Regiomontanus 极球法十曜至本命中点主限摘要（`十曜 · 66 对中点 · 1320 条 Regiomontanus 极球法主限弧`）；视图不可用时为空 |
| `state.regiomontanus_midpoint_directions_list` | Regiomontanus 极球法十曜至本命中点主限 1320 条文本（`太阳→太阳/月亮 直接 …° … 年 逆向 …° … 年`，对点条目标记 ` 对点`，以 ` · ` 连接）；视图不可用时为空 |
| `state.regiomontanus_extended_midpoint_directions` | Regiomontanus 极球法十曜至扩展中点主限摘要（`十曜 · 171 对扩展中点 · 3420 条 Regiomontanus 极球法主限弧`）；视图不可用时为空 |
| `state.regiomontanus_extended_midpoint_directions_list` | Regiomontanus 极球法十曜至扩展中点主限 3420 条文本（`太阳→太阳/月亮 直接 …° … 年 逆向 …° … 年`，对点条目标记 ` 对点`，以 ` · ` 连接）；视图不可用时为空 |
| `state.regiomontanus_fixed_star_directions` | Regiomontanus 极球法十曜至固定恒星主限摘要（`十曜 · 60 固定恒星 · N 条 Regiomontanus 极球法主限弧`，N 为实际条数）；视图不可用时为空 |
| `state.regiomontanus_fixed_star_directions_list` | Regiomontanus 极球法十曜至固定恒星主限 N 条文本（`太阳→Achernar 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.regiomontanus_fixed_star_lot_directions` | Regiomontanus 极球法固定恒星至七赫尔墨斯点主限摘要（`60 固定恒星 · 7 赫尔墨斯点 · N 条 Regiomontanus 极球法主限弧`，N 为实际条数）；视图不可用时为空 |
| `state.regiomontanus_fixed_star_lot_directions_list` | Regiomontanus 极球法固定恒星至七赫尔墨斯点主限 N 条文本（`Achernar→福点 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.regiomontanus_fixed_star_auxiliary_point_directions` | Regiomontanus 极球法固定恒星至四辅助点主限摘要（`60 固定恒星 · 4 辅助点 · N 条 Regiomontanus 极球法主限弧`，N 为实际条数）；视图不可用时为空 |
| `state.regiomontanus_fixed_star_auxiliary_point_directions_list` | Regiomontanus 极球法固定恒星至四辅助点主限 N 条文本（`Achernar→宿命点 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.meridian_directions` | Meridian 子午法星体间主限摘要（`十曜 · 90 条 Meridian 主限弧`）；视图不可用时为空 |
| `state.meridian_directions_list` | Meridian 子午法星体间主限 90 条文本（`太阳→月亮 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.topocentric_directions` | Topocentric 可变斜升圈法星体间主限摘要（`十曜 · 90 条 Topocentric 主限弧`）；视图不可用时为空 |
| `state.topocentric_directions_list` | Topocentric 可变斜升圈法星体间主限 90 条文本（格式同上，以 ` · ` 连接）；视图不可用时为空 |
| `state.koch_directions` | Koch 斜升/斜降圈法星体间主限摘要（`十曜 · 90 条 Koch 主限弧`）；视图不可用时为空 |
| `state.koch_directions_list` | Koch 斜升/斜降圈法星体间主限 90 条文本（格式同上，以 ` · ` 连接）；视图不可用时为空 |
| `state.true_solar_arc_directions` | 真太阳弧时间键主限摘要（`十曜 · 90 条主限真太阳弧方向`）；视图不可用时为空 |
| `state.true_solar_arc_directions_list` | 真太阳弧时间键主限 90 条文本（`太阳→月亮 直接 …° … 年 逆向 …° … 年`，年数为星历真太阳弧年龄，以 ` · ` 连接）；视图不可用时为空 |
| `state.mercury_motion_events` | 水星入座与留事件摘要（`水星 · N 条入座与留事件`，本命起 400 天窗口）；视图不可用时为空 |
| `state.mercury_motion_events_list` | 水星入座与留事件列表（`YYYY-MM-DD HH:MM:SS UT1 水星 入座 射手 240.000°` 等，以 ` · ` 连接）；视图不可用时为空 |
| `state.term_distribution` | 界限分布摘要（`<埃及界|托勒密界> · N 段界限分布`）；视图不可用时为空 |
| `state.term_distribution_list` | 界限分布各段文本（`白羊 木星 0.000°–6.000° 0.000–6.000 岁` 等，以 ` · ` 连接）；视图不可用时为空 |
| `state.circumambulations` | 界限绕行摘要（`<埃及界|托勒密界> · <斜升|赤经>绕行 · <时间键|自定义速率> · N 段`）；视图不可用时为空（ADR-0560） |
| `state.circumambulations_list` | 界限绕行各段文本（`星座 主星 起黄经°–止黄经° 起年龄–止年龄 岁`，三位小数，以 ` · ` 连接）；视图不可用时为空 |
| `state.meridian_cusp_directions` | Meridian 子午法十曜至十二宫头主限摘要（`十曜 · 12 宫头 · 120 条 Meridian 主限弧`）；视图不可用时为空 |
| `state.meridian_cusp_directions_list` | Meridian 子午法十曜至十二宫头主限 120 条文本（`太阳→第1宫 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.topocentric_cusp_directions` | Topocentric 可变斜升圈法十曜至十二宫头主限摘要（`十曜 · 12 宫头 · 120 条 Topocentric 主限弧`）；视图不可用时为空 |
| `state.topocentric_cusp_directions_list` | Topocentric 可变斜升圈法十曜至十二宫头主限 120 条文本（`太阳→第1宫 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.koch_cusp_directions` | Koch 斜升/斜降圈法十曜至十二宫头主限摘要（`十曜 · 12 宫头 · 120 条 Koch 主限弧`）；视图不可用时为空 |
| `state.koch_cusp_directions_list` | Koch 斜升/斜降圈法十曜至十二宫头主限 120 条文本（`太阳→第1宫 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.meridian_lot_directions` | Meridian 十曜至七赫尔墨斯点主限摘要（`十曜 · 7 赫尔墨斯点 · 70 条 Meridian 主限弧`）；视图不可用时为空（ADR-0563） |
| `state.meridian_lot_directions_list` | 上述 70 条文本（`太阳→福点 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.topocentric_lot_directions` | Topocentric 十曜至七赫尔墨斯点主限摘要（`… 70 条 Topocentric 主限弧`）；视图不可用时为空（ADR-0563） |
| `state.topocentric_lot_directions_list` | 上述 Topocentric 70 条文本；视图不可用时为空 |
| `state.koch_lot_directions` | Koch 十曜至七赫尔墨斯点主限摘要（`… 70 条 Koch 主限弧`）；视图不可用时为空（ADR-0563） |
| `state.koch_lot_directions_list` | 上述 Koch 70 条文本；视图不可用时为空 |
| `state.meridian_auxiliary_point_directions` | Meridian 十曜至四辅助点主限摘要（`十曜 · 4 辅助点 · 40 条 Meridian 主限弧`）；视图不可用时为空（ADR-0564） |
| `state.meridian_auxiliary_point_directions_list` | 上述 40 条文本（`太阳→宿命点 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.topocentric_auxiliary_point_directions` | Topocentric 十曜至四辅助点主限摘要（`… 40 条 Topocentric 主限弧`）；视图不可用时为空（ADR-0564） |
| `state.topocentric_auxiliary_point_directions_list` | 上述 Topocentric 40 条文本；视图不可用时为空 |
| `state.koch_auxiliary_point_directions` | Koch 十曜至四辅助点主限摘要（`… 40 条 Koch 主限弧`）；视图不可用时为空（ADR-0564） |
| `state.koch_auxiliary_point_directions_list` | 上述 Koch 40 条文本；视图不可用时为空 |
| `state.meridian_antiscion_directions` | Meridian 十曜至映点与对映点主限摘要（`十曜 · 20 映点 · 200 条 Meridian 主限弧`）；视图不可用时为空（ADR-0565） |
| `state.meridian_antiscion_directions_list` | 上述 200 条文本（`太阳→月亮 映点 直接 …° … 年 逆向 …° … 年`），以 ` · ` 连接；视图不可用时为空 |
| `state.topocentric_antiscion_directions` | Topocentric 十曜至映点与对映点主限摘要（`… 200 条 Topocentric 主限弧`）；视图不可用时为空（ADR-0565） |
| `state.topocentric_antiscion_directions_list` | 上述 Topocentric 200 条文本；视图不可用时为空 |
| `state.koch_antiscion_directions` | Koch 十曜至映点与对映点主限摘要（`… 200 条 Koch 主限弧`）；视图不可用时为空（ADR-0565） |
| `state.koch_antiscion_directions_list` | 上述 Koch 200 条文本；视图不可用时为空 |
| `state.meridian_midpoint_directions` | Meridian 十曜至本命中点主限摘要（`十曜 · 66 对中点 · 1320 条 Meridian 主限弧`）；视图不可用时为空（ADR-0566） |
| `state.meridian_midpoint_directions_list` | 上述 1320 条文本（`太阳→太阳/月亮 直接 …° … 年 逆向 …° … 年`，对点含 ` 对点`），以 ` · ` 连接；视图不可用时为空 |
| `state.topocentric_midpoint_directions` | Topocentric 十曜至本命中点主限摘要（`… 1320 条 Topocentric 主限弧`）；视图不可用时为空（ADR-0566） |
| `state.topocentric_midpoint_directions_list` | 上述 Topocentric 1320 条文本；视图不可用时为空 |
| `state.koch_midpoint_directions` | Koch 十曜至本命中点主限摘要（`… 1320 条 Koch 主限弧`）；视图不可用时为空（ADR-0566） |
| `state.koch_midpoint_directions_list` | 上述 Koch 1320 条文本；视图不可用时为空 |
| `state.meridian_house_cusp_antiscion_directions` | Meridian 十曜至宫头映点主限摘要（`十曜 · 24 宫头映点 · 240 条 Meridian 主限弧`）；视图不可用时为空（ADR-0567） |
| `state.meridian_house_cusp_antiscion_directions_list` | 上述 240 条文本（`太阳→第1宫 映点 直接 …° … 年 逆向 …° … 年`），以 ` · ` 连接；视图不可用时为空 |
| `state.topocentric_house_cusp_antiscion_directions` | Topocentric 十曜至宫头映点主限摘要（`… 240 条 Topocentric 主限弧`）；视图不可用时为空（ADR-0567） |
| `state.topocentric_house_cusp_antiscion_directions_list` | 上述 Topocentric 240 条文本；视图不可用时为空 |
| `state.koch_house_cusp_antiscion_directions` | Koch 十曜至宫头映点主限摘要（`… 240 条 Koch 主限弧`）；视图不可用时为空（ADR-0567） |
| `state.koch_house_cusp_antiscion_directions_list` | 上述 Koch 240 条文本；视图不可用时为空 |
| `state.meridian_extended_midpoint_directions` | Meridian 十曜至扩展中点主限摘要（`十曜 · 171 对扩展中点 · 3420 条 Meridian 主限弧`）；视图不可用时为空（ADR-0568） |
| `state.meridian_extended_midpoint_directions_list` | 上述 3420 条文本（含 ` 对点` 标记，以 ` · ` 连接）；视图不可用时为空 |
| `state.topocentric_extended_midpoint_directions` | Topocentric 十曜至扩展中点主限摘要（`… 3420 条 Topocentric 主限弧`）；视图不可用时为空（ADR-0568） |
| `state.topocentric_extended_midpoint_directions_list` | 上述 Topocentric 3420 条文本；视图不可用时为空 |
| `state.koch_extended_midpoint_directions` | Koch 十曜至扩展中点主限摘要（`… 3420 条 Koch 主限弧`）；视图不可用时为空（ADR-0568） |
| `state.koch_extended_midpoint_directions_list` | 上述 Koch 3420 条文本；视图不可用时为空 |
| `state.meridian_lunar_point_directions` | Meridian 十曜至月球虚点主限摘要（`十曜 · 6 月球虚点 · 60 条 Meridian 主限弧`）；视图不可用时为空（ADR-0569） |
| `state.meridian_lunar_point_directions_list` | 上述 60 条文本（`太阳→北交点 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.topocentric_lunar_point_directions` | Topocentric 十曜至月球虚点主限摘要（`… 60 条 Topocentric 主限弧`）；视图不可用时为空（ADR-0569） |
| `state.topocentric_lunar_point_directions_list` | 上述 Topocentric 60 条文本；视图不可用时为空 |
| `state.koch_lunar_point_directions` | Koch 十曜至月球虚点主限摘要（`… 60 条 Koch 主限弧`）；视图不可用时为空（ADR-0569） |
| `state.koch_lunar_point_directions_list` | 上述 Koch 60 条文本；视图不可用时为空 |
| `state.meridian_fixed_star_directions` | Meridian 十曜至固定恒星主限摘要（`十曜 · 60 固定恒星 · N 条 Meridian 主限弧`）；视图不可用时为空（ADR-0570） |
| `state.meridian_fixed_star_directions_list` | 上述文本（`太阳→恒星名 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.topocentric_fixed_star_directions` | Topocentric 十曜至固定恒星主限摘要（`… 条 Topocentric 主限弧`）；视图不可用时为空（ADR-0570） |
| `state.topocentric_fixed_star_directions_list` | 上述 Topocentric 列表文本；视图不可用时为空 |
| `state.koch_fixed_star_directions` | Koch 十曜至固定恒星主限摘要（`… 条 Koch 主限弧`）；视图不可用时为空（ADR-0570） |
| `state.koch_fixed_star_directions_list` | 上述 Koch 列表文本；视图不可用时为空 |
| `state.time_zone_astro` | 本命 TDB 时刻在选定 IANA 时区下的对照摘要（`IANA 时区对照 · N 个时区`）；视图不可用时为空（ADR-0571） |
| `state.time_zone_astro_list` | 各时区本地民用时/偏移/DST/基准列表文本（以 ` · ` 连接）；视图不可用时为空 |
| `state.four_pillars_basis` | 星盘同一 TDB 瞬间按选定基准折算的四柱摘要（`四柱 · <基准名> · 年 月 日 时`）；视图不可用时为空（ADR-0572） |
| `state.four_pillars_basis_list` | 四柱基准 4 条文本（`年柱 … · 月柱 … · 日柱 … · 时柱 …`）；视图不可用时为空 |
| `state.ten_gods` | 四柱十神摘要（`十神 · 日主戊(土) · 年月时干 劫财/偏印/偏财`）；视图不可用时为空（ADR-0577） |
| `state.ten_gods_list` | 20 条十神与藏干列表（天干、地支本气与 12 支藏干，以 ` · ` 连接）；视图不可用时为空 |
| `state.ganzhi_relations` | 四柱纳音汇总摘要（`干支关系 · 纳音 …/…/…/…`）；视图不可用时为空（ADR-0578） |
| `state.ganzhi_relations_list` | 10 条干支纳音与柱间地支关系文本（以 ` · ` 连接）；视图不可用时为空 |
| `state.stem_longevity` | 十干十二长生摘要（含规则与日主坐支四阶段）；视图不可用时为空（ADR-0580） |
| `state.stem_longevity_list` | 11 条十干关键长生位置与日主坐支阶段文本（以 ` · ` 连接）；视图不可用时为空 |
| `state.suyao` | 宿曜本命宿与值日押宿摘要（含来源、农历月日与值日关系）；视图不可用时为空（ADR-0581） |
| `state.suyao_list` | 11 条宿曜三九各关系类别对应的星宿列表（`命宿：…` 等，以 ` · ` 连接）；视图不可用时为空 |
| `state.ziping_shensha` | 子平四柱神煞摘要（三合参考支起法、天乙昼夜口径、日干天乙与月德命中）；视图不可用时为空（ADR-0584） |
| `state.ziping_shensha_list` | 固定 16 条子平神煞目标与命中柱位文本（以 ` · ` 连接，与七政 99 神煞不同体系）；视图不可用时为空 |
| `state.stem_roots_exposure` | 天干通根与藏干透出摘要（日主三类根柱位与月令本气透出情况）；视图不可用时为空（ADR-0585） |
| `state.stem_roots_exposure_list` | 固定 8 条四天干通根与四地支藏干透出文本（以 ` · ` 连接）；视图不可用时为空 |
| `state.sun_elongation` | 行星合冲摘要（星体、黄经/赤经口径、事件数与分类计数）；视图不可用时为空（ADR-0582） |
| `state.sun_elongation_list` | 窗口内行星合日/冲日、上合/下合或朔望事件列表（含 UT1 时刻、经度、角距与地心距 AU，以 ` · ` 连接）；视图不可用时为空 |
| `state.planet_disk_phase` | 行星圆面相位与大距总体摘要；视图不可用时为空（ADR-0583，区别于 `state.planetary_phases` 黄经相位） |
| `state.planet_disk_phase_list` | 固定 9 条非太阳星体瞬时黄经距角/角距/相位角/照亮比例/视直径/地心距文本（以 ` · ` 连接）；视图不可用时为空 |
| `state.greatest_elongation` | 内行星大距摘要（口径、窗口与大距次数、东西大距计数）；视图不可用时为空（ADR-0583） |
| `state.greatest_elongation_list` | 水星与金星大距合并列表（含东/西大距、UT1 时刻、黄经距角、角距、照亮比例、视直径，以 ` · ` 连接）；视图不可用时为空 |
| `state.solar_terms` | 当前节气表年份的区间摘要（`节气 · <year> 年 · 上一节 … · 下一节 … · 节气月支 … · 时区 …`）；视图不可用时为空（ADR-0573） |
| `state.solar_terms_list` | 24 节气交接时刻列表（`小寒 … 节 · 大寒 … 中气 · …`，以 ` · ` 连接）；视图不可用时为空 |
| `state.dayun` | 八字大运起运与顺逆摘要（`大运 · 顺行|逆行 · 月柱 … · 起运 y岁m月d日（折算 … 岁） · 基准 …`）；视图不可用时为空（ADR-0574） |
| `state.dayun_list` | 各步大运干支、折算起运岁与比例映射日期列表（`第1运 …`）；视图不可用时为空 |
| `state.topocentric_positions` | 地面 Topocentric 视位置摘要（含高程与最大黄经偏移星体）；视图不可用时为空（ADR-0575） |
| `state.topocentric_positions_list` | 十曜地面视黄经、黄经偏移与视差角列表（10 条）；视图不可用时为空 |
| `state.observed_positions` | 三阶段地面观测位置摘要（含视差/周日光行差/折射开关状态与 P/T）；视图不可用时为空（ADR-0576） |
| `state.observed_positions_list` | 十曜地面视高度、方位角与视黄经偏移列表（10 条）；视图不可用时为空 |
| `state.aspect_patterns` | 本命十曜相位格局汇总（`N 条相位格局：格局名 [（星座）] 成员…`，以 ` · ` 连接；无格局时为 `无相位格局`）；视图不可用时为空 |
| `state.house_cusp_aspect_patterns` | 本命宫头参与（十曜 + 十二宫头，22 点）相位格局汇总（`N 条相位格局：格局名 [（星座）] 成员…`，成员可为 `第N宫头`，以 ` · ` 连接；无格局时为 `无相位格局`）；视图不可用时为空 |
| `state.hermetic_lot_aspect_patterns` | 本命七赫尔墨斯点参与（十曜 + 七点，17 点）相位格局汇总（`N 条相位格局：格局名 [（星座）] 成员…`，成员可为 `福点` 等七点名，以 ` · ` 连接；无格局时为 `无相位格局`）；视图不可用时为空 |
| `state.auxiliary_point_aspect_patterns` | 本命四辅助点参与（十曜 + 四辅助点，14 点）相位格局汇总（`N 条相位格局：格局名 [（星座）] 成员…`，成员可为 `宿命点`/`反宿命点`/`东升点`/`西降点`，以 ` · ` 连接；无格局时为 `无相位格局`）；视图不可用时为空 |
| `state.acg_lines` | 本命十曜 ACG 40 条线逐条文本（中天/天底 `太阳 中天 经度 …`，上升/下降 `太阳 上升 纬度 … 至 …（经度 …→…）`，无采样点 `太阳 上升 无采样点`，以 ` · ` 连接）；视图不可用时为空 |
| `state.acg_proximities` | 本命地点最近地理线（`地点 纬度 … 经度 … · 最近 星体 角线 · 距离 … · 最近点 纬度 … 经度 …`，多个地点以 ` · ` 连接）；视图不可用时为空 |
| `state.solar_time` | 太阳时摘要（`真太阳时 … 时 · 平太阳时 … 时 · 均时差 … 时`）；视图不可用时为空 |
| `state.solar_time_list` | 太阳时（`真太阳时 时角 …° · … 时 · 平太阳时 … 时 · 均时差 … 时 · …° · … 分`）；视图不可用时为空 |
| `state.fixed_stars` | 本命 60 颗固定恒星视位置（`N 颗固定恒星：英文名 黄经 …° 黄纬 …° 赤经 …° 赤纬 …°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.fixed_star_aspects` | 固定恒星黄经相位摘要（`60 颗固定恒星 · 12 锚点 · N 条黄经相位`）；视图不可用时为空 |
| `state.fixed_star_aspects_list` | 固定恒星黄经相位（`恒星英文名 相位中文名 锚点中文名 分离 …° 容许 …°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.fixed_star_declination_aspects` | 固定恒星与锚点赤纬平行/反平行摘要（`60 颗固定恒星 · 12 锚点 · 容许 …° · N 条赤纬平行反平行`）；视图不可用时为空 |
| `state.fixed_star_declination_aspects_list` | 固定恒星与锚点赤纬平行/反平行（`恒星英文名 平行/反平行 锚点中文名 恒星赤纬 …° 锚点赤纬 …° 偏差 …°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.fixed_star_latitude_aspects` | 固定恒星与锚点黄纬平行/反平行摘要（`60 颗固定恒星 · 12 锚点 · 容许 …° · N 条黄纬平行反平行`）；视图不可用时为空 |
| `state.fixed_star_latitude_aspects_list` | 固定恒星与锚点黄纬平行/反平行（`恒星英文名 平行/反平行 锚点中文名 恒星黄纬 …° 锚点黄纬 …° 偏差 …°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.fixed_star_pair_declination_aspects` | 固定恒星之间赤纬平行/反平行摘要（`60 颗固定恒星 · 容许 …° · N 对赤纬平行反平行`）；视图不可用时为空 |
| `state.fixed_star_pair_declination_aspects_list` | 固定恒星之间赤纬平行/反平行（`恒星英文名 平行/反平行 恒星英文名 赤纬 …°/…° 偏差 …°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.fixed_star_pair_latitude_aspects` | 固定恒星之间黄纬平行/反平行摘要（`60 颗固定恒星 · 容许 …° · N 对黄纬平行反平行`）；视图不可用时为空 |
| `state.fixed_star_pair_latitude_aspects_list` | 固定恒星之间黄纬平行/反平行（`恒星英文名 平行/反平行 恒星英文名 黄纬 …°/…° 偏差 …°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.phased_aspects` | 星体容许度与入相/出相摘要（`十曜 · 星体容许度 · N 条入相出相相位`）；视图不可用时为空 |
| `state.phased_aspects_list` | 星体容许度与入相/出相（`第一星体中文名 相位中文名 第二星体中文名 入相/出相/无 分离 …° 偏差 …° 容许 …°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.house_cusp_phased_aspects` | 十二宫头之间入相/出相摘要（`12 宫头 · 相位容许度 · N 条入相出相相位`）；视图不可用时为空 |
| `state.house_cusp_phased_aspects_list` | 宫头之间入相/出相（`第N宫头 相位中文名 第M宫头 入相/出相/无 分离 …° 偏差 …°`，按宫头对升序，以 ` · ` 连接）；视图不可用时为空 |
| `state.chart_point_aspects` | 角度参与黄经相位摘要（`十曜、上升与中天 · N 条黄经相位`）；视图不可用时为空 |
| `state.chart_point_aspects_list` | 角度参与黄经相位（`第一锚点中文名 相位中文名 第二锚点中文名 分离 …° 容许 …°`，按 `ChartPoint` 枚举序，以 ` · ` 连接）；视图不可用时为空 |
| `state.house_cusp_aspects` | 宫头参与黄经相位摘要（`十曜与十二宫头 · N 条黄经相位`）；视图不可用时为空 |
| `state.house_cusp_aspects_list` | 宫头参与黄经相位（`第一锚点 相位中文名 第二锚点 分离 …° 容许 …°`，十曜用中文名、宫头用 `第N宫头`，按 `AspectPatternHouseMember` 枚举序，以 ` · ` 连接）；视图不可用时为空 |
| `state.lunar_point_aspects` | 月球虚点参与黄经相位摘要（`十曜与六月球虚点 · 真交点 · N 条黄经相位`）；视图不可用时为空 |
| `state.lunar_point_aspects_list` | 月球虚点参与黄经相位（`第一锚点 相位中文名 第二锚点 分离 …° 容许 …°`，十曜用中文名、虚点用 `lunar_point_name`，按 `AspectPatternMember` 枚举序，以 ` · ` 连接）；视图不可用时为空 |
| `state.hermetic_lot_aspects` | 七赫尔墨斯点参与黄经相位摘要（`十曜与七赫尔墨斯点 · 昼/夜盘 · N 条黄经相位`）；视图不可用时为空 |
| `state.hermetic_lot_aspects_list` | 七赫尔墨斯点参与黄经相位（`第一锚点 相位中文名 第二锚点 分离 …° 容许 …°`，十曜用中文名、七点用 `lot_name`，按 `AspectPatternLotMember` 枚举序，以 ` · ` 连接）；视图不可用时为空 |
| `state.auxiliary_point_aspects` | 四辅助点参与黄经相位摘要（`十曜与四辅助点 · N 条黄经相位`）；视图不可用时为空 |
| `state.auxiliary_point_aspects_list` | 四辅助点参与黄经相位（`第一锚点 相位中文名 第二锚点 分离 …° 容许 …°`，十曜用中文名、辅助点用 `auxiliary_point_name`，按 `AspectPatternAuxiliaryPointMember` 枚举序，以 ` · ` 连接）；视图不可用时为空 |
| `state.transit_angle_aspects` | 流年星体对本命上升/中天的精确相位摘要（`流年 太阳 · 上升与中天 · N 条黄经相位`）；视图不可用时为空 |
| `state.transit_angle_aspects_list` | 流年角度相位（`UT1 民用时间 UT1 太阳 相位中文名 上升/中天 分离 …° 容许 …°`，按 `jd_tdb`→`angle`→`kind`，以 ` · ` 连接）；视图不可用时为空 |
| `state.transit_house_cusp_aspects` | 流年星体对本命十二宫头的精确相位摘要（`流年 太阳 · 十二宫头 · N 条黄经相位`）；视图不可用时为空 |
| `state.transit_house_cusp_aspects_list` | 流年宫头相位（`UT1 民用时间 UT1 太阳 相位中文名 第N宫头 分离 …° 容许 …°`，按 `jd_tdb`→`house`→`kind`，以 ` · ` 连接）；视图不可用时为空 |
| `state.transit_pair_aspects` | 流年星体之间的精确相位摘要（`流年 太阳—月亮 · N 条黄经相位`）；视图不可用时为空 |
| `state.transit_pair_aspects_list` | 流年星体间相位（`UT1 民用时间 UT1 太阳 相位中文名 月亮 分离 …° 容许 …°`，按 `jd_tdb`→`kind`，以 ` · ` 连接）；视图不可用时为空 |
| `state.fixed_star_phased_aspects` | 固定恒星与十曜入相/出相摘要（`60 颗固定恒星 · 10 星体 · N 条入相出相相位`）；视图不可用时为空 |
| `state.fixed_star_phased_aspects_list` | 固定恒星与十曜入相/出相（`恒星英文名 相位中文名 星体中文名 入相/出相/无 分离 …° 容许 …°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.fixed_star_angle_directions` | 固定恒星至四角点主限摘要（`60 颗固定恒星 · 4 角点 · N 条主限方向`）；视图不可用时为空 |
| `state.fixed_star_angle_directions_list` | 固定恒星至四角点主限（`恒星英文名→目标名称 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.fixed_star_pair_directions` | 固定恒星之间主限摘要（`60 颗固定恒星 · N 条主限弧`）；视图不可用时为空 |
| `state.fixed_star_pair_directions_list` | 固定恒星之间主限（`恒星英文名→恒星英文名 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.fixed_star_cusp_directions` | 固定恒星至十二宫头主限摘要（`60 颗固定恒星 · 12 宫头 · N 条主限方向`）；视图不可用时为空 |
| `state.fixed_star_cusp_directions_list` | 固定恒星至十二宫头主限（`恒星英文名→第N宫 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.fixed_star_lot_directions` | 固定恒星至七赫尔墨斯点主限摘要（`60 颗固定恒星 · 7 赫尔墨斯点 · N 条主限方向`）；视图不可用时为空 |
| `state.fixed_star_lot_directions_list` | 固定恒星至七赫尔墨斯点主限（`恒星英文名→点名 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.fixed_star_auxiliary_point_directions` | 固定恒星至四辅助点主限摘要（`60 颗固定恒星 · 4 辅助点 · N 条主限方向`）；视图不可用时为空 |
| `state.fixed_star_auxiliary_point_directions_list` | 固定恒星至四辅助点主限（`恒星英文名→辅助点名 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.fixed_star_midpoint_directions` | 固定恒星至本命中点主限摘要（`60 颗固定恒星 · 66 对中点 · N 条主限方向`）；视图不可用时为空 |
| `state.fixed_star_midpoint_directions_list` | 固定恒星至本命中点主限（`恒星英文名→中点对 直接 …° … 年 逆向 …° … 年`，对点条目标记 ` 对点`，以 ` · ` 连接）；视图不可用时为空 |
| `state.fixed_star_antiscion_directions` | 固定恒星至映点与对映点主限摘要（`60 颗固定恒星 · 20 映点 · N 条主限方向`）；视图不可用时为空 |
| `state.fixed_star_antiscion_directions_list` | 固定恒星至映点与对映点主限（`恒星英文名→来源星名 映点|对映点 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.fixed_star_house_cusp_antiscion_directions` | 固定恒星至十二宫头映点与对映点主限摘要（`60 颗固定恒星 · 24 宫头映点 · N 条主限方向`）；视图不可用时为空 |
| `state.fixed_star_house_cusp_antiscion_directions_list` | 固定恒星至十二宫头映点与对映点主限（`恒星英文名→第N宫 映点|对映点 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.fixed_star_lunar_point_directions` | 固定恒星至六月球虚点主限摘要（`60 颗固定恒星 · 6 月球虚点 · N 条主限方向`）；视图不可用时为空 |
| `state.fixed_star_lunar_point_directions_list` | 固定恒星至六月球虚点主限（`恒星英文名→虚点名 直接 …° … 年 逆向 …° … 年`，以 ` · ` 连接）；视图不可用时为空 |
| `state.fixed_star_contacts` | 固定恒星合相接触摘要（`60 颗固定恒星 · 12 锚点 · 容许 …° · N 条合相接触`）；视图不可用时为空 |
| `state.fixed_star_contacts_list` | 固定恒星合相接触（`恒星英文名 合相 锚点中文名 角距 …°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.fixed_star_angle_phased_aspects` | 固定恒星与上升/中天入相/出相摘要（`60 颗固定恒星 · 2 角点 · N 条入相出相相位`）；视图不可用时为空 |
| `state.fixed_star_angle_phased_aspects_list` | 固定恒星与上升/中天入相/出相（`恒星英文名 相位中文名 角点中文名 入相/出相/无 分离 …° 容许 …°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.fixed_star_pair_phased_aspects` | 固定恒星之间入相/出相摘要（`60 颗固定恒星 · N 对入相出相相位`）；视图不可用时为空 |
| `state.fixed_star_pair_phased_aspects_list` | 固定恒星之间入相/出相（`恒星英文名 相位中文名 恒星英文名 入相/出相/无 分离 …° 容许 …°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.fixed_star_cusp_phased_aspects` | 固定恒星与十二宫宫头入相/出相摘要（`60 颗固定恒星 · 12 宫头 · N 条入相出相相位`）；视图不可用时为空 |
| `state.fixed_star_cusp_phased_aspects_list` | 固定恒星与十二宫宫头入相/出相（`恒星英文名 相位中文名 第N宫 入相/出相/无 分离 …° 容许 …°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.fixed_star_rise_set` | 固定恒星每日升落与中天摘要（地点、UT1 窗口、恒星数与事件条数）；视图不可用时为空 |
| `state.fixed_star_rise_set_list` | 固定恒星升落与中天事件（`恒星英文名 升起/落下/上中天/下中天 UT1 时刻`，以 ` · ` 连接）；视图不可用时为空 |
| `state.heliacal_conjunctions` | 固定恒星偕日合摘要（UT1 窗口、恒星数与次数）；视图不可用时为空 |
| `state.heliacal_conjunctions_list` | 固定恒星偕日合事件（`恒星英文名 偕日合 UT1 时刻 黄经 …°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.heliacal_events` | 固定恒星偕日升/偕日没摘要（地点、UT1 窗口、恒星数与事件条数）；视图不可用时为空 |
| `state.heliacal_events_list` | 固定恒星偕日升/偕日没事件（`恒星英文名 偕日升/偕日没 UT1 时刻 太阳高度 …° 时角 …°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.local_space_lines` | 本命十曜地方空间线（`星体 方位 …° 高度 …° 采样 N`，默认 10 条、每条 361 采样点，以 ` · ` 连接）；视图不可用时为空 |
| `state.parans` | 本命时刻十曜 Parans 同时成角交点（`星体 角型 × 星体 角型 纬度 …° 经度 …°`，以 ` · ` 连接，默认最多 270 条）；视图不可用时为空 |
| `state.paran_latitude_bands` | 本命十曜 Parans 纬度带（`星体 角型 × 星体 角型 纬度 …°`，与经度无关，默认最多 270 条，以 ` · ` 连接）；视图不可用时为空 |
| `state.paran_latitude_proximities` | 本命地点 Parans 纬度带匹配（`地点 纬度 … 经度 … · 星体 角型 × 星体 角型 纬度 … · 距离 …° · 最近点 纬度 … 经度 …`）；无匹配或视图不可用时为空 |
| `state.acg_map` | ACG 地图投影摘要（`投影名 · 视口 经度 … 纬度 … · N 条线 · N 个地点`）；视图不可用时为空 |
| `state.acg_map_lines` | ACG 40 条线投影文本（`星体 角型 N 点 起点 (x, y) 终点 (x, y)`，空线 `无采样点`，以 ` · ` 连接；坐标不裁剪）；视图不可用时为空 |
| `state.acg_map_locations` | 地点投影文本（`地点 纬度 … 经度 … 投影 (x, y)`，多个地点以 ` · ` 连接）；视图不可用时为空 |
| `state.acg_timing` | ACG 本命地点时间窗摘要（`地点 纬度 … 经度 … · 窗口 UT1 起–止 UT1 · 容许度 …° · 扫描步长 … 天 · N 条`）；视图不可用时为空 |
| `state.acg_timing_windows` | ACG 时间窗列表（`星体 角型 精确 UT1 时刻 窗口 UT1 起–止 UT1`，以 ` · ` 连接）；视图不可用时为空 |
| `state.acg_crossings` | ACG 不同星体两两线交点摘要（`ACG 线交点 · N 处（已查 M 对线）`）；视图不可用时为空（ADR-0579） |
| `state.acg_crossings_list` | 交点文本列表（`<星A><角点>×<星B><角点> 纬度 …° 经度 …°`）；视图不可用时为空 |
| `state.gauquelin` | 高奎林 36 扇区摘要（`高奎林 36 扇区 · 正区 N · 中性区 M`）；视图不可用时为空 |
| `state.gauquelin_bodies` | 高奎林扇区星体（`星体中文名 扇区 N 正区/中性区 黄经 …°`，10 条以 ` · ` 连接）；视图不可用时为空 |
| `state.gauquelin_sectors` | 高奎林扇区计数（`扇区 N X 颗`，36 条以 ` · ` 连接）；视图不可用时为空 |
| `state.lunar_points` | 交点与莉莉丝摘要（`6 个日月虚点 · 真交点/平交点`）；视图不可用时为空 |
| `state.lunar_points_list` | 6 个日月虚点（`虚点名 星座 度数 落宫 顺逆 速度`，以 ` · ` 连接）；视图不可用时为空 |
| `state.auxiliary_points` | 辅助点摘要（`4 个辅助点 · 地方视恒星时 …° · 真黄赤交角 …° · 纬度 …°`）；视图不可用时为空 |
| `state.auxiliary_points_list` | 4 个辅助点（`宿命点/反宿命点/东升点/西降点 星座 度数 落宫`，以 ` · ` 连接）；视图不可用时为空 |
| `state.hermetic_lots` | 七赫尔墨斯点摘要（`昼盘/夜盘 · 7 个赫尔墨斯点`）；视图不可用时为空 |
| `state.hermetic_lots_list` | 7 个赫尔墨斯点（`点名 星座 度数 落宫`，以 ` · ` 连接）；视图不可用时为空 |
| `state.custom_lot` | 自定义阿拉伯点摘要（`昼盘/夜盘 · 自定义阿拉伯点 黄经° 星座 度数 落宫`；应用固定福点公式）；视图不可用时为空 |
| `state.traditional_lots` | 固定传统阿拉伯点摘要（`昼盘 · 28 个传统阿拉伯点（比鲁尼 §476）` 或 `夜盘 …`）；视图不可用时为空（ADR-0562） |
| `state.traditional_lots_list` | 28 个传统阿拉伯点文本（`<中文名> 星座 度数°分′ N宫`，以 ` · ` 连接）；视图不可用时为空 |
| `state.receptions` | 古典行星接纳摘要（`昼盘/夜盘 · 接纳 N 条 · 互惠 M 对`）；视图不可用时为空 |
| `state.receptions_list` | 有向接纳（`接收者 接纳 被接收者 尊贵类别`，以 ` · ` 连接）；视图不可用时为空 |
| `state.mutual_receptions` | 互惠接纳对（`first ↔ second`，以 ` · ` 连接）；视图不可用时为空 |
| `state.solar_proximity` | 太阳附近状态摘要（`太阳 黄经 …° · 9 曜 · 日核 N · 焦伤 N · 光束下 N · 无 N`）；视图不可用时为空 |
| `state.solar_proximity_bodies` | 九曜太阳附近状态（`星体中文名 日核/焦伤/光束下/无 黄经 …° 距日 …°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.void_of_course` | 月空亡摘要（`传统/现代 · 精确成相/Lilly 容许度/… · 空亡/非空亡`）；视图不可用时为空 |
| `state.void_of_course_details` | 月空亡详情（`月亮 黄经 …° 速度 …°/日 离星座 … 天`，可含下一/上一相位与标志，以 ` · ` 连接）；视图不可用时为空 |
| `state.house_almutens` | 十二宫宫头宫神星摘要（`昼盘/夜盘 · 12 宫头 · 太阳 N · 月亮 N · 水星 N · 金星 N · 火星 N · 木星 N · 土星 N`）；视图不可用时为空 |
| `state.house_almutens_list` | 十二宫宫头宫神星（`第N宫 星座 度数 宫神星`，并列以 `、` 连接，以 ` · ` 连接）；视图不可用时为空 |
| `state.degree_almutens` | 任意度数（以本命上升接入）与中天宫神星摘要（`宫神星 2 点 · 昼盘/夜盘`）；视图不可用时为空 |
| `state.degree_almutens_list` | 任意度数（上升）与中天宫神星（`上升/中天 星座 度数 宫神星`，并列以 `、` 连接，以 ` · ` 连接）；视图不可用时为空 |
| `state.planetary_joys` | 行星喜乐宫摘要（`7 古典行星 · K 颗在喜乐宫`）；视图不可用时为空 |
| `state.planetary_joys_list` | 七古典行星喜乐宫（`星体 喜乐宫 N宫 实际 M宫 在喜乐宫/不在喜乐宫`，以 ` · ` 连接）；视图不可用时为空 |
| `state.dignity_scores` | 必然尊贵评分摘要（`昼盘/夜盘 · 最高 行星 N 分`）；视图不可用时为空 |
| `state.dignity_scores_list` | 七古典行星必然尊贵评分（`星体 分数 分 游走/非游走`，以 ` · ` 连接）；视图不可用时为空 |
| `state.dispositors` | 定位星链摘要（`7 古典行星 · 终点 … · 闭环 N`）；视图不可用时为空 |
| `state.dispositors_list` | 七古典行星定位星链（链以 ` → ` 连接，闭环追加 ` 闭环`，以 ` · ` 连接）；视图不可用时为空 |
| `state.light_translations` | 光线传递与收集摘要（`传递 N 条 · 收集 M 条`）；视图不可用时为空 |
| `state.light_translations_list` | 传递光线（`传递者 传递 源星 相位（角距）→ 目标星 相位（角距）`，以 ` · ` 连接）；视图不可用时为空 |
| `state.light_collections` | 收集光线（`收集者 收集 第一星 相位（角距）/ 第二星 相位（角距）`，以 ` · ` 连接）；视图不可用时为空 |
| `state.hayz` | 宗派半球与 hayz 摘要（`昼盘/夜盘 · halb N · hayz M`）；视图不可用时为空 |
| `state.hayz_list` | 七古典行星 halb/hayz（`星体 宗派 性别 星座 高度 …° 地平线上/下 halb/非halb hayz/非hayz`，水星为 `不判`，以 ` · ` 连接）；视图不可用时为空 |
| `state.planetary_phases` | 行星黄经相位摘要（`太阳 黄经 …° · 5 曜 · 东出 N · 西入 M · 未定 K`）；视图不可用时为空 |
| `state.planetary_phases_list` | 五颗行星黄经相位（`星体 东出/西入/未定 黄经 …° 顺行角距 …°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.accidental_dignities` | 偶然尊贵摘要（`古典行星 · 最高 行星 N 分`）；视图不可用时为空 |
| `state.accidental_dignities_list` | 七古典行星偶然尊贵（`星体 N宫 总分 N 分 分项…`，部分相成相附 `（见证星）`，以 ` · ` 连接）；视图不可用时为空 |
| `state.ephemeris_accidental_dignities` | 星历层偶然尊贵扩展摘要（`星历偶然 · 最高 行星 N 分`）；视图不可用时为空 |
| `state.ephemeris_accidental_dignities_list` | 七古典行星星历层偶然尊贵（`星体 N宫 总分 N 分 分项…`，分项含节点与固定恒星合相项，以 ` · ` 连接）；视图不可用时为空 |
| `state.ephemeris_accidental_points` | 星历层偶然尊贵星历点（`北交点/南交点/Regulus/Spica/Algol 黄经 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.dignity_totals` | 尊贵合计摘要（`7 古典行星 · 最高 行星 N 分`）；视图不可用时为空 |
| `state.dignity_totals_list` | 七古典行星尊贵合计（`星体 必然 N · 互容 N · 偶然 N · 合计 N`，以 ` · ` 连接）；视图不可用时为空 |
| `state.ephemeris_dignity_totals` | 星历层尊贵合计摘要（`星历合计 7 古典行星 · 最高 行星 N 分`）；视图不可用时为空 |
| `state.ephemeris_dignity_totals_list` | 七古典行星星历层尊贵合计（`星体 必然 N · 互容 N · 偶然 N · 合计 N`，偶然含节点与固定恒星项，以 ` · ` 连接）；视图不可用时为空 |
| `state.besiegements` | 夹宫与吉星围合摘要（`凶星夹宫 N 条 · 吉星围合 M 条`）；视图不可用时为空 |
| `state.besiegements_list` | 凶星夹宫条目（`目标 夹宫 后 夹持星 N.NNN° 前 夹持星 N.NNN°`，以 ` · ` 连接）；视图不可用或默认盘时为空 |
| `state.benefic_besiegements` | 吉星围合条目（`目标 围合 后 夹持星 N.NNN° 前 夹持星 N.NNN°`，以 ` · ` 连接）；视图不可用或默认盘时为空 |
| `state.ray_besiegements` | 凶星光线围攻摘要（`凶星光线围攻 N 条`）；视图不可用时为空 |
| `state.ray_besiegements_list` | 凶星光线围攻条目（`目标 光线围攻 离 凶星 相位 N.NNN° 入 凶星 相位 N.NNN°`，以 ` · ` 连接）；视图不可用或默认盘时为空 |
| `state.al_biruni_besiegements` | al-Biruni 围合摘要（`al-Biruni 围困 N 条 · 凶星/吉星`）；视图不可用时为空 |
| `state.al_biruni_besiegements_list` | al-Biruni 围合条目（`目标 同星座/相邻星座 后 夹持星 N.NNN° 前 夹持星 N.NNN°`，以 ` · ` 连接）；视图不可用或默认盘时为空 |
| `state.al_biruni_ray_besiegements` | al-Biruni 光线围困摘要（`al-Biruni 光线围困 N 条 · 凶星/吉星`）；视图不可用时为空 |
| `state.al_biruni_ray_besiegements_list` | al-Biruni 光线围困条目（`目标 六合/刑 前 夹持星 N.NNN° 后 夹持星 N.NNN°`，以 ` · ` 连接）；视图不可用或默认盘时为空 |
| `state.enclosure_interventions` | 围困干预摘要（`围困干预 N 条 · 凶星/吉星`）；视图不可用时为空 |
| `state.enclosure_interventions_list` | 围困干预条目（`目标 干预星 相位 干预 落点 N.NNN° 偏移 ±N.NNN° 容许 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.containments` | 遏制摘要（`遏制 N 条`）；视图不可用时为空 |
| `state.containments_list` | 遏制条目（`目标 被 包围星 遏制 目标 星座 后 星座 相位 前 星座 相位`，以 ` · ` 连接）；视图不可用时为空 |
| `state.unmitigated_besiegements` | 围攻虐待摘要（`围攻虐待 N 条 · 凶星/吉星`）；视图不可用时为空 |
| `state.unmitigated_besiegements_list` | 围攻虐待条目（`目标 夹宫/围合 后 夹持星 N.NNN° 前 夹持星 N.NNN°`，以 ` · ` 连接）；视图不可用或默认盘时为空 |
| `state.antiscion_positions` | 映点与对映点位置摘要（`映点位置 N 点`）；视图不可用时为空 |
| `state.antiscion_positions_list` | 映点与对映点位置条目（`锚点 黄经 N.NNN° 映点 N.NNN° 星座 N宫 对映点 N.NNN° 星座 N宫`，以 ` · ` 连接）；视图不可用时为空 |
| `state.antiscion_contacts` | 映点直接接触摘要（`映点接触 N 条 · 容许 X.XXX°`）；视图不可用时为空 |
| `state.antiscion_contacts_list` | 映点直接接触条目（`锚点 与 锚点 映点/对映点 接触 反射 N.NNN° 容许 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.declination_positions` | 赤纬位置摘要（`赤纬位置 N 点`）；视图不可用时为空 |
| `state.declination_positions_list` | 赤纬位置条目（`锚点 黄经 N.NNN° 黄纬 N.NNN° 赤纬 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.declination_aspects` | 赤纬平行/反平行摘要（`赤纬相位 N 条 · 容许 X.XXX°`）；视图不可用时为空 |
| `state.declination_aspects_list` | 赤纬平行/反平行条目（`锚点 与 锚点 平行/反平行 赤纬 N.NNN°/N.NNN° 容许 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.house_cusp_antiscia` | 宫头映点与对映点摘要（`宫头映点 N 宫`）；视图不可用时为空 |
| `state.house_cusp_antiscia_list` | 宫头映点与对映点条目（`N宫 黄经 N.NNN° 映点 N.NNN° 星座 N宫 对映点 N.NNN° 星座 N宫`，以 ` · ` 连接）；视图不可用时为空 |
| `state.house_cusp_declinations` | 宫头赤纬位置摘要（`宫头赤纬 N 宫`）；视图不可用时为空 |
| `state.house_cusp_declinations_list` | 宫头赤纬位置条目（`N宫 黄经 N.NNN° 赤纬 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.house_cusp_declination_aspects` | 宫头赤纬相位摘要（`宫头赤纬相位 N 条 · 容许 X.XXX°`）；视图不可用时为空 |
| `state.house_cusp_declination_aspects_list` | 宫头赤纬相位条目（`N宫 与 锚点 平行/反平行 赤纬 N.NNN°/N.NNN° 容许 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.antiscion_aspects` | 映点相位摘要（`映点相位 N 条`）；视图不可用时为空 |
| `state.antiscion_aspects_list` | 映点相位条目（`锚点 与 锚点 映点/对映点 相位名 反射黄经 N.NNN° 精确 N.NNN° 角距 N.NNN° 容许 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.house_cusp_antiscion_aspects` | 宫头映点相位摘要（`宫头映点相位 N 条`）；视图不可用时为空 |
| `state.house_cusp_antiscion_aspects_list` | 宫头映点相位条目（`N宫 与 锚点 映点/对映点 相位名 反射黄经 N.NNN° 精确 N.NNN° 角距 N.NNN° 容许 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.special_degrees` | 古典特殊度数摘要（`特殊度数 N 点`）；视图不可用时为空 |
| `state.special_degrees_list` | 古典特殊度数条目（`锚点 黄经 N.NNN° 星座 N.NNN° 陷度/慢病/增福/无`，以 ` · ` 连接）；视图不可用时为空 |
| `state.planetary_hours` | 太阳出没与行星时摘要（地点、日出/日落/下一次日出/上中天 UT1、星期与日主、当前行星时）；视图不可用时为空 |
| `state.planetary_hours_list` | 24 行星时（`第01时 昼 木星 …–… UT1`，以 ` · ` 连接）；视图不可用时为空 |
| `state.lunar_phases` | 月相时刻摘要（`窗口 UT1 起–止 UT1 · N 条月相时刻`）；视图不可用时为空 |
| `state.lunar_phases_list` | 月相时刻列表（`新月/上弦/满月/下弦 UT1 时刻`，以 ` · ` 连接）；视图不可用时为空 |
| `state.moon_illumination` | 月相照明摘要（照亮比例、相位角与盈亏，如 `照亮 0.006 · 相位角 170.764° · 盈月`）；视图不可用时为空 |
| `state.moon_illumination_list` | 月相照明六项（视黄经差/相位角/照亮比例/月地距离/日地距离/盈亏，以 ` · ` 连接）；视图不可用时为空 |
| `state.lunar_eclipse` | 月食摘要（当前状态与前后 180 天事件数，如 `当前 无月食 · 前后 180 天 2 次月食`）；视图不可用时为空 |
| `state.lunar_eclipse_list` | 当前时刻月食 7 项（类型、轴距、本影角半径、半影角半径、月球角半径、本影食分、半影食分，以 ` · ` 连接）；视图不可用时为空 |
| `state.lunar_eclipse_events` | 前后 180 天月食事件（`类型 UT1 时刻 · 本影食分 … · 半影食分 …`，以 ` · ` 连接）；无事件或视图不可用时为空 |
| `state.lunar_eclipse_contacts` | 前后 180 天各月食事件接触时刻（每条 `类型 UT1 时刻 · P1 … UT1 · U1 … · P4 …`，以 ` · ` 连接）；无事件或视图不可用时为空 |
| `state.solar_eclipse` | 日食摘要（当前状态与前后 180 天事件数，如 `当前 无日食 · 前后 180 天 2 次日食`）；视图不可用时为空 |
| `state.solar_eclipse_list` | 当前时刻日食 8 项（类型、日月角距、太阳角半径、月球角半径、gamma、影轴距、本影半径、半影半径，以 ` · ` 连接）；视图不可用时为空 |
| `state.solar_eclipse_events` | 前后 180 天日食事件（`类型 UT1 时刻 · gamma … · 轴距 … km`，以 ` · ` 连接）；无事件或视图不可用时为空 |
| `state.solar_eclipse_contacts` | 前后 180 天各日食事件的全局接触时刻（每条 `类型 UT1 时刻 · P1 … UT1 · U1 … · U4 … · P4 …`，仅存在接触：日偏食只有 P1/P4；以 ` · ` 连接）；无事件或视图不可用时为空 |
| `state.lunar_eclipse_visibility` | 前后 180 天各月食事件在星盘地点的可见性（每条 `类型 UT1 时刻 · 最大食高度 …° · 本地可见/本地不可见`，以 ` · ` 连接）；无事件或视图不可用时为空 |
| `state.lunar_eclipse_danjon` | Danjon 地影口径的月食摘要（当前状态与前后 180 天事件数，如 `当前 无月食 · 前后 180 天 2 次月食`）；不可用时为空 |
| `state.lunar_eclipse_danjon_list` | Danjon 口径当前时刻 7 项（类型、轴距、本影/半影角半径、月球角半径、本影/半影食分，以 ` · ` 连接）；不可用时为空 |
| `state.lunar_eclipse_danjon_events` | Danjon 口径前后 180 天月食事件（`类型 UT1 时刻 · 本影食分 … · 半影食分 …`，以 ` · ` 连接）；不可用时为空 |
| `state.lunar_eclipse_danjon_contacts` | Danjon 口径各事件接触时刻（`类型 UT1 时刻 · P1 … UT1 · U1 … · P4 …`，以 ` · ` 连接）；不可用时为空 |
| `state.lunar_eclipse_danjon_visibility` | Danjon 口径各事件地点可见性（`类型 UT1 时刻 · 最大食高度 …° · 本地可见/不可见`，以 ` · ` 连接）；不可用时为空 |
| `state.solar_eclipse_local` | 前后 180 天各日食事件在星盘地点的本地见食（本地有食时每条 `类型 UT1 时刻 · 本地 类型 本地UT1时刻 · 食分 … · 遮掩率 …% · 太阳高度 …° · 本地可见/本地不可见`，本地无食时 `类型 UT1 时刻 · 本地 无日食`，以 ` · ` 连接）；无事件或视图不可用时为空 |
| `state.rise_set` | 星体升落与中天摘要（地点、UT1 窗口、星体数与事件条数）；视图不可用时为空 |
| `state.rise_set_list` | 星体升落与中天事件（`星体 升起/落下/上中天/下中天 UT1 时刻`，以 ` · ` 连接）；视图不可用时为空 |
| `state.firdaria` | 法达当前周期（目标年龄、昼夜、主周期与子周期区间；主程序以 max_level=6 构建，追加第三至第六层）；视图不可用时为空 |
| `state.firdaria_periods` | 法达主周期表（9 个主周期“统治者 起–止 岁”，以 ` · ` 连接）；视图不可用时为空 |
| `state.profection` | 小限当前年度/月度/日度/时度摘要（目标年龄与四层“第N宫 星座 守护星”）；视图不可用时为空 |
| `state.profection_years` | 小限 12 年表（每年“第N年 第N宫 星座 守护星 起–止 岁”，以 ` · ` 连接）；视图不可用时为空 |
| `state.medieval_profection` | 中世纪连续度数小限（目标年龄、推进星座度数、累计位移与完成整年处的年主）；视图不可用时为空 |
| `state.medieval_profection_points` | 中世纪小限整盘旋转点摘要（`小限旋转点 12 点 · 目标 X.XXX 岁 · 位移 X.XXX°`）；视图不可用时为空 |
| `state.medieval_profection_points_list` | 中世纪小限整盘旋转点（`锚点 本命 N.NNN° 推进 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.medieval_profection_angle_aspects` | 中世纪小限上升/中天精确相位搜索摘要（`小限角点相位 N 条 · 年龄 A.AAA–B.BBB 岁`）；视图不可用时为空 |
| `state.medieval_profection_angle_aspects_list` | 中世纪小限上升/中天精确相位事件（`年龄 N.NNN 岁 上升/中天 相位名 推进 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.medieval_profection_aspects` | 中世纪小限行星目标精确相位搜索摘要（`小限行星相位 N 条 · 年龄 A.AAA–B.BBB 岁`）；视图不可用时为空 |
| `state.medieval_profection_aspects_list` | 中世纪小限行星目标精确相位事件（`年龄 N.NNN 岁 星体 相位名 推进 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.medieval_profection_lot_aspects` | 中世纪小限福点/精神点精确相位搜索摘要（`小限福点相位 N 条 · 年龄 A.AAA–B.BBB 岁`）；视图不可用时为空 |
| `state.medieval_profection_lot_aspects_list` | 中世纪小限福点/精神点精确相位事件（`年龄 N.NNN 岁 福点/精神点 相位名 推进 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.medieval_profection_hermetic_lot_aspects` | 中世纪小限七赫尔墨斯点精确相位搜索摘要（`小限赫尔墨斯点相位 N 条 · 年龄 A.AAA–B.BBB 岁`）；视图不可用时为空 |
| `state.medieval_profection_hermetic_lot_aspects_list` | 中世纪小限七赫尔墨斯点精确相位事件（`年龄 N.NNN 岁 赫尔墨斯点 相位名 推进 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.sidereal_chart` | 恒星黄道盘摘要（`恒星黄道 · Fagan/Bradley|Lahiri|Krishnamurti|Raman|Yukteshwar|Usha/Shashi|De Luce|Hipparchos|Sassanian|Babylonian/Britton|Vettius Valens|Suryasiddhanta|Suryasiddhanta, mean Sun|Aryabhata|Aryabhata, mean Sun|SS Revati|SS Citra|Babylonian/Kugler 1|Babylonian/Kugler 2|Babylonian/Kugler 3|Babylonian/Huber|Babylonian/Eta Piscium|Babylonian/Aldebaran = 15 Tau|J2000|J1900|B1950|Aryabhata 522|Lahiri 1940|Lahiri VP285|Krishnamurti-Senthilathiban|Lahiri ICRC|Skydram (Mardyks)|Galactic Equator (Fiorenza)|Djwhal Khul|J.N. Bhasin · 真|平 · 黄经偏移 N.NNN° · 12 锚点`）；视图不可用时为空 |
| `state.sidereal_chart_list` | 恒星黄道盘 12 锚点黄经（`锚点 本命 N.NNN° 恒星 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.spica_sidereal_chart` | Spica 定义动态 ayanamsa 恒星黄道盘摘要（`恒星黄道 · Spica 定义 · 黄经偏移 N.NNN° · 12 锚点`）；视图不可用时为空 |
| `state.spica_sidereal_chart_list` | Spica 恒星黄道盘 12 锚点黄经（`锚点 本命 N.NNN° 恒星 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.star_defined_sidereal_chart` | 通用恒星定义动态 ayanamsa 恒星黄道盘摘要（`恒星黄道 · 星名 定义 N.NNN° · 黄经偏移 N.NNN° · 12 锚点`）；仅在 `--star-defined-ayanamsa` 启用且成功时非空 |
| `state.star_defined_sidereal_chart_list` | 通用恒星定义恒星黄道盘 12 锚点黄经（`锚点 本命 N.NNN° 恒星 N.NNN°`，以 ` · ` 连接）；未启用、视图不可用或计算失败时为空 |
| `state.named_dynamic_sidereal_chart` | 命名动态 ayanamsa 恒星黄道盘摘要（`恒星黄道 · 名称 定义 · 黄经偏移 N.NNN° · 12 锚点`）；仅在 `--dynamic-ayanamsa` 启用且成功时非空 |
| `state.named_dynamic_sidereal_chart_list` | 命名动态 ayanamsa 恒星黄道盘 12 锚点黄经（`锚点 本命 N.NNN° 恒星 N.NNN°`，以 ` · ` 连接）；未启用、视图不可用或计算失败时为空 |
| `state.anchored_sidereal_chart` | 自定义 ayanamsa 锚点恒星黄道盘摘要（`恒星黄道 · 自定义锚点 JD N.NNN N.NNN° · 真/平 · 黄经偏移 N.NNN° · 12 锚点`）；仅在 `--ayanamsa-anchor` 启用且成功时非空 |
| `state.anchored_sidereal_chart_list` | 自定义锚点恒星黄道盘 12 锚点黄经（`锚点 本命 N.NNN° 恒星 N.NNN°`，以 ` · ` 连接）；未启用、视图不可用或计算失败时为空 |
| `state.draconic_chart` | 龙首盘摘要（`龙首盘 · 真交点 · 北交点 N.NNN° · 12 锚点`）；视图不可用时为空 |
| `state.draconic_chart_list` | 龙首盘黄经（`锚点 本命 N.NNN° 龙首 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.harmonic_chart` | 泛音盘摘要（`泛音盘 H5 · 12 锚点 · N 相位`）；视图不可用时为空 |
| `state.harmonic_chart_list` | 泛音盘 12 锚点黄经（`锚点 本命 N.NNN° 泛音 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.harmonic_chart_aspects` | 泛音盘锚点间相位（`锚点 相位名 锚点 分离 N.NNN° 容许 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.midpoints` | 中点表摘要（`中点表 66 对 · 12 锚点`）；视图不可用时为空 |
| `state.midpoints_list` | 中点表 66 对中点轴（`锚点/锚点 直接 N.NNN° 星座 度°分′ 宫 对点 N.NNN° 星座 度°分′ 宫`，以 ` · ` 连接）；视图不可用时为空 |
| `state.midpoint_aspects` | 中点相位摘要（`中点相位 N 条 · 容许 1.500°`）；视图不可用时为空 |
| `state.midpoint_aspects_list` | 中点相位（`锚点/锚点 相位名 触发锚点 直接/对点 中点 N.NNN° 分离 N.NNN° 容许 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.extended_midpoints` | 扩展中点表摘要（`扩展中点表 171 对 · 19 锚点`）；视图不可用时为空 |
| `state.extended_midpoints_list` | 扩展中点表 171 对中点轴（`锚点/锚点 直接 N.NNN° 星座 度°分′ 宫 对点 N.NNN° 星座 度°分′ 宫`，以 ` · ` 连接）；视图不可用时为空 |
| `state.extended_midpoint_aspects` | 扩展中点相位摘要（`扩展中点相位 N 条 · 容许 1.500°`）；视图不可用时为空 |
| `state.extended_midpoint_aspects_list` | 扩展中点相位（`锚点/锚点 相位名 触发锚点 直接/对点 中点 N.NNN° 分离 N.NNN° 容许 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.midpoint_to_midpoint_aspects` | 中点与中点相位摘要（`中点间相位 N 条 · 容许 1.500°`）；视图不可用时为空 |
| `state.midpoint_to_midpoint_aspects_list` | 中点与中点相位（`锚点/锚点 相位名 锚点/锚点 直接/对点 中点 N.NNN°/N.NNN° 分离 N.NNN° 容许 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.extended_midpoint_to_midpoint_aspects` | 扩展中点与中点相位摘要（`扩展中点间相位 N 条 · 容许 1.500°`）；视图不可用时为空 |
| `state.extended_midpoint_to_midpoint_aspects_list` | 扩展中点与中点相位（`锚点/锚点 相位名 锚点/锚点 直接/对点 中点 N.NNN°/N.NNN° 分离 N.NNN° 容许 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.dial90` | 90°盘摘要（`90°盘 12 锚点 · N 接触 · M 图像 · 容许 1.000°`）；视图不可用时为空 |
| `state.dial90_list` | 90°盘 12 锚点位置（`锚点 黄经 N.NNN° 盘位 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.dial90_contacts` | 90°盘硬相位接触（`锚点 相位名 锚点 分离 N.NNN° 容许 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.dial90_midpoint_tree` | 90°盘中点树（`焦点 锚点/锚点 相位名 中点 N.NNN° 盘位 N.NNN° 分离 N.NNN° 容许 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.folded_dial` | 45°折叠盘摘要（`45°折叠盘 12 锚点 · N 接触 · M 图像 · 容许 1.000°`）；视图不可用时为空 |
| `state.folded_dial_list` | 45°折叠盘 12 锚点位置（`锚点 黄经 N.NNN° 盘位 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.folded_dial_contacts` | 45°折叠盘数值精确角接触（`锚点 锚点 精确 N.NNN° 分离 N.NNN° 容许 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.folded_dial_midpoint_tree` | 45°折叠盘中点树（`焦点 锚点/锚点 精确 N.NNN° 中点 N.NNN° 盘位 N.NNN° 分离 N.NNN° 容许 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.extended_dial90` | 扩展 90°盘摘要（`扩展 90°盘 19 锚点 · N 接触 · M 图像 · 容许 1.000°`）；视图不可用时为空 |
| `state.extended_dial90_list` | 扩展 90°盘 19 锚点位置（`锚点 黄经 N.NNN° 盘位 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.extended_dial90_contacts` | 扩展 90°盘硬相位接触（`锚点 相位名 锚点 分离 N.NNN° 容许 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.extended_dial90_midpoint_tree` | 扩展 90°盘中点树（`焦点 锚点/锚点 相位名 中点 N.NNN° 盘位 N.NNN° 分离 N.NNN° 容许 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.extended_folded_dial` | 扩展折叠盘摘要（`扩展 45°折叠盘 19 锚点 · N 接触 · M 图像 · 容许 1.000°`）；视图不可用时为空 |
| `state.extended_folded_dial_list` | 扩展折叠盘 19 锚点位置（`锚点 黄经 N.NNN° 盘位 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.extended_folded_dial_contacts` | 扩展折叠盘数值精确角接触（`锚点 锚点 精确 N.NNN° 分离 N.NNN° 容许 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.extended_folded_dial_midpoint_tree` | 扩展折叠盘中点树（`焦点 锚点/锚点 精确 N.NNN° 中点 N.NNN° 盘位 N.NNN° 分离 N.NNN° 容许 N.NNN°`，以 ` · ` 连接）；视图不可用时为空 |
| `state.zodiacal_releasing` | 黄道释放当前 L1..L4 周期（目标年龄、起运 lot 与起运星座、各层星座/年主/起止年/峰值与 LB 标记）；视图不可用时为空 |
| `state.zodiacal_releasing_periods` | 黄道释放 12 个 L1 主周期表（“星座 年主 起–止 年”，以 ` · ` 连接）；视图不可用时为空 |
| `state.decennials` | 希腊十年当前 L1..L4 周期（目标年龄、昼夜、起运主宰与规则、各层主宰/起止年）；视图不可用时为空 |
| `state.decennials_periods` | 希腊十年 7 个 L1 主周期表（“主宰 起–止 年”，以 ` · ` 连接）；视图不可用时为空 |
| `state.solar_arc` | 太阳弧信息（本命/目标/推进/年龄/太阳弧/留空说明）；目标早于本命或排盘失败时为空 |
| `state.composite` | 组合盘信息（第一盘/第二盘 UT1、地点一/地点二、合成说明）；不可用时为空 |
| `state.davison` | 戴维森时空盘信息（第一盘/第二盘 UT1、地点一/地点二、中点说明）；不可用时为空 |
| `state.marks` | 两方马盘信息（第一方/第二方马盘 UT1 与马盘地点、关系盘 UT1、地点一/地点二、二次中点说明）；不可用时为空 |
| `state.relocation` | 重置盘信息（本命地点、重置地点、上升与中天的本命/重置对照、仅换地点说明）；视图不可用时为空 |
| `state.relationship` | 关系盘信息（第一盘/第二盘 UT1、地点一/地点二、跨盘说明）；不可用时为空 |
| `state.comparison` | 比较盘信息（第一盘/第二盘时间、地点、上升/中天/宫制四行）；不可用时为空 |
| `state.comparison_aspects` | 比较盘两列盘内相位文本表内容，格式为“第一盘：… | 第二盘：…”，行间以“ · ”分隔；不可用时为空 |
| `state.relationship_partner_ascendant` | 关系盘第二盘上升（星座度数文本）；关系盘视图不可用时为空；切换盘种后仍保留最近构建的关系盘视图状态 |
| `state.relationship_partner_midheaven` | 关系盘第二盘中天（星座度数文本）；关系盘视图不可用时为空；切换盘种后仍保留最近构建的关系盘视图状态 |
| `state.relationship_partner_houses` | 关系盘第二盘十二宫宫头，格式 `1宫 天秤 27°25′ · … · 12宫 天秤 1°48′`；关系盘视图不可用时为空；切换盘种后仍保留最近构建的关系盘视图状态 |
| `state.relationship_aspect_count` | 当前关系盘跨盘相位条数（应用筛选后）；关系盘视图不可用时为 `0`；切换盘种后仍保留最近构建的关系盘视图状态 |
| `state.relationship_aspects` | 当前关系盘跨盘相位文本，格式如 `日月 六合 58.3°/1.7° · 日水 刑相 96.1°/6.1°`（` · ` 分隔，筛选后只含保留项）；关系盘视图不可用时为空；切换盘种后仍保留最近构建的关系盘视图状态 |
| `state.relationship_filter_label` | 已提交的关系盘相位筛选文本，如 `合冲刑`、`日`、`合冲刑 · 月`；无筛选或关系盘视图不可用时为空 |
| `state.relationship_filter_open` | 关系盘相位筛选面板是否展开（`true`/`false`） |
| `state.relationship_filter_aspect` | 筛选面板草稿分组序号：`0` 全部、`1` 合冲刑、`2` 六合拱；关闭面板后保留草稿值 |
| `state.relationship_filter_body` | 筛选面板草稿星体序号：`0` 全部、`1` 日、`2` 月、`3` 水、`4` 金、`5` 火、`6` 木、`7` 土、`8` 天、`9` 海、`10` 冥（与 `western::kBodyOrder` 一致）；关闭面板后保留草稿值 |

`input.*` 只在面板打开时投影。`state.input_time_basis` 与
`state.input_house_system` 反映面板/输入草稿，即使已取消也可能保留上次
草稿值；`state.input_house_system` 与 `state.house_system` 使用相同的
24 种规范 id（见上表）。已提交值以 `state.time_basis` 与
`state.house_system` 为准。
`state.input_day_birth` 同样是面板草稿，已提交值以 `state.day_birth` 为准；
`state.guaqi` 由已提交年干、昼夜和命盘中的太阳/太阴宫支计算。
`state.time_text` 使用应用的民用时格式（秒与日期之间是空格；解析同时
接受 `T` 分隔）。空的文本字段表示保持当前 TDB/UT1，不一定表示没有
已提交的民用时间。

`state.time_text` 与 `state.local_time_text` 是两个独立字段：前者是星盘
时刻，后者是四柱用时。四柱用时启用时，规则摘要由 `state.rule_subtitle`
显示完整四柱；清空四柱用时后 `state.four_pillars_active` 为 `false`、
`state.four_pillars` 为空，但已推算的年/月/时柱会保留为显式规则，摘要
变为“显式 …”。年/月/时柱相关快捷键在四柱模式下暂停。四柱用时启用时，
`state.pillars_shensha_bridge(+_list)` 与 `state.pillars_huayao_bridge(+_list)`
给出由领域 `shensha_input`/`shensha` 与 `huayao_input`（`life_branch` 取命盘
`life.palace`）/`huayao` 直接桥接的结果（不取显式活动柱）；清空四柱用时后
这四个状态同步恢复为空字符串，而既有按活动规则计算的化曜/神煞面板与
流年神煞环状态仍按保留的显式年/月/时柱工作（见
[ADR-0559](adr/0559-four-pillars-shensha-huayao-bridge.md)）。
`state.day_birth` 与 `state.guaqi` 反映已提交的昼夜和卦气摘要；日月宫
来自当前命盘。
`state.life_self` 对应应用命宫/身宫宫度摘要：由当前七政视图调用
`life_self_summary(chart)` 生成 `命宫 宫支 · 宫主 X · 度主 Y · 身宫 宫支 ·
宫主 X · 度主 Y`，如 `命宫 申 · 宫主 水 · 度主 水 · 身宫 卯 · 宫主 火 ·
度主 日`；`state.life_self_list` 为两条完整文本（如
`命宫 申 阳 宫主 水 度主 水 参水 1.86 古度 · 身宫 卯 阴 宫主 火 度主 日
房日 4.74 古度`）。只读；七政视图不可用或摘要计算失败时为空；不改变
页面、盘种或视觉。
`state.wuxing_relations` 对应应用五行生克与命宫恩用仇难视图：调用
`life_palace_wuxing_relations(chart.life.palace)` 生成命宫五行与恩、用、
仇、难四类星曜文本，如 `命宫 申 水 · 恩 金 · 用 木、炁 · 仇 火、罗 · 难
土、计`；`state.wuxing_relations_list` 为四条完整文本（如
`恩 金 · 用 木、炁 · 仇 火、罗 · 难 土、计`），星曜按 `ChartBody` 顺序
以 `、` 连接。只读；七政视图不可用或计算失败时为空；不改变页面、盘种
或视觉。
`state.dian` 对应应用七政升殿视图：对每颗星调用三参数
`dignity_set(body, palace, mansion)`（先六种宫支表状态，再按宿度主判定
“殿”），含 `DignityState::Dian` 的星曜按 `ChartBody` 顺序收集为
`星曜单字 宿名`（如示例盘 `木 井`）；摘要为 `升殿 N 曜`，无升殿为
`无升殿`，`state.dian_list` 以 ` · ` 连接。只读；七政视图不可用或计算
失败时为空；不改变页面、盘种或视觉。
`state.star_patterns` 由当前命盘调用
`star_patterns(chart, StarPatternContext{month_branch, day_birth, year_stem, year_branch, hour_branch})`
生成（月支取当前四柱/节气月支或显式规则输入，昼夜取已提交值，年柱取
当前活动年柱，时支取当前命盘时支），含
144 条命名规则与 244 个参数化展开（共 388 个可命中项；第十二批
的孤月独明/木月清贵另由命盘日月黄经差判定月相，缺黄经时不命中）；
页面按吉格/忌格/未分分组显示左栏摘要
（最多八行，超过八行以“…”截断），`state.star_pattern_summary` 以换行
连接这些非空摘要行，该状态与 `state.star_patterns` 分别保留展示文本
与完整名单供 LAP 核对；`state.star_pattern_natures`
按同一顺序给出 `吉`/`忌`/`未分`。无命中时名单状态为空，页面与摘要状态
显示
“星格：无命中（144 条命名规则与参数化展开）”；七政视图不可用时名单与摘要状态
同样为空。该状态与
`state.guaqi` 一样由当前七政视图给出，不随盘种菜单切换自动清空。
`state.current_date`/`state.current_lunar`/`state.current_year_pillar`/
`state.current_lunar_month_day`/`state.current_age`/
`state.current_limits` 给出视图重建时的本机当前公历日期、农历日期、
当前年柱、农历月日、当前虚岁与当前虚岁的限；公历/农历日期、年柱与
月日与出生时刻、流年虚岁无关，当前虚岁与当前限随出生年份更新；
年柱按当前本地日期以立春为界，可能与农历年不同；当前年柱与农历月日
只影响中心提示当前块（与虚岁、当前限一起显示，所选流年虚岁等于
当前虚岁时不追加该块），不写入 `flow_age`，也不改变流年选择；
当前日期与虚岁还用于左栏今日行，当前虚岁在未选流年时默认高亮大限/
年格；
`state.flow_age`、`state.flow_year`、
`state.flow_limit_house`、
`state.flow_child_limit`、`state.flow_small_limit`、`state.flow_month_limit`、
`state.flow_fly_limit`、
`state.flow_shensha` 与
`state.flow_after_shensha`/`state.flow_extra_shensha`/`state.flow_aux_shensha`
反映已提交的流年虚岁、
推得的年柱、所在大限宫、童限宫、小限宫、月限宫（仅当前虚岁）、飞限宫与
流年神煞；它们影响起岁环高亮
（大限宫段与年格）、圆心摘要、左栏命身块末行与盘圈的流年神煞环，
不改变星盘、四柱或卦气。流年虚岁按当前大限总区间校验；改变时支会
清除已应用的流年选择及对应大限宫、童限、小限与流年神煞。
`state.flow_age` 为空时，若 `state.current_age` 落在某大限区间内，起岁环
仍按当前虚岁默认高亮大限宫段与年格（ADR-0153）；该默认高亮不填入
`state.flow_age`，也不改变上述流年状态。
`state.return_target_text` 是已提交的返照目标文本，留空表示默认下一返照。
`state.solar_return`/`state.lunar_return` 对应两个已构建的返照视图，格式
如 `本命 UT1 2025-11-21 00:00:00 · 返照 UT1 2026-11-21 05:45:31 ·
目标 UT1 2026-11-21 00:00:00 · 相差 0.240 天`；目标留空时末尾还有
`说明 目标留空，取下一返照`。返照目标填写值若前后 30 天内无返照，该
状态为空，返照页显示不可用。
`state.mundane_chart` 对应应用独立天象单盘语义视图：目标时刻为空时取
星盘时刻，否则取共享目标时刻的 TDB/UT1/TT，以本命地点与宫制调用
`make_western_view_model` 构建该时刻/地点的独立单盘；格式为 `天象单盘 ·
<宫制> · UT1 … · 北纬 … · 东经 …`；
`state.mundane_chart_bodies` 为十曜 `星体名 星座度数 宫位`（如 `太阳
天蝎 28°55′ 3宫`），`state.mundane_chart_aspects` 为盘内相位文本（如
`日月 合相 7.8°/7.8°`）。只读；不改变页面、盘种或视觉。

`state.transit` 对应已构建的流年视图，格式为 `本命 UT1 … · 流年 UT1 … ·
流年上升 … · 流年中天 …`；目标时刻留空时末尾还有 `说明 目标时刻留空，
取星盘时刻`。目标时刻填写值不可换算、流年或流年自身排盘失败或 Placidus
极区不可定义时该状态为空，流年页显示不可用；流年自身宫头、十曜自身宫位
与星体间相位只在页面展示，不扩充该状态。
`state.progression` 对应已构建的推运视图，格式为 `本命 UT1 … · 目标
UT1 … · 推运 UT1 … · 年龄 … 年`；目标留空时末尾还有 `说明 目标时刻
留空，取星盘时刻`。目标早于本命时按逆向次限推运计算，年龄为负并带
“（逆向）”（如 `-5.583 年（逆向）`）。目标不可换算或推运排盘失败时该
状态为空，推运页显示不可用。
`state.tertiary_progression` 对应三限 T I 视图，格式同 `state.progression`
但第四行是“月数 … 月”（负值带“（逆向）”，如 `-401.000 月（逆向）`），
目标留空时同样追加“说明 目标时刻留空，取星盘时刻”；有本命福点时也追加
“本命福点”行。`state.tertiary_progression_aspects` 为该视图推运→本命
跨盘相位文本（前缀“三”，以 ` · ` 连接）。三限视图在应用内以
`allow_converse=true` 构建；两份状态只读，不改变页面、盘种或视觉。

`state.tertiary_ii_progression` 对应三限 T II/minor 视图（默认 1 朔望月
= 1 回归年），格式同 `state.tertiary_progression` 但第四行是“年数 …
年”（负值带“（逆向）”，如 `-401.000 年（逆向）`）；目标时刻与 T I
共用，目标留空时同样追加“说明 目标时刻留空，取星盘时刻”；
`state.tertiary_ii_progression_aspects` 为该视图推运→本命跨盘相位文本
（前缀“三”）。只读；不改变页面、盘种或视觉。

`state.primary_directions` 对应本命视图的主限方向汇总，由应用按启动参数
`--primary-direction-time-key` 选定选项（默认 `PrimaryDirectionOptions`：
1°/年、365.2422 天/年、`InMundo`；Naibod 为 `360/365.2422` ≈
0.9856473°/年）与显式 `NodeModel::TrueNode` 调用二十四个主限方向 API 得到；
格式为
`角度 40 条 · 直接弧 3.674°–357.062° · 星对 90 条 · … · 世界 90 条 ·
直接弧 0.122°–301.340° · 世界反平行 90 条 · 直接弧 0.736°–353.510° ·
… · 辅助点 40 条 · 直接弧 0.063°–87.062° · 映点 200 条 · 直接弧
0.074°–71.646° · 宫头映点 240 条 · 直接弧 0.313°–86.562° · 月虚点
（真交点） 60 条 · … · 恒星 600 条 · … · 中点
1320 条 · 直接弧 0.002°–86.702° · 扩展中点 3420 条 · 直接弧
0.002°–87.062° · 恒星至角度 240 条 · 直接弧 1.529°–357.014° · 恒星之间
3540 条 · 直接弧 0.055°–85.485° · 恒星至宫头 720 条 · 直接弧
1.101°–357.014° · 恒星至七点 420 条 · 直接弧 0.090°–85.385° · 恒星至
辅助点 240 条 · 直接弧 1.205°–87.014° · 恒星至中点 7920 条 · 直接弧
0.002°–88.225° · 恒星至映点 1200 条 · 直接弧 0.024°–85.671° · 恒星至
宫头映点 1440 条 · 直接弧 0.601°–87.971° · 恒星至虚点 360 条 · 直接弧
0.111°–85.149°`（空族仅 `N 条`）。
`state.primary_angle_directions` 为四角方向 40 条文本，格式如
`日→中天 直接 176.448° 逆向 183.552°`。
`state.primary_angle_years` 为同一 40 条按 `--primary-direction-time-key`
选定时间键换算的年数与 TDB 符号日期，默认首条 `日→中天 直接 176.448 年
（JD 2525446.812） 逆向 183.552 年（JD 2393959.620）`，Naibod 首条
`179.018 年`、Cardan 首条 `178.833 年`；以 ` · ` 连接，逆向年数取非负
绝对值，主限视图不可用时为空。
`state.primary_direction_options` 回显本次采用的选项：
`Ptolemy 键 · 1.000000°/年 · 365.2422 天/年 · 实际位置`（默认）或
`Naibod 键 · 0.985647°/年 · 365.2422 天/年 · 实际位置`（启动参数
`--primary-direction-time-key naibod`）或
`Cardan 键 · 0.986667°/年 · 365.2422 天/年 · 实际位置`（启动参数
`--primary-direction-time-key cardan`），速率不等于三种具名键时显示
`自定义速率`。主限方向在本命视图初始构建与每次重建时计算；任一方向族
失败时四份状态为空，既有页面与其他状态不变。

`state.regiomontanus_directions` 对应应用 Regiomontanus 极球法星体间
主限语义视图：按启动参数 `--primary-direction-time-key` 选定选项调用
`primary_directions_between_bodies_regiomontanus(chart, options)`，
格式如 `十曜 · 90 条 Regiomontanus 极球法主限弧`；
`state.regiomontanus_directions_list` 为 90 条 4623 字符（首条
`太阳→月亮 直接 7.226° 7.226 年 逆向 352.774° 352.774 年`）。
`state.regiomontanus_cusp_directions` 对应宫头语义视图：调用
`primary_directions_to_house_cusps_regiomontanus(chart, options)`，格式
如 `十曜 · 12 宫头 · 120 条 Regiomontanus 极球法主限方向`；
`state.regiomontanus_cusp_directions_list` 为 120 条 6271 字符（首条
`太阳→第1宫 直接 86.448° 86.448 年 逆向 273.552° 273.552 年`）。
以上四份状态只读；本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.regiomontanus_lunar_point_directions` 对应应用 Regiomontanus 月球
虚点主限语义视图：以星历 provider 与启动参数
`--primary-direction-time-key` 选定选项调用
`primary_directions_to_lunar_points_regiomontanus(provider, chart,
NodeModel::TrueNode, options)`（应用显式选择真交点），格式如
`十曜 · 6 月球虚点 · 60 条 Regiomontanus 极球法主限弧`；
`state.regiomontanus_lunar_point_directions_list` 为 60 条 3135 字符
（首条 `太阳→北交点 直接 109.741° 109.741 年 逆向 250.259° 250.259 年`，
末条 `冥王星→真近地点 直接 112.064° 112.064 年 逆向 247.936° 247.936
年`）。以上状态只读；本命视图缺失或计算失败时为空；不改变页面、盘种或
视觉。

`state.regiomontanus_antiscion_directions` 对应应用 Regiomontanus 映点
与对映点主限语义视图：按启动参数 `--primary-direction-time-key` 选定
选项调用 `primary_directions_to_antiscia_regiomontanus(chart, options)`，
格式如 `十曜 · 20 映点 · 200 条 Regiomontanus 极球法主限弧`；
`state.regiomontanus_antiscion_directions_list` 为 200 条 10969 字符
（首条 `太阳→太阳 映点 直接 66.603° 66.603 年 逆向 293.397° 293.397
年`，末条 `冥王星→冥王星 对映点 直接 111.182° 111.182 年 逆向
248.818° 248.818 年`）。以上状态只读；本命视图缺失或计算失败时为空；
不改变页面、盘种或视觉。

`state.regiomontanus_house_cusp_antiscion_directions` 对应应用
Regiomontanus 宫头映点与对映点主限语义视图：按启动参数
`--primary-direction-time-key` 选定选项调用
`primary_directions_to_house_cusp_antiscia_regiomontanus(chart, options)`，
格式如 `十曜 · 24 宫头映点 · 240 条 Regiomontanus 极球法主限弧`；
`state.regiomontanus_house_cusp_antiscion_directions_list` 为 240 条
13385 字符（首条 `太阳→第1宫 映点 直接 153.052° 153.052 年 逆向
206.948° 206.948 年`，末条 `冥王星→第12宫 对映点 直接 294.886°
294.886 年 逆向 65.114° 65.114 年`）。以上状态只读；本命视图缺失或
计算失败时为空；不改变页面、盘种或视觉。

`state.regiomontanus_lot_directions` 对应应用 Regiomontanus 七赫尔墨斯
点主限语义视图：按启动参数 `--primary-direction-time-key` 选定选项调用
`primary_directions_to_hermetic_lots_regiomontanus(chart, options)`，格式
如 `十曜 · 7 赫尔墨斯点 · 70 条 Regiomontanus 极球法主限弧`；
`state.regiomontanus_lot_directions_list` 为 70 条 3628 字符（首条
`太阳→福点 直接 266.005° 266.005 年 逆向 93.995° 93.995 年`，末条
`冥王星→复仇点 直接 57.872° 57.872 年 逆向 302.128° 302.128 年`）。
以上状态只读；本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.regiomontanus_auxiliary_point_directions` 对应应用 Regiomontanus
四辅助点主限语义视图：按启动参数 `--primary-direction-time-key` 选定
选项调用
`primary_directions_to_auxiliary_points_regiomontanus(chart, options)`，
格式如 `十曜 · 4 辅助点 · 40 条 Regiomontanus 极球法主限弧`；
`state.regiomontanus_auxiliary_point_directions_list` 为 40 条 2087 字符
（首条 `太阳→宿命点 直接 123.302° 123.302 年 逆向 236.698° 236.698
年`，末条 `冥王星→西降点 直接 25.386° 25.386 年 逆向 334.614° 334.614
年`）。以上状态只读；本命视图缺失或计算失败时为空；不改变页面、盘种或
视觉。

`state.regiomontanus_midpoint_directions` 对应应用 Regiomontanus 本命中
点主限语义视图：按启动参数 `--primary-direction-time-key` 选定选项调用
`primary_directions_to_midpoints_regiomontanus(chart, options)`，格式如
`十曜 · 66 对中点 · 1320 条 Regiomontanus 极球法主限弧`；
`state.regiomontanus_midpoint_directions_list` 为 1320 条 73963 字符
（首条 `太阳→太阳/月亮 直接 4.058° 4.058 年 逆向 355.942° 355.942 年`，
末条 `冥王星→上升/中天 对点 直接 341.635° 341.635 年 逆向 18.365°
18.365 年`）。以上状态只读；本命视图缺失或计算失败时为空；不改变页面、
盘种或视觉。

`state.regiomontanus_extended_midpoint_directions` 对应应用 Regiomontanus
扩展中点主限语义视图：按启动参数 `--primary-direction-time-key` 选定
选项调用
`primary_directions_to_extended_midpoints_regiomontanus(chart, options)`，
格式如
`十曜 · 171 对扩展中点 · 3420 条 Regiomontanus 极球法主限弧`；
`state.regiomontanus_extended_midpoint_directions_list` 为 3420 条 193281
字符（首条 `太阳→太阳/月亮 直接 4.058° 4.058 年 逆向 355.942° 355.942
年`，末条 `冥王星→胜利点/复仇点 对点 直接 151.623° 151.623 年 逆向
208.377° 208.377 年`）。以上状态只读；本命视图缺失或计算失败时为空；
不改变页面、盘种或视觉。

`state.regiomontanus_fixed_star_directions` 对应应用 Regiomontanus 十曜至
固定恒星主限语义视图：按启动参数 `--primary-direction-time-key` 与默认
`FixedStarPositionOptions` 调用
`primary_directions_to_fixed_stars_regiomontanus(provider, chart, options,
star_options)`，格式如
`十曜 · 60 固定恒星 · 600 条 Regiomontanus 极球法主限弧`；
`state.regiomontanus_fixed_star_directions_list` 为 600 条 33751 字符
（首条 `太阳→Achernar 直接 147.983° 147.983 年 逆向 212.017° 212.017
年`，末条 `冥王星→Zubeneschamali 直接 284.732° 284.732 年 逆向
75.268° 75.268 年`）。以上状态只读；本命视图缺失或计算失败时为空；
不改变页面、盘种或视觉。

`state.regiomontanus_fixed_star_lot_directions` 对应应用 Regiomontanus 固定
恒星至七赫尔墨斯点主限语义视图：按启动参数 `--primary-direction-time-key`
与默认 `FixedStarPositionOptions` 调用
`primary_directions_from_fixed_stars_to_hermetic_lots_regiomontanus(provider,
chart, options, star_options)`，格式如
`60 固定恒星 · 7 赫尔墨斯点 · 420 条 Regiomontanus 极球法主限弧`；
`state.regiomontanus_fixed_star_lot_directions_list` 为 420 条 23812 字符
（首条 `Achernar→福点 直接 118.022° 118.022 年 逆向 241.978° 241.978
年`，末条 `Zubeneschamali→复仇点 直接 133.141° 133.141 年 逆向
226.859° 226.859 年`）。以上状态只读；本命视图缺失或计算失败时为空；
不改变页面、盘种或视觉。

`state.regiomontanus_fixed_star_auxiliary_point_directions` 对应应用
Regiomontanus 固定恒星至四辅助点主限语义视图：按启动参数
`--primary-direction-time-key` 与默认 `FixedStarPositionOptions` 调用
`primary_directions_from_fixed_stars_to_auxiliary_points_regiomontanus(
provider, chart, options, star_options)`，格式如
`60 固定恒星 · 4 辅助点 · 240 条 Regiomontanus 极球法主限弧`；
`state.regiomontanus_fixed_star_auxiliary_point_directions_list` 为 240 条
13697 字符（首条 `Achernar→宿命点 直接 335.319° 335.319 年 逆向 24.681°
24.681 年`，末条 `Zubeneschamali→西降点 直接 100.654° 100.654 年 逆向
259.346° 259.346 年`）。以上状态只读；本命视图缺失或计算失败时为空；
不改变页面、盘种或视觉。

`state.meridian_directions`、`state.topocentric_directions` 与
`state.koch_directions`（及各自 `_list`）分别对应 Meridian 子午法、
Topocentric 可变斜升圈法与 Koch 斜升/斜降圈法的十曜有序对主限语义视图：
按 `--primary-direction-time-key` 调用 `primary_directions_between_bodies_
meridian`/`_topocentric`/`_koch`；列表各 90 条，格式为
`太阳→月亮 直接 …° … 年 逆向 …° … 年`（以 ` · ` 连接），摘要分别为
`十曜 · 90 条 Meridian 主限弧`、`十曜 · 90 条 Topocentric 主限弧`、
`十曜 · 90 条 Koch 主限弧`。以上状态只读；本命视图缺失或计算失败时为空；
不改变页面、盘种或视觉。

`state.true_solar_arc_directions` 与 `_list` 对应真太阳弧时间键主限
语义视图：底层弧为默认 `PrimaryDirectionOptions`（InMundo）的 Placidus
星体间弧，年数由 `true_solar_arc_pair_mapping` 按星历太阳次限推进逐条求取
（非固定速率，默认 `year_days = 365.2422`），摘要 `十曜 · 90 条主限真太阳弧
方向`，列表 90 条格式同主限方向文本。只读；视图缺失或失败为空；不改页面、
盘种或视觉。

`state.mercury_motion_events` 与 `_list` 对应水星在本命时刻起
400 天窗口（TDB）内的入座与留事件视图：按 `find_planetary_motion_events`
搜索并转 UT1 民用时文本，每条含 `入座`/`留顺`/`留逆`、星座中文名与黄经
三位小数，摘要 `水星 · N 条入座与留事件`。只读；视图缺失或失败为空；
不改页面、盘种或视觉。

`state.term_distribution` 与 `_list` 对应界限分布语义视图：主程序
以默认埃及界、上升点起运、1°/年与 `max_years = 80` 调用 `term_distribution`，
每条文本含星座中文名、界限主星中文名、起止黄经与起止年龄（三位小数），
摘要 `<埃及界|托勒密界> · N 段界限分布`。只读；视图缺失或失败为空；不改
页面、盘种或视觉。

`state.circumambulations` 与 `_list` 对应界限绕行语义视图：主程序以默认
埃及界、上升点斜升起推、`--primary-direction-time-key`（默认 Ptolemy 键）
与 `max_years = 80` 调用 `western::circumambulations`；摘要如
`埃及界 · 斜升绕行 · Ptolemy 键 · 16 段`，各段文本与界限分布同格式（起止
黄经为绕行推进到达边界的黄经，起止年龄按赤道弧换算）。只读；视图缺失或
计算失败（如极圈起推点不可升）时为空；不改页面、盘种或视觉。见
[ADR-0560](adr/0560-western-circumambulations-through-bounds.md)。

`state.meridian_cusp_directions`、`state.topocentric_cusp_directions` 与
`state.koch_cusp_directions`（及各自 `_list`）对应 Meridian、Topocentric、
Koch 三体系的十曜至十二宫头主限视图：宫头取本命宫头黄经（黄纬 0），按
`--primary-direction-time-key` 构建，各 120 条、摘要 `十曜 · 12 宫头 · 120
条 <方法> 主限弧`。只读；视图缺失或失败为空；不改页面、盘种或视觉。

`state.meridian_lot_directions`、`state.topocentric_lot_directions` 与
`state.koch_lot_directions`（及各自 `_list`）对应三体系的十曜至七赫尔墨斯点
主限视图：方向点取 `hermetic_lots` 黄经（黄纬 0），按 `--primary-direction-time-key`
构建，各 70 条、摘要 `十曜 · 7 赫尔墨斯点 · 70 条 <方法> 主限弧`，条目如
`太阳→福点 直接 …° … 年 逆向 …° … 年`（见
[ADR-0563](adr/0563-western-meridian-topocentric-koch-lot-directions.md)）。
只读；视图缺失或失败为空；不改页面、盘种或视觉。

`state.meridian_auxiliary_point_directions`、`state.topocentric_auxiliary_point_directions`
与 `state.koch_auxiliary_point_directions`（及各自 `_list`）对应三体系的十曜至四
辅助点主限视图：方向点取 `auxiliary_points` 黄经（黄纬 0，其中东升点为 ADR-0215
定义的赤道上升点），按 `--primary-direction-time-key` 构建，各 40 条、摘要
`十曜 · 4 辅助点 · 40 条 <方法> 主限弧`（见
[ADR-0564](adr/0564-western-meridian-topocentric-koch-auxiliary-point-directions.md)）。
只读；视图缺失或失败为空；不改页面、盘种或视觉。

`state.meridian_antiscion_directions`、`state.topocentric_antiscion_directions` 与
`state.koch_antiscion_directions`（及各自 `_list`）对应三体系的十曜至十曜映点与
对映点主限视图：方向点取 `antiscion_positions` 十曜的映点/对映点黄经（黄纬 0），
按 `--primary-direction-time-key` 构建，各 200 条、摘要 `十曜 · 20 映点 · 200 条
<方法> 主限弧`（见
[ADR-0565](adr/0565-western-meridian-topocentric-koch-antiscia-directions.md)）。
只读；视图缺失或失败为空；不改页面、盘种或视觉。

`state.meridian_midpoint_directions`、`state.topocentric_midpoint_directions` 与
`state.koch_midpoint_directions`（及各自 `_list`）对应三体系的十曜至本命中点主限
视图：方向点取 `chart_midpoints` 的 direct/opposite 黄经（黄纬 0），按
`--primary-direction-time-key` 构建，各 1320 条（含 ` 对点` 标记）、摘要
`十曜 · 66 对中点 · 1320 条 <方法> 主限弧`（见
[ADR-0566](adr/0566-western-meridian-topocentric-koch-midpoint-directions.md)）。
只读；视图缺失或失败为空；不改页面、盘种或视觉。

`state.meridian_house_cusp_antiscion_directions` 等三组状态（及各自 `_list`）对应
三体系十曜至十二宫头映点与对映点主限视图：方向点取 `house_cusp_antiscia` 黄经
（黄纬 0），按 `--primary-direction-time-key` 构建，各 240 条、摘要
`十曜 · 24 宫头映点 · 240 条 <方法> 主限弧`（见
[ADR-0567](adr/0567-western-meridian-topocentric-koch-house-cusp-antiscia-directions.md)）。
只读；视图缺失或失败为空；不改页面、盘种或视觉。

`state.meridian_extended_midpoint_directions` 等三组状态（及各自 `_list`）对应
三体系十曜至扩展中点主限视图：方向点取 `chart_midpoints_extended` 黄经（黄纬 0），
按 `--primary-direction-time-key` 构建，各 3420 条（含 ` 对点` 标记）、摘要
`十曜 · 171 对扩展中点 · 3420 条 <方法> 主限弧`（见
[ADR-0568](adr/0568-western-meridian-topocentric-koch-extended-midpoint-directions.md)）。
只读；视图缺失或失败为空；不改页面、盘种或视觉。

`state.meridian_lunar_point_directions` 等三组状态（及各自 `_list`）对应三体系十曜至
六月球虚点主限视图：方向点取 `lunar_point_positions`（应用默认 `TrueNode`）黄经（黄纬 0），
按 `--primary-direction-time-key` 构建，各 60 条、摘要 `十曜 · 6 月球虚点 · 60 条
<方法> 主限弧`（见
[ADR-0569](adr/0569-western-meridian-topocentric-koch-lunar-point-directions.md)）。
只读；视图缺失或失败为空；不改页面、盘种或视觉。

`state.meridian_fixed_star_directions` 等三组状态（及各自 `_list`）对应三体系十曜至
六十固定恒星主限视图：方向点在 `InMundo` 下取恒星视黄经与视黄纬（`InZodiaco` 黄纬 0），不可升落或
位置圈无定义的恒星/星对跳过（摘要 `N` 为实际条数，最多 600），按 `--primary-direction-time-key` 构建
（见 [ADR-0570](adr/0570-western-meridian-topocentric-koch-fixed-star-directions.md)）。
只读；视图缺失或失败为空；不改页面、盘种或视觉。

`state.time_zone_astro` 与 `state.time_zone_astro_list` 对应本命 TDB 时刻的 IANA 时区对照
（`make_time_zone_astro_view_model`）：时区名列表由 `--time-zones` 指定（默认 8 个常用时区），显示各时区本地
民用时（含毫秒）、偏移、DST 与 UTC 闰秒（1972 起）/UT1 近似（1972 前）基准（见
[ADR-0571](adr/0571-iana-time-zone-name-and-astro-jd-bridge.md)）。只读；视图缺失或失败为空；不改页面、盘种或视觉。

`state.four_pillars_basis` 与 `state.four_pillars_basis_list` 为星盘同一 TDB 瞬间的四柱基准只读对照
（`make_four_pillars_basis_view_model`）：年/月柱按东八区节气表绝对瞬时判定，日/时柱按 `--pillar-basis`
（`beijing`/`zone`/`mean-solar`/`apparent-solar`）、`--pillar-zone`、`--pillar-late-zi` 与 `--longitude` 确定，
不影响原“四柱用时”字段（见 [ADR-0572](adr/0572-four-pillars-time-zone-and-solar-time-basis.md)）。
只读；视图缺失或失败为空；不改页面、盘种或视觉。

`state.ten_gods` 与 `state.ten_gods_list` 对应 `make_ten_gods_view_model` 的十神与藏干十神视图（复用与
`four_pillars_basis` 相同的 `--pillar-basis` 基准四柱，固定 20 条；条目内不嵌 ` · ` 以保证列表切分准确），见
[ADR-0577](adr/0577-four-pillars-ten-gods-and-hidden-stems.md)。只读；视图缺失或失败为空；不改页面、盘种或视觉。

`state.ganzhi_relations` 与 `state.ganzhi_relations_list` 对应 `make_ganzhi_relations_view_model`
（复用 `--pillar-basis` 基准四柱，前 4 条纳音、后 6 条地支两两关系），见
[ADR-0578](adr/0578-ganzhi-relations-and-nayin-names.md)。只读；视图缺失或失败为空；不改页面、盘种或视觉。

`state.stem_longevity` 与 `state.stem_longevity_list` 对应 `make_stem_longevity_view_model`
（规则取 `--long-life-rule yin-yang|wuxing`，默认 `yin-yang` 阳生阴死，见
[ADR-0580](adr/0580-ganzhi-nature-and-stem-longevity.md)）。只读；视图缺失或失败为空；不改页面、盘种或视觉。

`state.suyao` 与 `state.suyao_list` 对应 `make_suyao_view_model`（默认按星盘 `jd_tdb` 推导 UT1 后换算的农历生日求本命宿，可用 `--suyao-natal` 指定 27 宿单字名或 1..27 序号覆盖本命宿，见 [ADR-0581](adr/0581-suyao-27-mansion-three-nine-and-birth-mansion.md)）。只读；视图缺失（如闰月未指定本命宿）或失败为空；不改页面、盘种或视觉。

`state.ziping_shensha` 与 `state.ziping_shensha_list` 对应 `make_ziping_shensha_view_model`（复用基准四柱，受 `--shensha-*` 四个规则参数控制，见 [ADR-0584](adr/0584-ziping-shensha-separate-from-qizheng-99-tables.md)）。只读；视图缺失（如基准四柱不可用）或失败为空；不改页面、盘种或视觉。

`state.stem_roots_exposure` 与 `state.stem_roots_exposure_list` 对应 `make_stem_roots_exposure_view_model`（复用基准四柱，见 [ADR-0585](adr/0585-stem-roots-and-hidden-stem-exposure.md)）。只读；视图缺失或失败为空；不改页面、盘种或视觉。

`state.sun_elongation` 与 `state.sun_elongation_list` 对应 `make_sun_elongation_view_model`（由 `--sun-elongation-body` 与 `--sun-elongation-frame ecliptic|ra` 控制，见 [ADR-0582](adr/0582-planetary-sun-conjunctions-elongation-events.md)）。只读；视图不可用时为空；不改页面、盘种或视觉。

`state.planet_disk_phase`/`_list` 与 `state.greatest_elongation`/`_list` 对应 `make_planetary_phase_view_model`（大距口径由 `--elongation-measure lon|ang`、半窗宽由 `--greatest-elongation-days` 控制，见 [ADR-0583](adr/0583-planetary-phase-and-greatest-elongation.md)）。只读；视图不可用时为空；不改页面、盘种或视觉。

`state.solar_terms` 与 `state.solar_terms_list` 对应 `make_solar_terms_view_model` 的二十四节气精确
时刻表（星历地心视黄经驱动，显示时区由 `--solar-term-zone` 指定，默认 `Asia/Shanghai`，见
[ADR-0573](adr/0573-solar-term-moments-and-intervals.md)）。只读；视图缺失或失败为空；不改页面、盘种或视觉。

`state.dayun` 与 `state.dayun_list` 对应 `make_dayun_view_model` 的八字大运结果（ADR-0574），四柱基准取
`--pillar-basis`/`--pillar-zone`/`--pillar-late-zi`，顺逆性别取 `--dayun-gender`（默认 `male`），比例映射年长
取 `--dayun-year-days`（默认 365.2422），步数取 `--dayun-steps`（默认 8），交运日期按 `--solar-term-zone`
显示（见 [ADR-0574](adr/0574-dayun-onset-and-cycles.md)）。只读；视图缺失或失败为空；不改页面、盘种或视觉。

`state.topocentric_positions` 与 `state.topocentric_positions_list` 对应 `make_topocentric_positions_view_model`
的地面视位置对照：按 `--latitude`/`--longitude` 与海拔高程 `--topo-elevation`（默认 0 米）计算几何周日
视差改正后的十曜位置（见 [ADR-0575](adr/0575-topocentric-geometric-parallax-and-elevation.md)）。只读；
视图缺失或失败为空；不改地心本命盘、页面或视觉。

`state.observed_positions` 与 `state.observed_positions_list` 对应 `make_observed_positions_view_model`
（几何视差、周日光行差 `--obs-aberration`、大气折射 `--obs-refraction` 与气压温度 `--obs-pressure`/`--obs-temp`），
只读；视图缺失或失败为空；不改地心本命盘、页面或视觉（见
[ADR-0576](adr/0576-refraction-and-diurnal-aberration-chain.md)）。

`state.acg_crossings` 与 `state.acg_crossings_list` 对应 ACG 地理线交点视图 `make_western_acg_crossings_view_model`
（默认纬度上限 89°、扫描步长 0.5°，纯解析求根；只计不同星体线对，见
[ADR-0579](adr/0579-western-astrocartography-crossings.md)）。只读；视图缺失或失败为空；不改页面、盘种或视觉。

注：使用 `observe.snapshot` 的 `include` 过滤参数时，LAP 0.3 返回结果的节点列表字段名为 `result.nodes`
（解析脚本宜写 `res.get("objects") or res.get("nodes") or []` 兼容两种键）。

客户端调用 `observe.snapshot` 时，若只需少量状态节点，应传 `include` 过滤参数（例如 `--params '{"include": {"node_ids": ["qizheng:object:state.solar_terms", "qizheng:object:state.solar_terms_list"]}}'` 或 `prefixes`）按需拉取：libliui LAP 对单次响应有 4 MiB 上限（超过返回错误码 `-32002`），本应用发布大量只读列表后全量快照已会超过该上限。

`state.aspect_patterns` 对应本命视图的相位格局语义汇总，由默认
`AspectPatternOptions` 调用 `aspect_patterns` 得到；格式为
`26 条相位格局：大三角 太阳、木星、土星 · … · 星群（天蝎） 太阳、水星、金星 · …`
（成员使用中文星体名，星群带共同星座；无格局时为 `无相位格局`）。
默认不含可选五分相/七分相/Huber 族与角点/虚点参与；本命视图缺失或
格局计算失败时为空；只读，不改变页面、盘种或视觉。

`state.house_cusp_aspect_patterns` 对应本命视图的宫头参与相位格局语义
汇总，由默认 `AspectPatternOptions` 调用 `aspect_patterns_with_house_cusps`
（十曜 + 十二宫头，22 点）得到；格式如
`557 条相位格局：大三角 太阳、木星、土星 · … · 大三角 第1宫头、第5宫头、
第9宫头 · …`（宫头成员为 `第N宫头`，星群带共同星座；无格局时为
`无相位格局`）；默认不含可选五分相/七分相/Huber 族；本命视图缺失或
计算失败时为空；只读，不改变页面、盘种或视觉。
`state.hermetic_lot_aspect_patterns` 对应本命视图的七赫尔墨斯点参与
相位格局语义汇总，由默认 `AspectPatternOptions` 调用
`aspect_patterns_with_hermetic_lots`（十曜 + 七赫尔墨斯点，17 点）得到；
格式如 `51 条相位格局：大三角 太阳、木星、土星 · … · 星群（射手） 月亮、
火星、必然点、勇气点 · …`（七点成员为 `福点`、`精神点`、`爱欲点`、
`必然点`、`勇气点`、`胜利点`、`复仇点`，星群带共同星座；无格局时为
`无相位格局`）；继承 `hermetic_lots` 前提；默认不含可选五分相/七分相/
Huber 族；本命视图缺失或计算失败时为空；只读，不改变页面、盘种或
视觉。

`state.auxiliary_point_aspect_patterns` 对应本命视图的四辅助点参与相位
格局语义汇总，由默认 `AspectPatternOptions` 调用
`aspect_patterns_with_auxiliary_points`（十曜 + 四辅助点，14 点）得到；
格式如 `109 条相位格局：大三角 太阳、木星、宿命点 · … · 大十字 太阳、
天王星、东升点、西降点 · …`（辅助点成员为 `宿命点`、`反宿命点`、
`东升点`、`西降点`，星群带共同星座；无格局时为 `无相位格局`）；继承
`auxiliary_points` 前提；默认不含可选五分相/七分相/Huber 族；本命视图
缺失或计算失败时为空；只读，不改变页面、盘种或视觉。

`state.acg_lines` 对应本命十曜 ACG 语义视图，由默认
`AstrocartographyOptions`（纬度上限 89°、步长 1°）调用
`astrocartography` 得到 40 条线逐条文本；`state.acg_proximities` 由
`astrocartography_proximities` 以本命地点（`chart.request.location`）
求得；格式如
`地点 纬度 0.000° 经度 0.000° · 最近 天王星 中天 · 距离 2.938° · 最近点 纬度 0.000° 经度 -2.938°`。
两份状态只读；本命视图缺失或 ACG 计算失败时为空；空地点列表时
`state.acg_proximities` 为空、`state.acg_lines` 仍 40 条；不改变页面、
盘种或视觉。

`state.solar_time` 对应应用真太阳时、平太阳时与均时差语义视图：依次
调用 `apparent_solar_time(chart)`、`mean_solar_time(chart)` 与
`equation_of_time(chart)`（真 − 平，(−12,12]）；摘要如 `真太阳时 0.237
时 · 平太阳时 0.000 时 · 均时差 0.237 时`，
`state.solar_time_list` 如 `真太阳时 时角 183.552° · 0.237 时 · 平太阳时
0.000 时 · 均时差 0.237 时 · 3.552° · 14.207 分`（三行 `标签 值` 以
` · ` 连接）。只读；本命视图缺失或计算失败时为空；不含时区、夏令时、
民用日期或城市库；不改变页面、盘种或视觉。

`state.fixed_stars` 对应本命固定恒星视位置语义视图：以默认
`FixedStarPositionOptions`（太阳引力偏折开启）对 60 颗 BSC5 子集恒星
调用 `fixed_star_position(provider, star, chart.request.jd_tdb, options)`
生成英文常用名与日期真黄道/真赤道视位置；格式如
`60 颗固定恒星：Achernar 黄经 345.683° 黄纬 -59.384° 赤经 24.681° 赤纬 -57.107° · …`。
只读；本命视图缺失或任一恒星计算失败时为空；不改变页面、盘种或视觉。

`state.fixed_star_declination_aspects` 对应应用固定恒星赤纬平行/反平行
语义视图：以默认 `FixedStarDeclinationAspectOptions`（`orb_deg=1.2°`）
调用 `fixed_star_declination_aspects(provider, chart, options)`；摘要如
`60 颗固定恒星 · 12 锚点 · 容许 1.200° · 30 条赤纬平行反平行`，
`state.fixed_star_declination_aspects_list` 首条 `Acubens 平行 上升 恒星
赤纬 11.757° 锚点赤纬 12.141° 偏差 0.383°`；`state.fixed_star_latitude_aspects`/
`_list` 同构（`fixed_star_latitude_aspects`、黄纬、24 条）；恒星之间
`state.fixed_star_pair_declination_aspects`/`_list` 与
`state.fixed_star_pair_latitude_aspects`/`_list` 调用
`fixed_star_pair_declination_aspects`/`fixed_star_pair_latitude_aspects`
（`jd_tdb`、74 对与 59 对）；四组均只读，本命视图缺失或计算失败时为空，
不改变页面、盘种或视觉。

`state.fixed_star_aspects` 对应应用固定恒星黄经相位语义视图：以默认
`FixedStarAspectOptions`（默认 `AspectOrbs` 五项主相位容许度）调用
`fixed_star_aspects(provider, chart, options)`，对 60 颗 BSC5 子集恒星
与 12 个锚点（十曜、上升、中天）取每对最佳黄经相位；格式如
`60 颗固定恒星 · 12 锚点 · 229 条黄经相位`；
`state.fixed_star_aspects_list` 为 229 条（首条 `Achernar 拱相 金星
分离 118.054° 容许 1.946°`）。只读；本命视图缺失或计算失败时为空；
不改变页面、盘种或视觉。

`state.phased_aspects` 对应应用星体容许度与入相/出相语义视图：以默认
`PhasedAspectOptions`（Lilly 七政容许度 `{15,12,7,7,8,9,9,0,0,0}`、
`Moiety`；三王默认 0 不参与）调用 `phased_aspects(chart, options)`；
格式如 `十曜 · 星体容许度 · 11 条入相出相相位`；
`state.phased_aspects_list` 首条 `太阳 合相 月亮 出相 分离 7.779° 偏差
7.779° 容许 13.500°`（第一星体中文名、相位中文名、第二星体中文名、入相/
出相/无、实际角距、偏差与容许度上限）。只读；本命视图缺失或计算失败
时为空；不改变页面、盘种或视觉。
`state.house_cusp_phased_aspects` 对应应用宫头之间入相/出相语义视图：以
默认 `AspectOrbs` 调用 `house_cusp_phased_aspects`（Sunshine 两解走带
provider 重载、由星历在 `jd_tdb ± 0.001` 天求太阳视赤纬），按
`first < second` 宫头对生成 `第N宫头 相位名 第M宫头 入相/出相 分离 X.XXX°
偏差 Y.YYY°`；
格式如 `12 宫头 · 相位容许度 · 42 条入相出相相位`；
`state.house_cusp_phased_aspects_list` 为 42 条（首条 `第1宫头 六合
第3宫头 入相 分离 64.362° 偏差 4.362°`）。只读；本命视图缺失或计算失败
时为空；不改变页面、盘种或视觉。

`state.chart_point_aspects` 对应应用角度参与黄经相位语义视图：以默认
`AspectOrbs`（五主相位，容许度逐项覆盖，次相位字段显式启用）调用
`chart_point_aspects(chart, orbs)`，对十曜、上升与中天 12 个锚点生成每条
`太阳 刑相 上升 分离 123.456° 容许 45.678°`；格式如
`十曜、上升与中天 · 34 条黄经相位`；`state.chart_point_aspects_list` 为
1120 字符（首条 `太阳 合相 月亮 分离 7.779° 容许 7.779°`，含上升与中天
条目）。只读；本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.house_cusp_aspects` 对应应用宫头参与黄经相位语义视图：以默认
`AspectOrbs`（五主相位，容许度逐项覆盖，次相位字段显式启用）调用
`house_cusp_aspects(chart, orbs)`，对十曜与十二宫头 22 个
`AspectPatternHouseMember` 锚点生成每条
`太阳 合相 第1宫头 分离 123.456° 容许 45.678°`；格式如
`十曜与十二宫头 · 119 条黄经相位`；`state.house_cusp_aspects_list` 为
4198 字符（首条 `太阳 合相 月亮 分离 7.779° 容许 7.779°`，含第 1..12
宫头条目）。只读；本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.lunar_point_aspects` 对应应用月球虚点参与黄经相位语义视图：以默认
`AspectOrbs`（五主相位，容许度逐项覆盖，次相位字段显式启用）与
`NodeModel::TrueNode` 调用 `lunar_point_aspects(provider, chart,
node_model, orbs)`，对十曜与六月球虚点 16 个 `AspectPatternMember` 锚点
生成每条 `太阳 拱相 北交点 分离 119.000° 容许 1.000°`（十曜按
`kBodyOrder` 中文名、虚点按 `lunar_point_name`、相位中文名、实际角距与
容许度三位小数）；格式如 `十曜与六月球虚点 · 真交点 · 65 条黄经相位`；
`state.lunar_point_aspects_list` 为 2199 字符（首条 `太阳 合相 月亮
分离 7.779° 容许 7.779°`）。只读；本命视图缺失或计算失败时为空；不改变
页面、盘种或视觉。

`state.hermetic_lot_aspects` 对应应用七赫尔墨斯点参与黄经相位语义视图：
以默认 `AspectOrbs`（五主相位，容许度逐项覆盖，次相位字段显式启用）调用
`hermetic_lot_aspects(chart, orbs)`，对十曜与七赫尔墨斯点 17 个
`AspectPatternLotMember` 锚点生成每条 `太阳 拱相 福点 分离 119.000°
容许 1.000°`（十曜按 `kBodyOrder` 中文名、七点按 `lot_name`、相位中文名、
实际角距与容许度三位小数）；格式如 `十曜与七赫尔墨斯点 · 昼盘 · 55 条
黄经相位`（夜盘时为 `夜盘`）；`state.hermetic_lot_aspects_list` 为 1830
字符（首条 `太阳 合相 月亮 分离 7.779° 容许 7.779°`）。只读；本命视图
缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.auxiliary_point_aspects` 对应应用四辅助点参与黄经相位语义视图：
以默认 `AspectOrbs`（五主相位，容许度逐项覆盖，次相位字段显式启用）调用
`auxiliary_point_aspects(chart, orbs)`，对十曜与四辅助点 14 个
`AspectPatternAuxiliaryPointMember` 锚点生成每条 `太阳 拱相 宿命点
分离 119.000° 容许 1.000°`（十曜按 `kBodyOrder` 中文名、四辅助点按
`auxiliary_point_name`、相位中文名、实际角距与容许度三位小数）；格式如
`十曜与四辅助点 · 47 条黄经相位`；`state.auxiliary_point_aspects_list`
为 1578 字符（首条 `太阳 合相 月亮 分离 7.779° 容许 7.779°`）。只读；
本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.transit_angle_aspects` 对应应用流年角度相位语义视图：以默认
`TransitSearchOptions`（步长 0.5 天、事件上限 1024、五主相位，次相位字段
显式启用）在流年太阳、本命 `request.jd_tdb` 起 365.2422 天上调用
`find_transit_angle_aspects(provider, chart, Body::Sun, start, end,
options)`，每条 `2025-11-24 08:51:58 UT1 太阳 冲相 中天 分离 180.000°
容许 0.000°`（UT1 民用时间、流年体中文名、相位中文名、上升/中天、实际
角距与残差三位小数）；格式如 `流年 太阳 · 上升与中天 · 16 条黄经相位`；
`state.transit_angle_aspects_list` 为 897 字符（首条 `2025-11-24 08:51:58
UT1 太阳 冲相 中天 分离 180.000° 容许 0.000°`，含上升与中天条目）。只读；
本命视图缺失或计算失败时为空；不改变页面、盘种或视觉；交互式流年搜索
面板仍只搜索流年星体→本命十曜（见 `state.transit_search`）。

`state.transit_house_cusp_aspects` 对应应用流年宫头相位语义视图：以默认
`TransitSearchOptions`（步长 0.5 天、事件上限 1024、五主相位，次相位字段
显式启用）在流年太阳、本命 `request.jd_tdb` 起 365.2422 天上调用
`find_transit_house_cusp_aspects(provider, chart, Body::Sun, start, end,
options)`，每条 `2025-11-22 08:04:00 UT1 太阳 六合 第2宫头 分离 60.000°
容许 0.000°`（UT1 民用时间、流年体中文名、相位中文名、第N宫头、实际
角距与残差三位小数）；格式如 `流年 太阳 · 十二宫头 · 96 条黄经相位`；
`state.transit_house_cusp_aspects_list` 为 5613 字符（首条 `2025-11-22
08:04:00 UT1 太阳 六合 第2宫头 分离 60.000° 容许 0.000°`，含十二宫头
条目）。只读；本命视图缺失或计算失败时为空；不改变页面、盘种或视觉；
交互式流年搜索面板仍只搜索流年星体→本命十曜（见 `state.transit_search`）。

`state.transit_pair_aspects` 对应应用流年星体之间相位语义视图：以默认
`TransitSearchOptions`（步长 0.5 天、事件上限 1024、五主相位，次相位字段
显式启用）在流年太阳—月亮、本命 `request.jd_tdb` 起 365.2422 天上调用
`find_transit_pair_aspects(provider, Body::Sun, Body::Moon, start, end,
options)`，每条 `2025-11-25 17:27:32 UT1 太阳 六合 月亮 分离 60.000°
容许 0.000°`（UT1 民用时间、两颗流年体中文名、相位中文名、实际角距与
残差三位小数）；格式如 `流年 太阳—月亮 · 99 条黄经相位`；
`state.transit_pair_aspects_list` 为 5566 字符（首条 `2025-11-25
17:27:32 UT1 太阳 六合 月亮 分离 60.000° 容许 0.000°`）。只读；本命
视图缺失或计算失败时为空；不改变页面、盘种或视觉；交互式流年搜索面板
仍只搜索流年星体→本命十曜（见 `state.transit_search`）。

`state.fixed_star_phased_aspects` 对应应用固定恒星与十曜入相/出相语义
视图：以默认 `FixedStarPhasedAspectOptions`（默认 `AspectOrbs` 五项
主相位容许度）调用 `fixed_star_phased_aspects(provider, chart, options)`，
对 60 颗 BSC5 子集恒星与十曜（不含上升/中天）每对取最佳黄经相位并给出
入相/出相判定；格式如 `60 颗固定恒星 · 10 星体 · 188 条入相出相相位`；
`state.fixed_star_phased_aspects_list` 为 188 条（首条 `Achernar 拱相
金星 出相 分离 118.054° 容许 1.946°`）。只读；本命视图缺失或计算失败
时为空；不改变页面、盘种或视觉。

`state.fixed_star_angle_directions` 对应应用固定恒星至四角点主限语义
视图：以默认 `PrimaryDirectionOptions`（1°/年、365.2422 天/年、
`InMundo`）与默认 `FixedStarPositionOptions` 调用
`primary_directions_from_fixed_stars(provider, chart, options,
star_options)`，对 60 颗 BSC5 子集恒星到中天/天底/上升/下降求弧与年数；
格式如 `60 颗固定恒星 · 4 角点 · 240 条主限方向`；
`state.fixed_star_angle_directions_list` 为 240 条 13409 字符（首条
`Achernar→中天 直接 324.431° 324.431 年 逆向 35.569° 35.569 年`）。只读；
本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.fixed_star_pair_directions` 对应应用固定恒星之间主限语义视图：
以默认 `PrimaryDirectionOptions`（1°/年、365.2422 天/年、`InMundo`）与
默认 `FixedStarPositionOptions` 调用
`primary_directions_between_fixed_stars(provider, chart, options,
star_options)`，对 60 颗 BSC5 子集恒星两两有序 `(significator, promissor)`
求 Placidus 比例半日弧正逆弧与年数；格式如 `60 颗固定恒星 · 3540 条主限
弧`；`state.fixed_star_pair_directions_list` 为 3540 条 202671 字符（首条
`Achernar→Acubens 直接 39.159° 39.159 年 逆向 39.159° 39.159 年`）。只读；
本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.fixed_star_cusp_directions` 对应应用固定恒星至十二宫头主限语义视图：
以默认 `PrimaryDirectionOptions`（1°/年、365.2422 天/年、`InMundo`）与
默认 `FixedStarPositionOptions` 调用
`primary_directions_from_fixed_stars_to_house_cusps(provider, chart,
options, star_options)`，对 60 颗 BSC5 子集恒星到十二宫头（角宫头四角弧、
其余 Placidus 比例半日弧）求弧与年数；格式如 `60 颗固定恒星 · 12 宫头 ·
720 条主限方向`；`state.fixed_star_cusp_directions_list` 为 720 条 39341
字符（首条 `Achernar→第1宫 直接 234.431° 234.431 年 逆向 125.569°
125.569 年`）。只读；本命视图缺失或计算失败时为空；不改变页面、盘种或
视觉。

`state.fixed_star_lot_directions` 对应应用固定恒星至七赫尔墨斯点主限语义
视图：以默认 `PrimaryDirectionOptions`（1°/年、365.2422 天/年、`InMundo`）
与默认 `FixedStarPositionOptions` 调用
`primary_directions_from_fixed_stars_to_hermetic_lots(provider, chart,
options, star_options)`，对 60 颗 BSC5 子集恒星到七赫尔墨斯点（黄纬视为 0）
求 Placidus 比例半日弧正逆弧与年数；格式如 `60 颗固定恒星 · 7 赫尔墨斯点 ·
420 条主限方向`；`state.fixed_star_lot_directions_list` 为 420 条 22290
字符（首条 `Achernar→福点 直接 46.884° 46.884 年 逆向 46.884° 46.884 年`）。
只读；本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.fixed_star_auxiliary_point_directions` 对应应用固定恒星至四辅助点
主限语义视图：以默认 `PrimaryDirectionOptions`（1°/年、365.2422 天/年、
`InMundo`）与默认 `FixedStarPositionOptions` 调用
`primary_directions_from_fixed_stars_to_auxiliary_points(provider, chart,
options, star_options)`，对 60 颗 BSC5 子集恒星到四辅助点（黄纬视为 0）
求 Placidus 比例半日弧正逆弧与年数；格式如 `60 颗固定恒星 · 4 辅助点 ·
240 条主限方向`；`state.fixed_star_auxiliary_point_directions_list` 为
240 条 12893 字符（首条 `Achernar→宿命点 直接 24.681° 24.681 年 逆向
24.681° 24.681 年`）。只读；本命视图缺失或计算失败时为空；不改变页面、
盘种或视觉。

`state.fixed_star_midpoint_directions` 对应应用固定恒星至本命中点主限语义
视图：以默认 `PrimaryDirectionOptions`（1°/年、365.2422 天/年、`InMundo`）
与默认 `FixedStarPositionOptions` 调用
`primary_directions_from_fixed_stars_to_midpoints(provider, chart, options,
star_options)`，对 60 颗 BSC5 子集恒星到本命 66 对中点（方向点取
`chart_midpoints`，黄纬视为 0，含对点）求 Placidus 比例半日弧正逆弧与
年数；格式如 `60 颗固定恒星 · 66 对中点 · 7920 条主限方向`；
`state.fixed_star_midpoint_directions_list` 为 7920 条 453601 字符（首条
`Achernar→太阳/月亮 直接 35.063° 35.063 年 逆向 35.063° 35.063 年`，含
` 对点 直接 ` 条目）。只读；本命视图缺失或计算失败时为空；不改变页面、
盘种或视觉。

`state.fixed_star_antiscion_directions` 对应应用固定恒星至映点与对映点主限
语义视图：以默认 `PrimaryDirectionOptions`（1°/年、365.2422 天/年、`InMundo`）
与默认 `FixedStarPositionOptions` 调用
`primary_directions_from_fixed_stars_to_antiscia(provider, chart, options,
star_options)`，对 60 颗 BSC5 子集恒星到十曜映点与对映点（方向点取
`antiscion_positions` 十曜的映点/对映点，黄纬视为 0，不含上升/中天映点）求
Placidus 比例半日弧正逆弧与年数；格式如 `60 颗固定恒星 · 20 映点 · 1200 条
主限方向`；`state.fixed_star_antiscion_directions_list` 为 1200 条 67273
字符（首条 `Achernar→太阳 映点 直接 27.483° 27.483 年 逆向 27.483° 27.483
年`）。只读；本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.fixed_star_house_cusp_antiscion_directions` 对应应用固定恒星至十二
宫头映点与对映点主限语义视图：以默认 `PrimaryDirectionOptions`（1°/年、
365.2422 天/年、`InMundo`）与默认 `FixedStarPositionOptions` 调用
`primary_directions_from_fixed_stars_to_house_cusp_antiscia(provider, chart,
options, star_options)`，对 60 颗 BSC5 子集恒星到十二宫头映点与对映点（方向
点取 `house_cusp_antiscia` 的映点/对映点，黄纬视为 0）求 Placidus 比例半日
弧正逆弧与年数；格式如 `60 颗固定恒星 · 24 宫头映点 · 1440 条主限方向`；
`state.fixed_star_house_cusp_antiscion_directions_list` 为 1440 条 82189
字符（首条 `Achernar→第1宫 映点 直接 5.069° 5.069 年 逆向 5.069° 5.069
年`）。只读；本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.fixed_star_lunar_point_directions` 对应应用固定恒星至六月球虚点主限
语义视图：以默认 `PrimaryDirectionOptions`（1°/年、365.2422 天/年、`InMundo`）
与默认 `FixedStarPositionOptions` 调用
`primary_directions_from_fixed_stars_to_lunar_points(provider, chart,
node_model, options, star_options)`（`NodeModel::TrueNode`），对 60 颗 BSC5
子集恒星到六月球虚点（方向点取 `lunar_point_positions`，黄纬视为 0）求
Placidus 比例半日弧正逆弧与年数；格式如 `60 颗固定恒星 · 6 月球虚点 · 360 条
主限方向`；`state.fixed_star_lunar_point_directions_list` 为 360 条 19391
字符（首条 `Achernar→北交点 直接 38.242° 38.242 年 逆向 38.242° 38.242
年`）。只读；本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.fixed_star_contacts` 对应应用固定恒星合相接触语义视图：以默认
`FixedStarContactOptions`（`orb_deg=1.0`）调用
`fixed_star_contacts(provider, chart, options)`，对 60 颗 BSC5 子集恒星
与 12 个锚点（十曜、上升、中天）求黄经合相接触；摘要如
`60 颗固定恒星 · 12 锚点 · 容许 1.000° · 5 条合相接触`；
`state.fixed_star_contacts_list` 为 5 条（`Alcyone 合相 天王星 角距
0.893°` 等）。只读；本命视图缺失或计算失败时为空；不改变页面、盘种
或视觉。

`state.fixed_star_angle_phased_aspects` 对应应用固定恒星与上升/中天
入相/出相语义视图：以默认 `FixedStarAnglePhasedAspectOptions`（默认
`AspectOrbs` 五项主相位容许度）调用
`fixed_star_angle_phased_aspects(provider, chart, options)`，对 60 颗
BSC5 子集恒星与上升/中天两个角点求最佳黄经相位并给出入相/出相判定；
格式如 `60 颗固定恒星 · 2 角点 · 41 条入相出相相位`；
`state.fixed_star_angle_phased_aspects_list` 为 41 条（首条 `Alcyone
刑相 上升 入相 分离 87.719° 容许 2.281°`）。只读；本命视图缺失或计算
失败时为空；不改变页面、盘种或视觉。

`state.fixed_star_pair_phased_aspects` 对应应用固定恒星之间入相/出相
语义视图：以默认 `FixedStarPairPhasedAspectOptions`（默认 `AspectOrbs`
五项主相位容许度）调用 `fixed_star_pair_phased_aspects(provider,
jd_tdb, options)`，对 60 颗 BSC5 子集恒星两两（`first < second`）求最佳
黄经相位与入相/出相判定；格式如 `60 颗固定恒星 · 534 对入相出相相位`；
`state.fixed_star_pair_phased_aspects_list` 为 534 条（首条 `Achernar
拱相 Adhara 出相 分离 125.446° 容许 5.446°`）。只读；本命视图缺失或
计算失败时为空；不改变页面、盘种或视觉。

`state.fixed_star_cusp_phased_aspects` 对应应用固定恒星与十二宫宫头
入相/出相语义视图：以默认 `FixedStarCuspPhasedAspectOptions`（默认
`AspectOrbs` 五项主相位容许度）调用
`fixed_star_cusp_phased_aspects(provider, chart, options)`，对 60 颗
BSC5 子集恒星与十二宫宫头（1..12）求最佳黄经相位并给出入相/出相判定；
格式如 `60 颗固定恒星 · 12 宫头 · 236 条入相出相相位`；
`state.fixed_star_cusp_phased_aspects_list` 为 236 条（首条 `Adhara 冲相
第6宫 出相 分离 172.979° 容许 7.021°`）。只读；本命视图缺失或计算
失败时为空；不改变页面、盘种或视觉。

`state.fixed_star_rise_set` 对应应用固定恒星每日升落与中天语义视图：
以本命时刻前后各 0.5 天（1 天窗口）对 60 颗 BSC5 子集恒星逐个调用
`fixed_star_rise_set_events(provider, star, start_jd_tdb, end_jd_tdb,
location, options)`（默认 `RiseSetOptions{}`：恒星阈值 -0.5667°），时间
经 `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1 民用时文本。摘要如
`地点 纬度 0.000° 经度 0.000° · 窗口 2025-11-20 11:58:51–2025-11-21
11:58:51 UT1 · 60 颗固定恒星 · 240 条升落中天事件`；
`state.fixed_star_rise_set_list` 为 240 条（首条 `Achernar 升起 2025-11-20
15:34:56 UT1`，事件名为升起/落下/上中天/下中天）。只读；本命视图缺失
或任一恒星计算失败时为空；不改变页面、盘种或视觉。

`state.heliacal_conjunctions` 对应应用固定恒星偕日合语义视图：以本命
时刻前后各 15 天（30 天窗口）对 60 颗 BSC5 子集恒星逐个调用
`heliacal_conjunctions(provider, star, start_jd_tdb, end_jd_tdb)`，时间经
`ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1 民用时文本。摘要如
`窗口 2025-11-05 23:58:51–2025-12-05 23:58:51 UT1 · 60 颗固定恒星 · 2 次偕日合`；
`state.heliacal_conjunctions_list` 为 2 条（`Antares 偕日合 2025-12-02
01:34:07 UT1 黄经 250.119° · Zubeneschamali 偕日合 2025-11-11 21:02:59
UT1 黄经 229.728°`）。只读；本命视图缺失或任一恒星计算失败时为空；不
改变页面、盘种或视觉。

`state.heliacal_events` 对应应用固定恒星偕日升/偕日没语义视图：以本命
时刻前后各 15 天（30 天窗口）与本命地点对 60 颗 BSC5 子集恒星逐个调用
`heliacal_events(provider, star, start_jd_tdb, end_jd_tdb, location,
options)`（默认 `HeliacalOptions{}`：太阳高度阈值 -6°、恒星高度沿用
`RiseSetOptions` 默认 -0.5667°），时间经 `ut1_jd_from_tdb`/
`civil_from_ut1_jd` 转为 UT1 民用时文本。摘要如 `地点 纬度 0.000°
经度 0.000° · 窗口 2025-11-05 23:58:51–2025-12-05 23:58:51 UT1 · 60 颗
固定恒星 · 4 条偕日升落事件`；`state.heliacal_events_list` 为 4 条（首条
`Antares 偕日没 2025-11-25 18:13:45 UT1 太阳高度 -6.212° 时角 96.652°`）。
只读；本命视图缺失或任一恒星计算失败时为空；不改变页面、盘种或视觉。

`state.local_space_lines` 对应本命地方空间线语义视图，由默认
`LocalSpaceOptions`（整圈 360°、步长 1°）调用 `local_space_lines` 得到；
格式为 `太阳 方位 170.298° 高度 -69.781° 采样 361 · …`（10 条，按
`kBodyOrder`）。只读；本命视图缺失或计算失败时为空；不改变页面、盘种
或视觉。

`state.parans` 对应本命时刻 Parans 语义视图，由默认 `ParanOptions`
（纬度上限 89°）调用 `parans` 得到；格式如
`太阳 上升 × 月亮 中天 纬度 -12.345° 经度 67.890° · …`（按纬度、经度、
星体与角型排序；真实读取 270 条，开头如 `土星 天底 × 海王星 下降 纬度
-88.544° 经度 116.303° · 金星 中天 × 海王星 上升 纬度 -87.930° 经度
165.219° · …`；默认最多 270 条）。只读；本命视图缺失或计算失败时为空；
不改变页面、盘种或视觉；本状态不含纬度带或出生地筛选（另见下两状态）。

`state.paran_latitude_bands` 对应本命 Parans 纬度带语义视图：以默认
`ParanLatitudeProximityOptions`（纬度带上限 89°、地点容差 1°）调用
`paran_latitude_bands` 得到与经度无关的纬度带；格式如
`土星 天底 × 海王星 下降 纬度 -88.544° · …`（默认满组合 270 条）。
`state.paran_latitude_proximities` 由 `paran_latitude_proximities` 以
本命地点求得，格式如
`地点 纬度 0.000° 经度 0.000° · 土星 天底 × 海王星 下降 纬度 -88.544° · 距离 88.544° · 最近点 纬度 -88.544° 经度 0.000°`；
本命默认地点 0°/0°、默认 1° 容差内无匹配时为空。两份状态只读；本命
视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.acg_map` 对应本命 ACG 地图投影语义视图：调用 `astrocartography`
取得 40 条线，以默认等距圆柱与默认 `MapViewport{}`（经度 -180°..180°、
纬度 -80°..80°）调用 `project_map_path` 与 `project_map_point`；
`state.acg_map` 为摘要，如
`等距圆柱 · 视口 经度 -180.000°–180.000° 纬度 -80.000°–80.000° · 40 条线 · 1 个地点`；
`state.acg_map_lines` 为 40 条线文本（首条如 `太阳 中天 179 点 起点
(0.9901, 1.0562) 终点 (0.9901, -0.0563)`；坐标按领域约定不裁剪，可超出
[0,1]）；`state.acg_map_locations` 为本命地点投影文本（`地点 纬度
0.000° 经度 0.000° 投影 (0.5000, 0.5000)`）。三份状态只读；本命视图
缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.acg_timing` 对应本命 ACG 本地成角时间窗语义视图：以默认
`AstrocartographyTimingOptions`（`orb_deg=1.0`、`scan_step_days=0.02`）
调用 `astrocartography_time_windows(provider, location, start_jd_tdb,
end_jd_tdb)`；应用以本命时刻前后各 0.5 天（1 天窗口）计算；时间经
`ut1_jd_from_tdb` 与 `civil_from_ut1_jd` 转为 UT1 民用时文本。格式如
`地点 纬度 0.000° 经度 0.000° · 窗口 2025-11-20 11:58:51–2025-11-21 11:58:51 UT1 · 容许度 1.000° · 扫描步长 0.020 天 · 39 条`；
`state.acg_timing_windows` 为 39 条窗口文本，开头如 `太阳 下降 精确
2025-11-20 17:45:44 UT1 窗口 2025-11-20 17:41:29–2025-11-20 17:49:59 UT1`。
只读；本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.gauquelin` 对应应用高奎林 36 扇区语义视图：调用
`gauquelin_sector_statistics(chart)` 生成正区/中性区计数摘要、十曜扇区
归属与 36 扇区计数。摘要如 `高奎林 36 扇区 · 正区 5 · 中性区 5`；
`state.gauquelin_bodies` 为 10 条（首条 `太阳 扇区 28 正区 黄经
238.922°`）；`state.gauquelin_sectors` 为 36 条（如 `扇区 16 2 颗`）。
只读；本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.lunar_points` 对应应用交点与平/真莉莉丝语义视图：调用
`lunar_point_positions(provider, chart.request.jd_tdb, chart.houses,
node_model)`（默认 `NodeModel::TrueNode`），生成 6 个日月虚点的名称、
星座/度数、落宫与速度文本。摘要为 `6 个日月虚点 · 真交点`；
`state.lunar_points_list` 为 6 条（首条 `北交点 双鱼 15°16′ 7宫 逆
0.24°/日`）。只读；本命视图缺失或计算失败时为空；不改变页面、盘种或
视觉。

`state.auxiliary_points` 对应应用辅助点语义视图：调用
`auxiliary_points(chart)` 生成宿命点、反宿命点、东升点、西降点的名称、
星座/度数与落宫文本。摘要如 `4 个辅助点 · 地方视恒星时 60.250° ·
真黄赤交角 23.438° · 纬度 0.000°`；`state.auxiliary_points_list` 为 4 条
（`宿命点 白羊 0°00′ 7宫 · 反宿命点 天秤 0°00′ 1宫 · 东升点 狮子 28°04′
1宫 · 西降点 水瓶 28°04′ 7宫`）。只读；本命视图缺失或计算失败时为空；
不改变页面、盘种或视觉。

`state.hermetic_lots` 对应应用七赫尔墨斯点语义视图：调用
`hermetic_lots(chart)` 生成福点、精神点、爱欲点、必然点、勇气点、胜利点、
复仇点的中文名、星座/度数与落宫文本。摘要如 `夜盘 · 7 个赫尔墨斯点`；
`state.hermetic_lots_list` 为 7 条（如 `福点 狮子 20°18′ 12宫`）。
`state.custom_lot` 对应应用自定义阿拉伯点视图：主程序以福点公式
`{上升, 月亮, 太阳}`、`sect_flip=true` 调用 `custom_lot`，摘要如
`夜盘 · 自定义阿拉伯点 140.300° 狮子 20°18′ 12宫`。
`state.traditional_lots` 与 `_list` 对应固定传统阿拉伯点视图：调用领域
`traditional_lots(chart)`（Al-Biruni §476 精选 28 项无条件公式，昼夜按太阳
几何高度判定），摘要为 `<昼盘或夜盘> · 28 个传统阿拉伯点（比鲁尼 §476）`，
列表为 28 条 `<中文名> 星座 度数°分′ N宫`（以 ` · ` 连接），公式对照见
[ADR-0562](adr/0562-western-traditional-lots-biruni.md)。
以上状态均只读；本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.receptions` 对应应用古典行星接纳语义视图：以默认
`ReceptionOptions{}`（`DignityOptions{}`、不要求成相）调用
`receptions(chart, options)`，生成七古典行星间的有向接纳与互惠接纳对
文本。摘要如 `夜盘 · 接纳 28 条 · 互惠 4 对`；`state.receptions_list`
为 28 条（首条 `太阳 接纳 金星 十度`）；`state.mutual_receptions` 为
`太阳 ↔ 金星 · 月亮 ↔ 木星 · 水星 ↔ 金星 · 火星 ↔ 木星`。只读；本命视图
缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.solar_proximity` 对应应用太阳附近状态语义视图：以默认
`SolarProximityOptions{}`（日核 17′、焦伤 8°30′、光束下 17°）调用
`solar_proximities(chart, options)`，生成太阳黄经与九曜（月、水、金、
火、木、土、天、海、冥）的状态名、黄经与最短角距文本。摘要如
`太阳 黄经 238.922° · 9 曜 · 日核 0 · 焦伤 2 · 光束下 2 · 无 5`；
`state.solar_proximity_bodies` 为 9 条（首条 `月亮 焦伤 黄经
246.701° 距日 7.779°`）。只读；本命视图缺失或计算失败时为空；不改变
页面、盘种或视觉。

`state.void_of_course` 对应应用月空亡语义视图：以默认
`VoidOfCourseOptions{}`（`Traditional` 范围、`Perfection` 精确成相口径）
调用 `void_of_course_moon(chart, options)`，生成范围/口径/判定摘要与
月亮黄经速度、离星座时间、下一/上一相位与标志文本。摘要如
`传统 · 精确成相 · 非空亡`；`state.void_of_course_details` 如
`月亮 黄经 246.701° 速度 11.879°/日 离星座 1.961 天 · 下一相位 火星 合相
0.468 天 · 星座例外`。只读；本命视图缺失或计算失败时为空；不改变页面、
盘种或视觉。

`state.house_almutens` 对应应用十二宫宫头宫神星语义视图：以默认
`DignityOptions{}` 调用 `house_almutens(chart, options)`，生成十二宫
宫头的星座/度数与并列宫神星文本，以及昼夜与各行星宫神星计数摘要。
摘要如 `夜盘 · 12 宫头 · 太阳 1 · 月亮 3 · 水星 1 · 金星 1 · 火星 3 ·
木星 1 · 土星 3`；`state.house_almutens_list` 为 12 条（首条 `第1宫 狮子
28°04′ 太阳`，第9宫并列 `第9宫 金牛 2°26′ 月亮、金星`）。只读；本命视图
缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.degree_almutens` 对应应用任意度数（以本命上升接入）与中天宫神星
语义视图：以默认 `DignityOptions{}` 用本命上升黄经调用
`almuten_of_degree(chart, longitude, options)`，并调用
`midheaven_almuten(chart, options)`，经 `sign_degree_text`、
`classical_ruler_name` 生成上升、中天两点的星座/度数与并列宫神星文本。
摘要如 `宫神星 2 点 · 夜盘`；`state.degree_almutens_list` 为 2 条
（`上升 狮子 28°04′ 太阳 · 中天 双子 2°19′ 水星`）。只读；本命视图缺失
或计算失败时为空；不改变页面、盘种或视觉。

`state.planetary_joys` 对应应用行星喜乐宫语义视图：调用
`planetary_joys(chart)`，生成七古典行星（日、月、水、金、火、木、土）
的传统喜乐宫号、按本命宫头判定的实际落宫与是否在喜乐宫文本。摘要如
`7 古典行星 · 1 颗在喜乐宫`；`state.planetary_joys_list` 为 7 条（首条
`太阳 喜乐宫 9宫 实际 3宫 不在喜乐宫`，木星为 `木星 喜乐宫 11宫 实际
11宫 在喜乐宫`）。只读；本命视图缺失或计算失败时为空；不改变页面、盘种
或视觉。

`state.dignity_scores` 对应应用古典行星必然尊贵评分语义视图：以默认
`DignityOptions{}` 调用 `dignity_scores(chart, options)`，生成七古典
行星（日、月、水、金、火、木、土）的 Lilly 必然尊贵总分与游走标志
文本。摘要如 `夜盘 · 最高 木星 6 分`；`state.dignity_scores_list` 为
7 条（首条 `太阳 -5 分 游走`，`金星 -5 分 非游走`、`木星 6 分 非游走`）。
只读；本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.dispositors` 对应应用古典行星定位星链语义视图：调用
`dispositor_chains(chart)`，生成七古典行星（日、月、水、金、火、木、
土）定位星链文本（自庙为 `星体 自庙`，其余以 ` → ` 连接，闭环追加
` 闭环`）。摘要如 `7 古典行星 · 终点 无 · 闭环 1`；`state.dispositors_list`
为 7 条（首条 `太阳 → 火星 → 木星 → 月亮 闭环`）。只读；本命视图缺失或
计算失败时为空；不改变页面、盘种或视觉。

`state.light_translations` 对应应用古典行星光线传递与收集语义视图：以
默认 `AspectOrbs{}` 调用 `translations_of_light(chart, orbs)` 与
`collections_of_light(chart, orbs)`，生成七古典行星的传递光线与收集
光线文本。摘要如 `传递 3 条 · 收集 0 条`；`state.light_translations_list`
为 3 条（首条 `月亮 传递 太阳 合相（7.779°）→ 火星 合相（5.221°）`）；
`state.light_collections` 为空。只读；本命视图缺失或计算失败时为空；
不改变页面、盘种或视觉。

`state.hayz` 对应应用行星宗派半球（halb）与 hayz 语义视图：调用
`planetary_hayz(chart)`，生成七古典行星（日、月、水、金、火、木、土）
的宗派归属、性别、所在星座、几何高度、地平线上下与 halb/hayz 判定
文本。摘要如 `夜盘 · halb 1 · hayz 0`；`state.hayz_list` 为 7 条
（首条 `太阳 昼生 阳 天蝎 高度 -69.781° 地平线下 halb 非hayz`，水星
为 `水星 共 中性 天蝎 高度 -70.534° 地平线下 不判`）。只读；本命视图
缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.planetary_phases` 对应应用行星黄经相位（oriental/occidental）
语义视图：调用 `planetary_phases(chart)`，生成水星、金星、火星、木星、
土星相对太阳的东出/西入/未定相位、归一黄经与顺行角距文本。摘要如
`太阳 黄经 238.922° · 5 曜 · 东出 3 · 西入 2 · 未定 0`；
`state.planetary_phases_list` 为 5 条（首条 `水星 东出 黄经 237.485°
顺行角距 1.437°`）。只读；本命视图缺失或计算失败时为空；不改变页面、
盘种或视觉。

`state.accidental_dignities` 对应应用古典行星偶然尊贵评分语义视图：以
默认 `AccidentalDignityOptions{}` 调用 `accidental_dignities(chart,
options)`，生成七古典行星（日、月、水、金、火、木、土）的宫位、总分与
已命中分项（分项名、带符号权重、部分相成相见证星）文本。摘要如
`古典行星 · 最高 火星 4 分`；`state.accidental_dignities_list` 为 7 条
（首条 `太阳 3宫 总分 3 分 宫位 +1、快行 +2`，土星含 `吉星拱相 +4
（木星）`）。只读；本命视图缺失或计算失败时为空；不改变页面、盘种或
视觉。

`state.ephemeris_accidental_dignities` 对应应用星历层偶然尊贵扩展语义
视图：以默认 `EphemerisAccidentalDignityOptions{}` 与显式
`NodeModel::TrueNode` 调用
`accidental_dignities_with_ephemeris(provider, chart,
NodeModel::TrueNode, options)`，生成七古典行星宫位/总分/分项文本与节点、
三颗固定恒星黄经。摘要如 `星历偶然 · 最高 火星 4 分`；
`state.ephemeris_accidental_dignities_list` 为 7 条；`state.ephemeris_accidental_points`
为 5 点（`北交点 黄经 345.270° · 南交点 黄经 165.270° · Regulus 黄经
150.190° · Spica 黄经 204.199° · Algol 黄经 56.536°`）。只读；本命视图
缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.dignity_totals` 对应应用古典行星尊贵合计语义视图：以默认
`DignityTotalOptions{}` 调用 `dignity_totals(chart, options)`，生成七
古典行星（日、月、水、金、火、木、土）的必然、互容、偶然与合计分数
文本。摘要如 `7 古典行星 · 最高 木星 15 分`；`state.dignity_totals_list`
为 7 条（首条 `太阳 必然 -5 · 互容 0 · 偶然 3 · 合计 -2`，木星 `木星
必然 6 · 互容 5 · 偶然 4 · 合计 15`）。只读；本命视图缺失或计算失败时
为空；不改变页面、盘种或视觉。

`state.ephemeris_dignity_totals` 对应应用星历层尊贵合计语义视图：以默认
`EphemerisDignityTotalOptions{}` 与显式 `NodeModel::TrueNode` 调用
`dignity_totals_with_ephemeris(provider, chart, NodeModel::TrueNode,
options)`，生成七古典行星必然/互容/偶然/合计文本。摘要如 `星历合计
7 古典行星 · 最高 木星 15 分`；`state.ephemeris_dignity_totals_list`
为 7 条（首条 `太阳 必然 -5 · 互容 0 · 偶然 3 · 合计 -2`，木星 `木星
必然 6 · 互容 5 · 偶然 4 · 合计 15`；偶然含节点与固定恒星项）。只读；
本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.besiegements` 对应应用夹宫与吉星围合语义视图：以默认
`BesiegementOptions{}`（容许度 12°）调用 `besiegements(chart, options)`
与 `benefic_besiegements(chart, options)`，生成目标、前后夹持星与角距
文本。摘要如 `凶星夹宫 0 条 · 吉星围合 0 条`；`state.besiegements_list`
为凶星夹宫条目，`state.benefic_besiegements` 为吉星围合条目，默认盘均为
空。只读；本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.ray_besiegements` 对应应用光线围攻语义视图：以默认
`RayBesiegementOptions{}`（合 8°、刑 7°、冲 8°）调用
`ray_besiegements(chart, options)`，生成目标、分离/入相凶星、相位与
角距文本。摘要如 `凶星光线围攻 0 条`；`state.ray_besiegements_list` 为
条目文本，默认盘为空。只读；本命视图缺失或计算失败时为空；不改变
页面、盘种或视觉。

`state.al_biruni_besiegements` 对应应用 al-Biruni 围合语义视图：以默认
`AlBiruniBesiegementOptions{}`（夹持星对为凶星）调用
`al_biruni_besiegements(chart, options)`，生成目标、`同星座`/`相邻星座`、
前后夹持星与角距文本。摘要如 `al-Biruni 围困 0 条 · 凶星`；
`state.al_biruni_besiegements_list` 为条目文本，默认盘为空。只读；本命
视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.al_biruni_ray_besiegements` 对应应用 al-Biruni 光线围困语义视图：
以默认 `AlBiruniRayBesiegementOptions{}`（夹持星对为凶星、六合 6°、刑
7°）调用 `al_biruni_ray_besiegements(chart, options)`，生成目标、相位
中文名、前/后夹持星与有向黄经差文本。摘要如 `al-Biruni 光线围困 0 条
· 凶星`；`state.al_biruni_ray_besiegements_list` 为条目文本，默认盘为
空。只读；本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.enclosure_interventions` 对应应用围困干预语义视图：以默认
`EnclosureInterventionOptions{}`（夹持星对为凶星、容许度 7°）调用
`enclosure_interventions(chart, options)`，生成目标、干预星、相位中文
名、光线落点黄经、有向偏移与绝对偏差文本。摘要如 `围困干预 6 条 ·
凶星`；`state.enclosure_interventions_list` 为 6 条条目（首条 `太阳
水星 合相 干预 落点 237.485° 偏移 -1.437° 容许 1.437°`）。只读；本命
视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.containments` 对应应用遏制语义视图：调用 `containments(chart)`，
经 `zodiac_sign_name`、`aspect_name` 生成目标、包围星、目标星座、后/前
相邻星座与对应相位中文名文本。摘要如 `遏制 8 条`；
`state.containments_list` 为 8 条条目（首条 `月亮 被 木星 遏制 目标
射手 后 天蝎 拱相 前 摩羯 冲相`）。只读；本命视图缺失或计算失败时为
空；不改变页面、盘种或视觉。

`state.unmitigated_besiegements` 对应应用围攻虐待语义视图：以默认
`UnmitigatedBesiegementOptions{}`（夹持星对为凶星、身体围困容许度
12°、干预容许度 7°）调用 `unmitigated_besiegements(chart, options)`，
生成目标、`夹宫`/`围合`、前后夹持星与角距文本。摘要如 `围攻虐待 0 条
· 凶星`；`state.unmitigated_besiegements_list` 为条目文本，默认盘为空。
只读；本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.antiscion_positions` 对应应用映点与对映点位置语义视图：调用
`antiscion_positions(chart)`，经 `chart_point_name`、`zodiac_sign_name`
生成十曜、上升、中天的源黄经、映点/对映点黄经、星座与落宫文本。摘要
如 `映点位置 12 点`；`state.antiscion_positions_list` 为 12 条条目
（首条 `太阳 黄经 238.922° 映点 301.078° 水瓶 6宫 对映点 121.078°
狮子 12宫`）。只读；本命视图缺失或计算失败时为空；不改变页面、盘种或
视觉。

`state.antiscion_contacts` 对应应用映点直接接触语义视图：以默认
`AntiscionContactOptions{}`（容许度 1°）调用
`antiscion_contacts(chart, options)`，经 `chart_point_name`、
`antiscion_kind_name` 生成第一/第二锚点、`映点`/`对映点`、反射黄经与
圆周偏差文本。摘要如 `映点接触 2 条 · 容许 1.000°`；
`state.antiscion_contacts_list` 为 2 条条目（首条 `太阳 与 冥王星 映点
接触 反射 301.078° 容许 0.628°`）。只读；本命视图缺失或计算失败时为
空；不改变页面、盘种或视觉。

`state.declination_positions` 对应应用赤纬位置语义视图：调用
`declination_positions(chart)`，经 `chart_point_name` 生成十曜、上升、
中天的源黄经、黄纬与赤道赤纬文本。摘要如 `赤纬位置 12 点`；
`state.declination_positions_list` 为 12 条条目（首条 `太阳 黄经
238.922° 黄纬 -0.000° 赤纬 -19.918°`）。只读；本命视图缺失或计算
失败时为空；不改变页面、盘种或视觉。

`state.declination_aspects` 对应应用赤纬平行/反平行语义视图：以默认
`DeclinationAspectOptions{}`（容许度 1.2°）调用
`declination_aspects(chart, options)`，经 `chart_point_name`、
`declination_aspect_kind_name` 生成第一/第二锚点、`平行`/`反平行`、
两侧赤纬与偏差文本。摘要如 `赤纬相位 7 条 · 容许 1.200°`；
`state.declination_aspects_list` 为 7 条条目（首条 `太阳 与 水星 平行
赤纬 -19.918°/-18.872° 容许 1.046°`）。只读；本命视图缺失或计算失败
时为空；不改变页面、盘种或视觉。

`state.house_cusp_antiscia` 对应应用宫头映点与对映点位置语义视图：调用
`house_cusp_antiscia(chart)`，经 `zodiac_sign_name` 生成十二宫头的源
黄经、映点/对映点黄经、星座与落宫文本。摘要如 `宫头映点 12 宫`；
`state.house_cusp_antiscia_list` 为 12 条条目（首条 `1宫 黄经
148.079° 映点 31.921° 金牛 8宫 对映点 211.921° 天蝎 2宫`）。只读；
本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.house_cusp_declinations` 对应应用宫头赤纬位置语义视图：调用
`house_cusp_declinations(chart)`，生成十二宫头的源黄经与赤道赤纬文本。
摘要如 `宫头赤纬 12 宫`；`state.house_cusp_declinations_list` 为 12 条
条目（首条 `1宫 黄经 148.079° 赤纬 12.141°`）。只读；本命视图缺失或
计算失败时为空；不改变页面、盘种或视觉。

`state.house_cusp_declination_aspects` 对应应用宫头赤纬相位语义视图：
以默认 `HouseCuspDeclinationAspectOptions{}`（容许度 1.2°）调用
`house_cusp_declination_aspects(chart, options)`，经 `chart_point_name`、
`declination_aspect_kind_name` 生成宫号、锚点、`平行`/`反平行`、两侧
赤纬与偏差文本。摘要如 `宫头赤纬相位 24 条 · 容许 1.200°`；
`state.house_cusp_declination_aspects_list` 为 24 条条目（首条 `1宫
与 上升 平行 赤纬 12.141°/12.141° 容许 0.000°`）。只读；本命视图缺失
或计算失败时为空；不改变页面、盘种或视觉。

`state.antiscion_aspects` 对应应用映点/对映点相位语义视图：以默认
`AntiscionAspectOptions{}`（五项主相位默认容许度）调用
`antiscion_aspects(chart, options)`，经 `chart_point_name`、
`antiscion_kind_name`、`aspect_name` 生成有序锚点对、`映点`/`对映点`、
相位名、反射黄经、精确相位角、实际角距与偏差文本。摘要如 `映点相位
144 条`；`state.antiscion_aspects_list` 为 144 条条目（首条 `太阳 与
月亮 映点 六合 反射黄经 301.078° 精确 60.000° 角距 54.377° 容许
5.623°`）。只读；本命视图缺失或计算失败时为空；不改变页面、盘种或
视觉。

`state.house_cusp_antiscion_aspects` 对应应用宫头映点/对映点相位语义
视图：以默认 `HouseCuspAntiscionAspectOptions{}`（五项主相位默认容许
度）调用 `house_cusp_antiscion_aspects(chart, options)`，经
`chart_point_name`、`antiscion_kind_name`、`aspect_name` 生成宫号、锚点、
`映点`/`对映点`、相位名、反射黄经、精确相位角、实际角距与偏差文本。
摘要如 `宫头映点相位 146 条`；`state.house_cusp_antiscion_aspects_list`
为 146 条条目（首条 `1宫 与 木星 映点 刑相 反射黄经 31.921° 精确
90.000° 角距 83.087° 容许 6.913°`）。只读；本命视图缺失或计算失败时
为空；不改变页面、盘种或视觉。

`state.special_degrees` 对应应用古典特殊度数语义视图：调用
`special_degree_positions(chart)`，按十曜、上升与中天顺序生成源黄经、
星座名、星座内度数与 `陷度`/`慢病`/`增福` 标记文本（命中标记以空格
分隔，未命中任一类别时为 `无`）。摘要如 `特殊度数 12 点`；
`state.special_degrees_list` 为 12 条条目（首条 `太阳 黄经 238.922°
天蝎 28.922° 无`）。只读；本命视图缺失或计算失败时为空；不改变页面、
盘种或视觉。

`state.planetary_hours` 对应应用太阳出没与 24 行星时语义视图：以默认
`SolarTimesOptions`（日出/日落高度 -0.8333°）调用 `solar_day_times`，
按日出时刻的 UT1 民用日期确定星期（未接入时区/DST），再调用
`planetary_hours(provider, target_jd_tdb, location, weekday, options)`；
时间经 `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1 民用时文本。摘要如
`地点 纬度 0.000° 经度 0.000° · 日出 2025-11-20 05:42:04 UT1 · 日落 2025-11-20 17:49:17 UT1 · 下一次日出 2025-11-21 05:42:19 UT1 · 上中天 2025-11-20 11:45:40 UT1 · 星期四 日主 木星 · 当前 第19时 夜 水星`；
`state.planetary_hours_list` 为 24 条（首条 `第01时 昼 木星 2025-11-20
05:42:04–2025-11-20 06:42:40 UT1`），以 ` · ` 连接。只读；本命视图
缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.lunar_phases` 对应应用月相时刻语义视图：以本命时刻前后各 15 天
（30 天窗口）调用 `lunar_phase_times(provider, start_jd_tdb,
end_jd_tdb)`，时间经 `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1
民用时文本。摘要如
`窗口 2025-11-05 23:58:51–2025-12-05 23:58:51 UT1 · 4 条月相时刻`；
`state.lunar_phases_list` 为 4 条（`下弦 2025-11-12 05:28:09 UT1 · 新月
2025-11-20 06:47:16 UT1 · 上弦 2025-11-28 06:58:48 UT1 · 满月 2025-12-04
23:14:05 UT1`）。只读；本命视图缺失或计算失败时为空；不改变页面、盘种
或视觉。

`state.moon_illumination` 对应应用月相照明语义视图：以星盘 TDB 时刻
调用 `moon_illumination(provider, jd_tdb)`（领域 ADR-0409），摘要如
`照亮 0.006 · 相位角 170.764° · 盈月`；`state.moon_illumination_list` 为
六项（`视黄经差 7.779° · 相位角 170.764° · 照亮比例 0.006 · 月地距离
406444.5 km · 日地距离 147803536.1 km · 盈亏 盈月`）。`盈亏` 在
`waxing=true` 时为 `盈月`，否则为 `亏月或朔望`；只读，本命视图缺失或
计算失败时为空；不改变页面、盘种或视觉；不含食相、月升落、共享目标
时刻或民用历换算。

`state.lunar_eclipse` 对应应用月食语义视图：以星盘 TDB 时刻调用
`lunar_eclipse_state`（领域 ADR-0411）并在前后各 180 天内调用
`find_lunar_eclipses`；摘要如 `当前 无月食 · 前后 180 天 2 次月食`；
`state.lunar_eclipse_list` 为当前时刻 7 项（`类型 无月食 · 轴距 170.790° ·
本影角半径 0.632° · 半影角半径 1.171° · 月球角半径 0.245° · 本影食分
-346.876 · 半影食分 -345.774`）；`state.lunar_eclipse_events` 为事件列表
（每条 `月全食 2025-09-07 18:11:49 UT1 · 本影食分 1.344 · 半影食分
2.326`，以 ` · ` 连接）。`state.lunar_eclipse_contacts` 为同窗口事件的接触
文本列表（每条 `月全食 2025-09-07 18:11:49 UT1 · P1 2025-09-07 15:29:31
UT1 · U1 2025-09-07 16:28:14 UT1 · … · P4 2025-09-07 20:54:02 UT1`，仅
存在的接触、每项完整 UT1 日期时间，以 ` · ` 连接）。只读；本命视图缺失
或计算失败时为空；不改变页面、盘种或视觉；不含共享目标时刻、日食或
可见性。

`state.solar_eclipse` 对应应用日食语义视图：以星盘 TDB 时刻调用
`solar_eclipse_state`（领域 ADR-0417）并在前后各 180 天内调用
`find_solar_eclipses`；摘要如 `当前 无日食 · 前后 180 天 2 次日食`；
`state.solar_eclipse_list` 为当前时刻 8 项（`类型 无日食 · 日月角距
9.210° · 太阳角半径 0.270° · 月球角半径 0.245° · gamma -10.227 · 影轴距
65232.4 km · 本影半径 -151.3 km · 半影半径 3635.6 km`）；
`state.solar_eclipse_events` 为事件列表（每条 `日偏食 2025-09-21 19:41:55
UT1 · gamma -1.065 · 轴距 6793.3 km`，按最大食升序、以 ` · ` 连接）。
只读；本命视图缺失或计算失败时为空；不改变页面、盘种或视觉；不含共享
目标时刻、可见性、局部食分或接触时刻。

`state.solar_eclipse_contacts` 为同窗口日食事件的全局接触时刻：以
`solar_eclipse_contacts`（领域 ADR-0423）逐事件求 P1/U1/U4/P4，每条如
`日偏食 2025-09-21 19:41:55 UT1 · P1 2025-09-21 17:29:43 UT1 · P4
2025-09-21 21:54:13 UT1` 与 `日环食 2026-02-17 12:11:57 UT1 · P1
2026-02-17 09:56:06 UT1 · U1 2026-02-17 11:41:38 UT1 · U4 2026-02-17
12:42:12 UT1 · P4 2026-02-17 14:27:41 UT1`，按最大食升序以 ` · ` 连接；
日偏食只有 P1/P4。只读；视图或计算失败时为空；不改变页面、盘种或视觉。

`state.lunar_eclipse_visibility` 为同窗口月食事件在星盘地点（星盘请求的
经纬度，默认 0°, 0°）的可见性：以 `lunar_eclipse_visibility`（领域
ADR-0419）逐事件求最大食高度与食期间（P1–P4）是否在地平线上，每条如
`月全食 2025-09-07 18:11:49 UT1 · 最大食高度 3.3° · 本地可见`。
`state.solar_eclipse_local` 为同窗口日食事件在星盘地点的本地见食：以
`solar_eclipse_local_circumstances`（领域 ADR-0420）逐事件求本地类型、
本地最大食、食分、遮掩率、太阳高度与本地可见性，本地有食时每条如
`日全食 2024-04-08 18:17:20 UT1 · 本地 日全食 2024-04-08 18:40:07 UT1 ·
食分 1.020 · 遮掩率 100.0% · 太阳高度 65.9° · 本地可见`，本地无食时
`日偏食 2025-09-21 19:41:55 UT1 · 本地 无日食`。只读；视图或地点计算
失败时为空；不改变页面、盘种或视觉。

`state.lunar_eclipse_danjon` 系列为同一窗口的 Danjon 地影口径对照（领域
ADR-0422）：主程序以 `LunarEclipseShadowModel::Danjon` 与星盘地点构建
`WesternViewModel::lunar_eclipse_danjon`，对应摘要、7 行、事件、接触时刻
与地点可见性；初始 `state.lunar_eclipse_danjon` 为 `当前 无月食 · 前后
180 天 2 次月食`，`state.lunar_eclipse_danjon_events` 为 `月全食
2025-09-07 18:11:49 UT1 · 本影食分 1.362 · 半影食分 2.344 · 月全食
2026-03-03 11:33:43 UT1 · 本影食分 1.151 · 半影食分 2.184`，接触时刻
2025-09-07 为 P1 15:28:27、U1 16:27:07、U2 17:30:45、U3 18:52:54、U4
19:56:33、P4 20:55:07 UT1；只读；既有 `state.lunar_eclipse*` 几何状态
不变；不改变页面、盘种或视觉。

`state.rise_set` 对应应用星体升落与中天语义视图：以本命时刻前后各 0.5
天（1 天窗口）对 `kBodyOrder` 十曜逐个调用
`rise_set_events(provider, body, start_jd_tdb, end_jd_tdb, location,
options)`（默认 `RiseSetOptions{}`，按星体采用公开阈值），时间经
`ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1 民用时文本。摘要如
`地点 纬度 0.000° 经度 0.000° · 窗口 2025-11-20 11:58:51–2025-11-21
11:58:51 UT1 · 10 星体 · 39 条升落中天事件`；`state.rise_set_list` 为
39 条（首条 `太阳 落下 2025-11-20 17:49:17 UT1`，事件名为升起/落下/
上中天/下中天）。只读；本命视图缺失或计算失败时为空；不改变页面、盘种
或视觉。

`state.firdaria` 对应应用法达语义视图，由主程序以 `FirdariaOptions`
（`max_level=6`、含节点、Equal、1 轮）调用 `firdaria_periods` 与
`firdaria_at` 得到；格式为
`目标 0.000 岁 · 夜生 · 主周期 月亮 0.000–9.000 岁 · 子周期 月亮 0.000–1.286 岁 · 第三层 月亮 0.000–0.184 岁 · 第四层 月亮 0.000–0.026 岁 · 第五层 月亮 0.000–0.004 岁 · 第六层 月亮 0.000–0.001 岁`
（节点主周期默认无子周期时不含“子周期”；年龄三位小数；未达到请求
层级时不含更深的层）。
`state.firdaria_periods` 为 9 个主周期摘要，如
`月亮 0.000–9.000 岁 · 土星 9.000–20.000 岁 · … · 南交点 73.000–75.000 岁`。
目标时刻复用流年/推运/太阳弧共享的 `input.target_time`，留空取星盘时刻
（年龄 0）；初始视图使用星盘时刻。目标早于本命、超出默认一轮周期表或
法达计算失败时两份状态为空，既有页面与其他状态不变；两份状态只读，
不改变页面、盘种或视觉。

`state.profection` 对应应用小限语义视图，由默认 `ProfectionOptions`
（十二等分、顺行、365.2422 天/年）调用 `profection_at` 得到；格式为
`目标 0.000 岁 · 年度 第1宫 狮子 太阳 · 月度 第1宫 狮子 太阳 · 日度 第1宫 狮子 太阳 · 时度 第1宫 狮子 太阳`
（每层“第N宫 星座 守护星”）。`state.profection_years` 为 12 年年度
小限表，如
`第1年 第1宫 狮子 太阳 0.000–1.000 岁 · … · 第12年 第12宫 巨蟹 月亮 11.000–12.000 岁`。
目标时刻复用共享 `input.target_time`，留空取星盘时刻（年龄 0）；初始
视图使用星盘时刻。目标早于本命、选项非法或计算失败时两份状态为空；
两份状态只读，与七政小限（`state.flow_small_limit` 等）不同体系，
不改变页面、盘种或视觉。

`state.medieval_profection` 对应应用中世纪连续度数小限语义视图，由默认
`MedievalProfectionOptions`（365.2422 天/年、从本命上升完整度数起、
顺行）调用 `medieval_profection_at` 得到；格式为
`目标 0.000 岁 · 推进 狮子 28°04′（0.000°） · 年主 狮子 太阳`
（推进星座度数取自 `sign_degree_text`，括号内为 `30 × 年龄` 的累计
位移，逆行带负号；年主为完成整年处整宫星座及其传统守护星）。目标时刻
复用共享 `input.target_time`，留空取星盘时刻（目标年龄 0）；初始视图
使用星盘时刻。目标早于本命、选项非法或缺少有限上升且无显式起点时该
状态为空；该状态只读，与整宫小限（`state.profection` 等）及七政小限
（`state.flow_small_limit` 等）不同体系，不改变页面、盘种或视觉。

`state.medieval_profection_points` 对应应用中世纪小限整盘旋转点语义
视图：由默认 `MedievalProfectionOptions`（365.2422 天/年、从本命上升
完整度数起、顺行）调用 `medieval_profection_at` 与
`medieval_profection_points`，格式为 `太阳 本命 238.922° 推进
238.922°`；摘要如 `小限旋转点 12 点 · 目标 0.000 岁 · 位移 0.000°`，
列表 12 条（`ChartPoint` 枚举序）。目标时刻与 `state.medieval_profection`
相同（共享 `input.target_time`，留空取星盘时刻；初始视图用星盘时刻）；
目标早于本命、非有限目标、选项非法或缺少有限上升且无显式起点时为空；
只读；不改变页面、盘种或视觉。

`state.medieval_profection_angle_aspects` 对应应用中世纪小限上升/中天
精确相位搜索语义视图：以默认 `MedievalProfectionAspectOptions`
（365.2422 天/年、上限 100 岁、本命上升起、顺行）调用
`medieval_profection_angle_aspects(chart, options)`，经
`chart_point_name`、`aspect_name` 生成年龄、目标点、相位名与推进黄经
文本。摘要如 `小限角点相位 135 条 · 年龄 0.000–100.000 岁`；
`state.medieval_profection_angle_aspects_list` 为 135 条（首条 `年龄
0.000 岁 上升 合相 推进 148.079°`，次条 `年龄 0.142 岁 中天 刑相 推进
152.328°`）。只读；本命视图缺失或计算失败时为空；不改变页面、盘种或
视觉。

`state.medieval_profection_aspects` 对应应用中世纪小限行星目标精确相位
搜索语义视图：以默认 `MedievalProfectionAspectOptions`（365.2422
天/年、上限 100 岁、本命上升起、顺行）调用
`medieval_profection_aspects(chart, options)`，经星体中文名与
`aspect_name` 生成年龄、星体、相位名与推进黄经文本。摘要如 `小限行星相位
467 条 · 年龄 0.028–99.904 岁`；`state.medieval_profection_aspects_list`
为 467 条（首条 `年龄 0.028 岁 太阳 刑相 推进 148.922°`，次条 `年龄
0.287 岁 月亮 刑相 推进 156.701°`）。只读；本命视图缺失或计算失败时
为空；不改变页面、盘种或视觉。

`state.medieval_profection_lot_aspects` 对应应用中世纪小限福点/精神点
精确相位搜索语义视图：以默认 `MedievalProfectionAspectOptions`
（365.2422 天/年、上限 100 岁、本命上升起、顺行）调用
`medieval_profection_lot_aspects(chart, options)`，经 `lot_name`、
`aspect_name` 生成年龄、目标点、相位名与推进黄经文本。摘要如 `小限福点
相位 134 条 · 年龄 0.259–99.741 岁`；
`state.medieval_profection_lot_aspects_list` 为 134 条（首条 `年龄
0.259 岁 精神点 合相 推进 155.858°`，次条 `年龄 1.741 岁 福点 六合 推进
200.300°`）。只读；本命视图缺失或计算失败时为空；不改变页面、盘种或
视觉。

`state.medieval_profection_hermetic_lot_aspects` 对应应用中世纪小限七
赫尔墨斯点精确相位搜索语义视图：以默认
`MedievalProfectionAspectOptions`（365.2422 天/年、上限 100 岁、本命
上升起、顺行）调用
`medieval_profection_hermetic_lot_aspects(chart, options)`，经
`lot_name`、`aspect_name` 生成年龄、目标点、相位名与推进黄经文本。
摘要如 `小限赫尔墨斯点相位 467 条 · 年龄 0.239–99.741 岁`；
`state.medieval_profection_hermetic_lot_aspects_list` 为 467 条（首条
`年龄 0.239 岁 必然点 刑相 推进 155.264°`，次条 `年龄 0.259 岁 精神点
合相 推进 155.858°`）。只读；本命视图缺失或计算失败时为空；不改变
页面、盘种或视觉。

`state.sidereal_chart` 对应应用恒星黄道（ayanamsa）语义视图：以启动参数
`--ayanamsa-system`（`fagan-bradley` 默认、`lahiri`、`krishnamurti`/`kp`、
`raman`、`yukteshwar`、`usha-shashi`、`de-luce`、`hipparchos`、
`sassanian`、`babylonian-britton`、`vettius-valens`、`suryasiddhanta`、
`suryasiddhanta-mean-sun`、`aryabhata`、`aryabhata-mean-sun`、`ss-revati`、
`ss-citra`、`babylonian-kugler-1`、`babylonian-kugler-2`、
`babylonian-kugler-3`、`babylonian-huber`、`babylonian-eta-piscium`、
`babylonian-aldebaran`、`j2000`、`j1900`、`b1950`、`aryabhata-522`、
`lahiri-1940`、`lahiri-vp285`、`krishnamurti-vp291`、`lahiri-icrc`、
`skydram`、`galactic-equator-fiorenza`、`djwhal-khul` 或 `jn-bhasin`）与
`--ayanamsa-kind`（`true` 默认或 `mean`）调用
`western::sidereal_chart(chart, system, kind)`；摘要如 `恒星黄道 ·
Fagan/Bradley · 真 · 黄经偏移 25.103° · 12 锚点`（Lahiri/平为 `恒星
黄道 · Lahiri · 平 · 黄经偏移 24.219° · 12 锚点`，Krishnamurti/平为
`恒星黄道 · Krishnamurti · 平 · 黄经偏移 24.122° · 12 锚点`，Raman/平为
`恒星黄道 · Raman · 平 · 黄经偏移 22.782° · 12 锚点`，Yukteshwar/平为
`恒星黄道 · Yukteshwar · 平 · 黄经偏移 22.749° · 12 锚点`，Usha/Shashi/平为
`恒星黄道 · Usha/Shashi · 平 · 黄经偏移 20.419° · 12 锚点`，De Luce/平为
`恒星黄道 · De Luce · 平 · 黄经偏移 28.177° · 12 锚点`，Hipparchos/平为
`恒星黄道 · Hipparchos · 平 · 黄经偏移 20.609° · 12 锚点`，Sassanian/平为
`恒星黄道 · Sassanian · 平 · 黄经偏移 20.355° · 12 锚点`，Babylonian/Britton/平为
`恒星黄道 · Babylonian/Britton · 平 · 黄经偏移 24.977° · 12 锚点`，Vettius Valens/平为
`恒星黄道 · Vettius Valens · 平 · 黄经偏移 23.157° · 12 锚点`，
Suryasiddhanta/平为 `恒星黄道 · Suryasiddhanta · 平 · 黄经偏移 21.257° ·
12 锚点`，Suryasiddhanta, mean Sun/平为 `恒星黄道 · Suryasiddhanta,
mean Sun · 平 · 黄经偏移 21.042° · 12 锚点`，Aryabhata/平为 `恒星黄道 ·
Aryabhata · 平 · 黄经偏移 21.257° · 12 锚点`，Aryabhata, mean Sun/平为
`恒星黄道 · Aryabhata, mean Sun · 平 · 黄经偏移 21.019° · 12 锚点`，
SS Revati/平为 `恒星黄道 · SS Revati · 平 · 黄经偏移 20.465° · 12 锚点`，
SS Citra/平为 `恒星黄道 · SS Citra · 平 · 黄经偏移 23.367° · 12 锚点`，
Babylonian/Kugler 1/平为 `恒星黄道 · Babylonian/Kugler 1 · 平 · 黄经偏移
23.895° · 12 锚点`，Kugler 2/平为 25.295°、Kugler 3/平为 26.145°、
Huber/平为 25.095°、Eta Piscium/平为 24.884°、Aldebaran = 15 Tau/平为
25.120°（同为 `恒星黄道 · … · 平 · 黄经偏移 N.NNN° · 12 锚点`），J2000/平为
0.362°、J1900/平为 1.758°、B1950/平为 1.060°、Aryabhata 522/平为
20.937°、Lahiri 1940/平为 24.204°、Lahiri VP285/平为 24.225°、
Krishnamurti-Senthilathiban/平为 24.142°、Lahiri ICRC/平为 24.219°、
Skydram (Mardyks)/平为 30.379°、Galactic Equator (Fiorenza)/平为 25.362°，
`state.sidereal_chart_list` 为 12 条（首条 `太阳 本命 238.922° 恒星
213.819°`，Lahiri/平首条 `太阳 本命 238.922° 恒星 214.703°`，
Krishnamurti/平首条 `太阳 本命 238.922° 恒星 214.800°`，Raman/平首条
`太阳 本命 238.922° 恒星 216.140°`，Yukteshwar/平首条 `太阳 本命
238.922° 恒星 216.173°`，Usha/Shashi/平首条 `太阳 本命 238.922° 恒星
218.503°`，De Luce/平首条 `太阳 本命 238.922° 恒星 210.745°`，
Hipparchos/平首条 `太阳 本命 238.922° 恒星 218.313°`，Sassanian/平
首条 `太阳 本命 238.922° 恒星 218.567°`，Babylonian/Britton/平首条
`太阳 本命 238.922° 恒星 213.945°`，Vettius Valens/平首条
`太阳 本命 238.922° 恒星 215.765°`，Suryasiddhanta/平首条 `太阳 本命
238.922° 恒星 217.665°`，Suryasiddhanta, mean Sun/平首条 `太阳 本命
238.922° 恒星 217.880°`，Aryabhata/平首条 `太阳 本命 238.922° 恒星
217.665°`，Aryabhata, mean Sun/平首条 `太阳 本命 238.922° 恒星 217.903°`，
SS Revati/平首条 `太阳 本命 238.922° 恒星 218.457°`，SS Citra/平首条
`太阳 本命 238.922° 恒星 215.555°`，Babylonian/Kugler 1/平首条 `太阳
本命 238.922° 恒星 215.027°`，Kugler 2/平首条 213.627°、Kugler 3/平首条
212.777°、Huber/平首条 213.827°、Eta Piscium/平首条 214.038°、
Aldebaran = 15 Tau/平首条 213.801°），十个剩余体系/平首条恒星黄经分别为
J2000 238.560°、J1900 237.164°、B1950 237.862°、Aryabhata 522 217.984°、
Lahiri 1940 214.718°、Lahiri VP285 214.697°、
Krishnamurti-Senthilathiban 214.780°、Lahiri ICRC 214.703°、Skydram
(Mardyks) 208.542°、Galactic Equator (Fiorenza) 213.560°，Djwhal Khul/平
摘要为 `恒星黄道 · Djwhal Khul · 平 · 黄经偏移 28.721° · 12 锚点`（首条
`太阳 本命 238.922° 恒星 210.201°`）、J.N. Bhasin/平为 `恒星黄道 · J.N.
Bhasin · 平 · 黄经偏移 23.124° · 12 锚点`（首条 `太阳 本命 238.922° 恒星
215.798°`）（太阳本命均为 238.922°）。
只读；
本命视图缺失或计算失败时为空；主盘仍为热带盘；不改变页面、盘种或视觉。
`state.spica_sidereal_chart` 对应应用 Spica 定义动态 ayanamsa 恒星黄道
视图：调用 `spica_sidereal_chart(provider, chart)` 换算整盘，摘要如
`恒星黄道 · Spica 定义 · 黄经偏移 24.199° · 12 锚点`，
`state.spica_sidereal_chart_list` 为 12 条（如首条 `太阳 本命 238.922°
恒星 214.723°`），按 `ChartPoint` 顺序为 `锚点 本命 X° 恒星 Y°`。只读；
本命视图缺失或计算失败时为空；主盘仍为热带盘；不改变既有恒星黄道
（system/kind）状态、页面、盘种或视觉。
`state.star_defined_sidereal_chart` 对应应用通用恒星定义动态 ayanamsa
（命名口径 `--star-defined-ayanamsa Shaula:240` 即真 Mula：启动后摘要
`恒星黄道 · Shaula 定义 240.000° · 黄经偏移 N.NNN° · 12 锚点`；真 Citra
等价于 `Spica:180`；领域入口见 ADR-0507）
恒星黄道视图（ADR-0449、ADR-0450）：以启动参数
`--star-defined-ayanamsa STAR:DEG` 启用时，主程序在本命视图初始与每次
重建后调用 `make_western_star_defined_sidereal_chart_view_model(provider,
chart, star, longitude_deg)`，摘要如 `恒星黄道 · Regulus 定义 150.000° ·
黄经偏移 0.190° · 12 锚点`；`state.star_defined_sidereal_chart_list` 为 12
条（如首条 `太阳 本命 238.922° 恒星 238.732°`）。默认关闭时两状态为空；
只读；不改变既有 Spica/system-kind 状态、页面、盘种或视觉。
`state.named_dynamic_sidereal_chart` 对应应用命名动态 ayanamsa 恒星黄道
视图（ADR-0513）：以启动参数 `--dynamic-ayanamsa NAME` 启用时，主程序在
本命视图初始与每次重建后调用
`make_western_named_dynamic_sidereal_chart_view_model(provider, chart,
ayanamsa)`，摘要如 `恒星黄道 · True Citra 定义 · 黄经偏移 24.199° ·
12 锚点`（`gil-brand` 为 `恒星黄道 · Galactic Center (Gil Brand) 定义 ·
黄经偏移 22.832° · 12 锚点`，`gal-equ-mula` 为 `恒星黄道 · Galactic
Equator mid-Mula 定义 · 黄经偏移 23.774° · 12 锚点`）；
`state.named_dynamic_sidereal_chart_list` 为 12 条（如首条 `太阳 本命
238.922° 恒星 214.723°`）。默认关闭时两状态为空；只读；不改变既有
Spica/system-kind/通用恒星定义/自定义锚点状态、页面、盘种或视觉。
`state.anchored_sidereal_chart` 对应应用自定义 ayanamsa 锚点恒星黄道视图
（ADR-0452）：以启动参数 `--ayanamsa-anchor JD:DEG` 启用时，主程序在本命
视图初始与每次重建后调用
`make_western_anchored_sidereal_chart_view_model(chart, anchor, kind)`，
摘要如 `恒星黄道 · 自定义锚点 JD 2451545.000 23.850° · 真 · 黄经偏移
24.213° · 12 锚点`；`state.anchored_sidereal_chart_list` 为 12 条（如首条
`太阳 本命 238.922° 恒星 214.709°`）。默认关闭时两状态为空；只读；不
改变既有 Spica/system-kind/通用恒星定义状态、页面、盘种或视觉。

`state.draconic_chart` 对应应用龙首盘语义视图：以显式
`NodeModel::TrueNode` 调用 `build_draconic_chart(provider, chart,
NodeModel::TrueNode)`，读取节点黄经与平移后的十曜、上升/中天黄经，经
`chart_point_name` 生成本命/龙首黄经文本。摘要如 `龙首盘 · 真交点 ·
北交点 345.270° · 12 锚点`；`state.draconic_chart_list` 为 12 条（首条
`太阳 本命 238.922° 龙首 253.652°`，末条 `中天 本命 62.328° 龙首
77.058°`）。只读；本命视图缺失或计算失败时为空；不改变页面、盘种或
视觉。

`state.harmonic_chart` 对应应用泛音盘语义视图：以谐波数 5 与默认
`HarmonicChartOptions` 调用 `build_harmonic_chart(chart, 5, options)`，
读取谐波后的十二锚点黄经与相位，经 `chart_point_name`、`aspect_name`
生成文本。摘要如 `泛音盘 H5 · 12 锚点 · 22 相位`；
`state.harmonic_chart_list` 为 12 条（首条 `太阳 本命 238.922° 泛音
114.609°`，末条 `中天 本命 62.328° 泛音 311.640°`）；
`state.harmonic_chart_aspects` 为 22 条（首条 `太阳 合相 水星 分离
7.186° 容许 7.186°`）。只读；本命视图缺失或计算失败时为空；不改变
页面、盘种或视觉。

`state.midpoints` 对应应用中点表语义视图：调用 `chart_midpoints(chart)`
求十曜、上升与中天两两组合的 66 对中点轴，按 `midpoint_anchor_name`、
`sign_degree_text` 生成直接短弧中点与 180° 对点的黄经、星座度分与落宫
文本。摘要为 `中点表 66 对 · 12 锚点`；`state.midpoints_list` 为 66 条
（首条 `太阳/月亮 直接 242.811° 射手 2°48′ 4宫 对点 62.811° 双子
2°48′ 10宫`，末条 `上升/中天 直接 105.204° 巨蟹 15°12′ 11宫 对点
285.204° 摩羯 15°12′ 5宫`）。只读；本命视图缺失或计算失败时为空；
不改变页面、盘种或视觉。

`state.midpoint_aspects` 对应应用中点相位语义视图：以默认
`MidpointAspectOptions`（`orb_deg=1.5`、`include_opposite=false`）调用
`midpoint_aspects(chart, options)`，求 66 个独立中点对第三锚点的五个
主相位，经 `midpoint_anchor_name`、`aspect_name` 生成文本。摘要如
`中点相位 69 条 · 容许 1.500°`；`state.midpoint_aspects_list` 为 69 条
（首条 `太阳/月亮 六合 冥王星 直接 中点 242.811° 分离 58.895° 容许
1.105°`，末条 `海王星/中天 刑相 冥王星 直接 中点 30.904° 分离
89.197° 容许 0.803°`）。只读；本命视图缺失或计算失败时为空；不改变
页面、盘种或视觉。

`state.extended_midpoints` 对应应用扩展中点表语义视图：调用
`chart_midpoints_extended(chart)` 求十曜、上升、中天与七赫尔墨斯点两两
组合的 171 对中点轴，按 `extended_midpoint_anchor_name`、
`sign_degree_text` 生成直接短弧中点与 180° 对点的黄经、星座度分与落宫
文本。摘要为 `扩展中点表 171 对 · 19 锚点`；
`state.extended_midpoints_list` 为 171 条（首条 `太阳/月亮 直接 242.811°
射手 2°48′ 4宫 对点 62.811° 双子 2°48′ 10宫`，末条 `胜利点/复仇点
直接 275.956° 摩羯 5°57′ 5宫 对点 95.956° 巨蟹 5°57′ 11宫`）。
只读；本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.extended_midpoint_aspects` 对应应用扩展中点相位语义视图：以默认
`MidpointAspectOptions`（`orb_deg=1.5`、`include_opposite=false`）调用
`midpoint_aspects_extended(chart, options)`，求 171 个独立扩展中点对第三
扩展锚点的五个主相位，经 `extended_midpoint_anchor_name`、`aspect_name`
生成文本。摘要如 `扩展中点相位 222 条 · 容许 1.500°`；
`state.extended_midpoint_aspects_list` 为 222 条（首条 `太阳/月亮 六合
冥王星 直接 中点 242.811° 分离 58.895° 容许 1.105°`，末条 `胜利点/
复仇点 拱相 精神点 直接 中点 275.956° 分离 120.098° 容许 0.098°`）。
只读；本命视图缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.midpoint_to_midpoint_aspects` 对应应用中点与中点相位语义视图：以
默认 `MidpointToMidpointAspectOptions`（`orb_deg=1.5`、
`exclude_shared_anchors=false`、`include_opposite=false`）调用
`midpoint_to_midpoint_aspects(chart, options)`，求 66 个独立 direct 中点
之间两两的五主相位，经 `midpoint_anchor_name`、`aspect_name` 生成文本。
摘要如 `中点间相位 219 条 · 容许 1.500°`；
`state.midpoint_to_midpoint_aspects_list` 为 219 条（首条 `太阳/月亮
合相 月亮/水星 直接 中点 242.811°/242.093° 分离 0.719° 容许
0.719°`，末条 `冥王星/上升 拱相 上升/中天 直接 中点
224.893°/105.204° 分离 119.689° 容许 0.311°`）。只读；本命视图缺失或
计算失败时为空；不改变页面、盘种或视觉。

`state.extended_midpoint_to_midpoint_aspects` 对应应用扩展中点与中点相位
语义视图：以默认 `MidpointToMidpointAspectOptions`（`orb_deg=1.5`、
`exclude_shared_anchors=false`、`include_opposite=false`）调用
`midpoint_to_midpoint_aspects_extended(chart, options)`，求 171 个扩展
中点之间两两的五主相位，经 `extended_midpoint_anchor_name`、
`aspect_name` 生成文本。摘要如 `扩展中点间相位 1053 条 · 容许 1.500°`；
`state.extended_midpoint_to_midpoint_aspects_list` 为 1053 条（首条
`太阳/月亮 合相 太阳/必然点 直接 中点 242.811°/242.093° 分离
0.719° 容许 0.719°`，末条 `必然点/胜利点 六合 胜利点/复仇点 直接
中点 217.097°/275.956° 分离 58.859° 容许 1.141°`）。只读；本命视图
缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.dial90` 对应应用 90°盘与中点树语义视图：以默认 `Dial90Options`
（`orb_deg=1.0`）调用 `dial90(chart, options)`，求 12 锚点盘位、合/刑/冲
硬相位接触与按焦点分组的中点树，经 `chart_point_name`、`aspect_name`
生成文本。摘要如 `90°盘 12 锚点 · 3 接触 · 25 图像 · 容许 1.000°`；
`state.dial90_list` 为 12 条（首条 `太阳 黄经 238.922° 盘位
58.922°`）；`state.dial90_contacts` 为 3 条（首条 `太阳 冲相 天王星 分离
179.455° 容许 0.545°`）；`state.dial90_midpoint_tree` 为 25 条（首条
`太阳 水星/天王星 刑相 中点 148.476° 盘位 58.476° 分离 90.446° 容许
0.446°`，末条 `中天 月亮/天王星 刑相 中点 333.084° 盘位 63.084° 分离
89.244° 容许 0.756°`）。只读；本命视图缺失或计算失败时为空；不改变
页面、盘种或视觉。

`state.folded_dial` 对应应用 45°/22.5° 折叠盘语义视图（应用以 45°盘
运行）：以默认 `MidpointDialOptions`（`orb_deg=1.0`）调用
`midpoint_dial(chart, FortyFive, options)`，求 12 锚点盘位、数值精确角接触
与按焦点分组的中点树，经 `chart_point_name` 生成文本。摘要如 `45°折叠盘
12 锚点 · 3 接触 · 37 图像 · 容许 1.000°`；`state.folded_dial_list` 为
12 条（首条 `太阳 黄经 238.922° 盘位 13.922°`）；
`state.folded_dial_contacts` 为 3 条（首条 `太阳 天王星 精确 180.000°
分离 179.455° 容许 0.545°`）；`state.folded_dial_midpoint_tree` 为 37 条
（首条 `太阳 水星/天王星 精确 90.000° 中点 148.476° 盘位 13.476° 分离
90.446° 容许 0.446°`，末条 `中天 月亮/上升 精确 135.000° 中点
197.390° 盘位 17.390° 分离 135.062° 容许 0.062°`）。只读；本命视图
缺失或计算失败时为空；不改变页面、盘种或视觉。

`state.extended_dial90` 对应应用扩展 90°盘与中点树语义视图：以默认
`Dial90Options`（`orb_deg=1.0`）调用 `dial90_extended(chart, options)`，
求 19 个扩展锚点盘位、合/刑/冲硬相位接触与按焦点分组的中点树，经
`extended_midpoint_anchor_name`、`aspect_name` 生成文本。摘要如 `扩展
90°盘 19 锚点 · 5 接触 · 73 图像 · 容许 1.000°`；
`state.extended_dial90_list` 为 19 条（首条 `太阳 黄经 238.922° 盘位
58.922°`）；`state.extended_dial90_contacts` 为 5 条（首条 `太阳 冲相
天王星 分离 179.455° 容许 0.545°`）；
`state.extended_dial90_midpoint_tree` 为 73 条（首条 `太阳 水星/天王星
刑相 中点 148.476° 盘位 58.476° 分离 90.446° 容许 0.446°`，末条
`复仇点 冥王星/必然点 刑相 中点 273.485° 盘位 3.485° 分离 89.497°
容许 0.503°`）。只读；本命视图缺失或计算失败时为空；不改变页面、盘种
或视觉。

`state.extended_folded_dial` 对应应用扩展 45°/22.5° 折叠盘语义视图
（应用以 45°盘运行）：以默认 `MidpointDialOptions`（`orb_deg=1.0`）调用
`midpoint_dial_extended(chart, FortyFive, options)`，求 19 个扩展锚点盘位、
数值精确角接触与按焦点分组的中点树，经 `extended_midpoint_anchor_name`
生成文本。摘要如 `扩展 45°折叠盘 19 锚点 · 7 接触 · 135 图像 · 容许
1.000°`；`state.extended_folded_dial_list` 为 19 条（首条 `太阳 黄经
238.922° 盘位 13.922°`）；`state.extended_folded_dial_contacts` 为 7 条
（首条 `太阳 天王星 精确 180.000° 分离 179.455° 容许 0.545°`）；
`state.extended_folded_dial_midpoint_tree` 为 135 条（首条 `太阳 月亮/
福点 精确 45.000° 中点 193.501° 盘位 13.501° 分离 45.421° 容许
0.421°`，末条 `复仇点 冥王星/必然点 精确 90.000° 中点 273.485° 盘位
3.485° 分离 89.497° 容许 0.503°`）。只读；本命视图缺失或计算失败时为
空；不改变页面、盘种或视觉。

`state.zodiacal_releasing` 对应应用黄道释放语义视图，由固定 211 年
（一完整 L1 循环、默认 `max_level=2`、`year_days=360`、LB 对宫）调用
`zodiacal_releasing_from_chart` 得到；默认从福点起运（视图函数可显式
传精神点）。格式为
`目标 0.000 年 · 起运 福点 狮子 · L1 狮子 太阳 0.000–19.000 年（主峰） · L2 狮子 太阳 0.000–1.583 年（主峰）`
（“年”为 `year_days` 天，默认 360 天；每层“L层 星座 年主 起–止 年”，
标记按主峰/峰值/中峰/次峰/角宫与 LB）。`state.zodiacal_releasing_periods`
为 12 个 L1 主周期表，如
`狮子 太阳 0.000–19.000 年（主峰） · 处女 水星 19.000–39.000 年 · … · 巨蟹 月亮 186.000–211.000 年`。
目标时刻复用共享 `input.target_time`，留空取星盘时刻（目标年龄 0）；
初始视图使用星盘时刻。目标早于本命、达到 211 年跨度末端或计算失败时
两份状态为空；两份状态只读，不改变页面、盘种或视觉。

`state.decennials` 对应应用希腊十年语义视图，由固定 75.25 年
（903 个月、7 个 L1 主周期的一完整轮、默认 `max_level=2`、
`year_days=360`、起算规则宗派光体）调用 `decennials` 得到；格式为
`目标 0.000 年 · 夜生 · 起运 月亮（宗派光体） · L1 月亮 0.000–10.750 年 · L2 月亮 0.000–2.083 年`
（“年”为 `year_days` 天，默认 360 天；每层“L层 主宰 起–止 年”）。
`state.decennials_periods` 为 7 个 L1 主周期表，如
`月亮 0.000–10.750 年 · 火星 10.750–21.500 年 · … · 太阳 64.500–75.250 年`。
目标时刻复用共享 `input.target_time`，留空取星盘时刻（目标年龄 0）；
初始视图使用星盘时刻。目标早于本命、达到 75.25 年跨度末端或计算失败时
两份状态为空；两份状态只读，不改变页面、盘种或视觉。

`state.composite` 对应已构建的组合盘视图，格式为 `第一盘 UT1 … · 第二盘
UT1 … · 地点一 北纬 … · 东经 … · 地点二 北纬 … · 东经 … · 说明 中点合成
· 不合成速度`；参考地点宫头法下末段为 `说明 参考地点 22.32°,114.17°`。
第二盘由启动参数 `--partner-*` 或顶部“第二盘”面板提供，未覆盖的时刻/
坐标沿用第一盘；宫头法与参考地点由组合盘宫头面板设置，
`state.composite_house_method` 与
`state.composite_reference_latitude`/`state.composite_reference_longitude`
显示已提交设置；两盘任一不可用或合成失败时该状态为空，组合盘页显示
不可用。

`state.davison` 对应应用戴维森时空盘视图的五行信息：格式为 `第一盘 UT1 …
· 第二盘 UT1 … · 地点一 北纬 … · 东经 … · 地点二 北纬 … · 东经 … ·
说明 UT1 时间中点 · 经纬度中点`。第二盘沿用启动参数 `--partner-*` 与
顶部“第二盘”面板的覆盖值，未覆盖时与第一盘相同；戴维森盘由
`build_davison_chart` 以两盘 UT1 中点与经纬度中点重建，仅视图与只读
语义状态接入，不含戴维森推运/返照变体或页面（马盘另见 ADR-0401）。

`state.marks` 对应应用马盘视图的六行信息：格式为 `第一方马盘 UT1 … ·
北纬 … · 东经 … · 第二方马盘 UT1 … · 北纬 … · 东经 … · 关系盘 UT1 … ·
地点一 北纬 … · 东经 … · 地点二 北纬 … · 东经 … · 说明 本命与戴维森
关系盘二次中点`。两方马盘由 `build_marks_chart` 以各自本命盘与同一
戴维森关系盘再做一次戴维森中点得到；第二盘输入与组合盘/戴维森盘共用，
不可用时为空；只读，不改变页面、盘种或视觉。

`state.relocation` 对应应用重置盘视图的五行信息：格式为 `本命地点 北纬
… · 东经 … · 重置地点 北纬 … · 东经 … · 上升 本命 … · 重置 … · 中天
本命 … · 重置 … · 说明 同出生时刻与宫制 · 仅换地点`。重置盘由
`build_relocation_chart` 以本命请求的同一 TDB/UT1/TT 与宫制、仅替换迁移
地点重建；迁移地点由启动参数 `--relocation-latitude`/
`--relocation-longitude` 给出，未给出时沿用第一盘地点（此时上升/中天与
本命相同）；只读，不改变页面、盘种或视觉。

`state.relationship` 对应已构建的关系盘视图，格式为 `第一盘 UT1 … ·
第二盘 UT1 … · 地点一 北纬 … · 东经 … · 地点二 北纬 … · 东经 … · 说明
跨盘相位与互落宫位`；第二盘输入与组合盘共用，不可用时为空。
`state.relationship_partner_ascendant`/`midheaven`/`partner_houses`
对应关系盘页“关系盘面”块中的第二盘升中、左栏“两盘十二宫宫头”的
第二盘列以及圆盘上的细蓝第二盘宫头线；第一盘升中与宫头仍在画面中展示，
`state.relationship` 本身不扩充这些字段。
关系盘相关视图状态由主程序持有的最近一次关系盘视图提供，切换盘种
不会清空；筛选面板的打开状态在切换盘种时关闭，草稿序号保留。
关系盘跨盘相位筛选面板只作用于跨盘相位表与圆盘中心连线；互落宫位、
两盘宫头/升中、`state.relationship` 五行关系信息与页脚均不筛选。
`state.relationship_filter_aspect`/`body` 是面板草稿，切换分段不会改变
已提交筛选；点击 `relationship_filter.apply` 或按回车后主程序重建关系盘，
`state.relationship_filter_label`/`aspect_count`/`aspects` 与页面标题同步
更新，面板关闭；重建失败时保留上一份关系盘视图，面板保持打开并在
面板内显示错误文本（没有独立的 LAP 错误状态，可继续观察面板与旧视图）。
`relationship_filter.close`、`Esc` 与点击面板外关闭面板并丢弃草稿；
点击顶部按钮可收起/重新打开，重新打开时用已提交筛选预填草稿。
切换盘种、打开时间/地点、第二盘、参考地点或日期搜索面板会关闭该面板；
主盘或第二盘更新后已提交筛选继续作用于关系盘。关系盘筛选没有独立
命令行参数，也不持久化到配置文件。
`state.comparison` 对应比较盘视图中的四行摘要，格式为
`第一盘时间 UT1 … · 北纬 … · 东经 … · 第一盘角度 上升 … · 中天 … · 宫制
· 第二盘时间 … · 第二盘角度 …`；两盘各自独立计算，第二盘面板更新或
第一盘提交时重建。
`state.comparison_aspects` 对应比较盘每列右半栏的“盘内相位（N）”文本表：
按“第一盘：相位行 · … | 第二盘：相位行 · …”列出两盘 `view.aspects`
原始行；比较盘不可用时为空。
`state.partner_time_text`/`state.partner_latitude`/
`state.partner_longitude` 显示第二盘的显式覆盖值（不是生效值）；
`state.partner_time_jd_override` 只在第二盘面板打开时反映当前时刻是否为
命令行 JD 覆盖值。
`state.transit_search` 由当前搜索页已提交的同模式搜索给出：流年摘要
格式如 `太阳 · 共 6 条 · 输入 UTC · 事件 UT1`，事件行如
`2025-08-04 00:43:33 UT1  流日→火 拱相 120.00°`；推运摘要以
`推运 ` 开头，事件行如 `2048-03-26 05:26:46 UT1  推日→天 刑相
90.00° · 22.651 年`；太阳弧摘要以 `太阳弧 ` 开头，事件行如
`2048-03-26 05:26:50 UT1  弧日→天 刑相 90.00° · 弧 21.744°`。
事件时间显示为 UT1，起止输入按搜索提交时的
已提交时间基准解释。第一次搜索前该状态为空；首次成功搜索后即使
0 条事件也保留摘要，页面显示“共 0 条”。第一盘输入提交成功会清空
已保存的搜索设置与结果；切换盘种关闭搜索面板但不清空结果，返回
同一搜索页后 `topbar.transit_search` 可重新打开并预填；切换到另一
搜索页时旧模式结果不会显示或预填，直到在该页重新搜索。
`state.transit_search_body` 是当前面板草稿选择，不保证等于上一次结果
星体；结果星体名称在摘要中。`state.transit_search_page` 在结果存在且
非空时给出“当前页/总页数”，翻页只改页码，不重新搜索；
`state.transit_search_error` 非空时保留上一次同模式成功结果的
`state.transit_search` 与页码。

`<prefix>:canvas` 及其 `state` 子节点由 CanvasAgency 提供窗口尺寸、
缩放和变换信息。状态节点使用零尺寸 bounds；它们用于观察，不是点击目标。
LAP 客户端应使用 `observe.snapshot` 得到的 bounds，而不是假设固定坐标。

应用在当前帧绘制后更新 World。当前上游基线为 **LAP 0.3**
（`libliui-agency/0.3`，`liblibliui_agency.so` SOVERSION 3、
`liblibliui_agency_host.so` SOVERSION 1）：`session.hello` 强校验 0.3；
`act`/`command` 成功响应自带内嵌变更对象（含 `result`、`seq`、
`semantic_changed`、`changes`、`visual_pending`），因此 `command
chart.set_kind` 的盘种标识在响应 `result.result.kind`（经 `scripts/lap call`
包装后完整外层为 `{"method":"command","ok":true,"result":{"result":{"kind":…},…}}`）。
单客户端在无他人持有写租约且不带租约凭证键时默认自由写，无需先取租约；多
客户端并发写入时才用 `session.lease_acquire` 取 `lease_token`/`lease_epoch`。
若需确认整棵语义树或新帧画面，再 `observe.snapshot` 或 `render.snapshot`；
不要只凭动作返回前的旧节点文本判断已变更。另注意 libliui 公共 ABI 为实验性
（见 libliui `docs/ABI-POLICY.md`）：每次更新 `libliui` 源码后必须先在
`libliui/build` 重新构建共享库，再重编 qizheng，禁止新头文件配旧 `.so`。

## 命令

当前提供：

```json
{
  "name": "chart.set_kind",
  "args": {"kind": "qizheng"}
}
```

`kind` 接受 `qizheng`、`western`、`solar-return`、`lunar-return`、
`transit`、`progression`、`composite`、`relationship`、`solar-arc`、
`comparison`，也接受
中文盘种名与下划线别名。命令会关闭盘种菜单并收起已打开的时间/地点、
第二盘、组合盘宫头/参考地点与流年/推运/太阳弧搜索面板，然后切换当前盘种；结果返回
对应稳定标识，如
`{"kind":"solar-return"}`。

```sh
../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock command \
  --params '{"name":"chart.set_kind","args":{"kind":"western"}}' --pretty
```

## 语义动作

`act` 的 `click` 由对象当前 bounds 中心合成一次左键按下，走与真实指针
相同的 `handle_shell_pointer` 状态转换，然后请求下一帧：

```sh
../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock act \
  --params '{"node":"qizheng:object:topbar.chart_kind","action":"click","args":{}}'

../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock act \
  --params '{"node":"qizheng:object:chart_menu.western","action":"click","args":{}}'
```

菜单项只在菜单展开后才能通过 `dispatch_action` 校验；不要直接对已关闭
菜单的节点调用 `act`。

输入面板的语义动作同样通过当前 bounds 点击；文本框的 `click` 只负责
聚焦，文本内容用 `input.inject` 的 `text`/`key` 事件写入。`input.apply`
会调用与真实“应用”按钮相同的提交函数，并在四柱用时存在时更新七政
年/月/时柱、在昼夜变化时更新卦气后重建七政、西洋本命、太阳/太阴返照、
流年、推运与组合盘视图。`input.local_time` 是与
`input.time` 独立的四柱用时字段；四柱用时留空时，也可在
`input.year_pillar`、`input.month_branch` 与 `input.hour_branch` 直接填写
显式年柱、月支与时支，
留空沿用当前值。

`input.year_pillar.prev`/`input.year_pillar.next`、
`input.month_branch.prev`/`input.month_branch.next` 与
`input.hour_branch.prev`/`input.hour_branch.next` 是六个草稿步进按钮。
字段非空时按字段文本步进，字段为空时以 `ChartInputCurrent` 的当前活动
年柱/月支/时支起步；只改草稿，不自动 `apply`。四柱用时非空时这些对象
带 disabled 标志，点击不生效且不移动焦点。步进成功后焦点落在对应字段。

`input.time` 与 `input.local_time` 还接受 `input.inject` 的 pointer
`scroll` 事件：指针位于字段内且 `wheel=true` 时，`scroll_y` 正/负分别
前进/后退一小时；`mods` 含 Shift 时前进/后退一日。该动作只改草稿，
字段为空且有已提交值时以当前文本起步；成功后焦点落在该字段，仍需
`input.apply`。只处理离散鼠标滚轮，不处理 `wheel=false` 的触摸板
平滑滚动或字段外的滚动；滚动步进本身没有新增按钮对象。

`input.flow_now` 是流年虚岁字段右侧的“当前”按钮：优先取“星盘时刻”
草稿中的民用年份，草稿为空时取已提交星盘时刻的民用年份，按
`当前本地年份 - 出生年份 + 1` 写入 `input.flow_age` 并聚焦，仍需
`input.apply` 才重建视图。没有民用日期或格式无效时写入
`state.input_error`，保留面板且不改草稿。应用后的流年虚岁等于当前
虚岁时，`state.flow_month_limit` 按当前农历月与出生农历月给出月限；
其他流年虚岁为空。

`input.year_pillar.pick`/`input.month_branch.pick`/
`input.hour_branch.pick` 打开临时干支选择菜单，对象存在时读取当前选项
`input.picker.0`..；选择菜单的天干/相配完整干支或十二支后只改对应草稿并
聚焦字段，仍需 `input.apply`。`state.input_picker` 为 `none`、
`year_stem`、`year_branch`、`month_branch` 或 `hour_branch`；年柱先选
天干，随后六个菜单项是“甲子”式的完整干支。四柱用时非空时三个选择
按钮带 disabled 且不打开菜单。选择、菜单外点击与 Esc 只关闭菜单，面板
保持打开；菜单打开时由 `handle_shell_pointer`/`handle_shell_key` 优先
消费输入。菜单内键盘上下/回车选择尚未实现；决定见
[ADR-0123](adr/0123-app-input-pillar-branch-picker.md)。

```sh
../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock act \
  --params '{"node":"qizheng:object:topbar.time_location","action":"click","args":{}}'

../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock act \
  --params '{"node":"qizheng:object:input.time","action":"click","args":{}}'

../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock act \
  --params '{"node":"qizheng:object:input.local_time","action":"click","args":{}}'

../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock act \
  --params '{"node":"qizheng:object:input.house.whole_sign","action":"click","args":{}}'

../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock act \
  --params '{"node":"qizheng:object:input.day.night","action":"click","args":{}}'

../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock act \
  --params '{"node":"qizheng:object:input.apply","action":"click","args":{}}'
```

流年/推运/太阳弧搜索面板的 `transit_search.*` 对象只在流年、推运或
太阳弧页打开搜索面板时存在；`transit_search.apply` 与真实“搜索”按钮
共用提交路径：流年页调用 `find_transit_aspects`，推运页调用
`find_progression_aspects`（应用启用逆向次限），太阳弧页调用
`find_solar_arc_aspects`（目标不得早于本命），成功后回到第 1 页，
失败时保留上次成功结果。
`transit_search.prev`/`.next` 修改当前结果页，不重新搜索；首页/末页的
对应按钮带 disabled 标志。`transit_search.close`、`Esc` 与点击面板外
关闭面板；关闭后重新打开会从已提交搜索预填。

## 原始输入注入

`input.inject` 支持 `pointer`、`key`、`text`、`ime`、`touch`。事件通过
libliui 公共的 `Window::inject_pointer/key/text_input/touch` 进入，与真实
输入使用同一窗口回调路径：

```sh
# 点击顶部“盘种”按钮
../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock input.inject \
  --params '{"event":{"type":"pointer","phase":"press","x":88,"y":20,"button":"left"}}'

# 按 Esc 关闭已展开的菜单
../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock input.inject \
  --params '{"event":{"type":"key","phase":"press","key":"Escape"}}'

# 聚焦星盘时刻或四柱用时字段后：Ctrl+A 全选，再写入新的时刻
../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock input.inject \
  --params '{"event":{"type":"key","phase":"press","key":"a","mods":2}}'

../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock input.inject \
  --params '{"event":{"type":"text","text":"2025-08-01T12:00:00"}}'
```

上例坐标是当前默认布局下按钮中心；实际测试应先从 `observe.snapshot` 或
语义对象读取 bounds。键盘 `mods` 使用 shift=1、ctrl=2、alt=4、super=8。
`text`/`ime` 事件只有在有焦点文本字段时才会写入；字段点击、焦点和值
由 `input.*` 与 `state.input_focus` 观察。`Tab`、`Shift+Tab`、回车与
`Esc` 同样通过 `key` 事件进入面板的键盘路径；第一盘面板有十个文本字段
（星盘时刻、四柱用时、显式年柱、月支、时支、纬度、经度、流年虚岁、
返照目标、目标时刻），
第二盘面板有三个文本字段（第二盘时刻、纬度、经度），组合盘宫头面板有
两个（参考地点纬度、经度）加中点/参考地点分段。`topbar.partner` 与
`partner_input.*` 的 `click` 走同一指针状态机，`partner_input.apply`
与真实“应用”按钮共用第二盘提交函数：空时刻在非 JD 覆盖时清除时刻
覆盖、空坐标清除对应覆盖，空时刻遇到 JD 覆盖时保持 JD；应用后同时重建
组合盘、关系盘与比较盘，并更新 `state.composite`/`state.relationship`/
`state.comparison`。
第二盘面板在 JD 时刻覆盖有效时多出“沿用第一盘时刻”按钮
（`partner_input.clear_jd`，不进入 Tab 循环）：点击后立即清除第二盘时间
覆盖（`civil_time`/`jd_tdb`/`jd_ut1`），保留坐标覆盖与面板，清空时刻文本
并隐藏按钮；`state.partner_time_jd_override` 由 `true` 变为 `false`，
组合盘/关系盘第二盘时间改为跟随第一盘，之后空时刻的普通留空语义恢复。
`topbar.composite_reference` 与 `composite_input.*` 同样走真实指针状态机，
`composite_input.apply` 与真实“应用”按钮共用组合盘提交函数：中点法可留空
参考地点，参考地点法必须填写合法坐标；应用后只重建组合盘并更新
`state.composite_house_method`、`state.composite_reference_*` 与
`state.composite`，不影响关系盘。`composite_input.preset.first`/
`.preset.second` 是草稿动作：把两个参考地点文本框填为当前第一盘/第二盘
生效地点的四位小数文本，并把 `state.composite_input_method` 切到
`reference_place`；不改变 `state.composite_house_method`，仍需
`composite_input.apply` 或回车提交。

## 窗口帧捕获

`render.snapshot` 返回缓存的 BGRA8 帧。小帧用 inline base64，大帧自动写入
artifact，由客户端通过 `blob.read` 读取；应用本身不做 PNG 编码。
`../libliui/scripts/lap capture` 和 `probe --capture` 会把返回的 BGRA8
转成 PNG。

提供器在首次请求时可能返回 `not ready; retry request` 并安排下一帧捕获；
客户端会按协议重试。已有缓存帧后，响应返回最近一次捕获帧并同时请求
下一帧，因此单次 `capture` 可能滞后一帧；需要动作后的视觉结果时，应
比较响应的 `frame_generation`，或在短暂等待后再次抓取而取得新帧
（本仓库的人工 LAP 验证即使用后者）。它仍是缓存帧，不保证恰为请求
瞬间的画面。

## 调试流程示例

```sh
../libliui/scripts/lap run --app build-app/app/qizheng_app \
  --socket /tmp/qizheng-lap.sock --pid-file /tmp/qizheng-lap.pid

../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock observe.snapshot \
  --pretty

../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock act \
  --params '{"node":"qizheng:object:topbar.chart_kind","action":"click","args":{}}'

../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock act \
  --params '{"node":"qizheng:object:chart_menu.western","action":"click","args":{}}'

../libliui/scripts/lap capture --socket /tmp/qizheng-lap.sock \
  --output /tmp/qizheng-western.png

../libliui/scripts/lap stop --pid-file /tmp/qizheng-lap.pid
```

## 实现边界

- host、CanvasAgency、动作/命令/输入回调和 tick 在应用进程内创建；只有
  传入 `--agency` 才会启动；
- `LapFrameSnapshot`（`app/src/lap_frame.*`）只负责缓存帧、base64/artifact
  和 `render.snapshot`；`lap_input.*` 只负责 JSON 事件到公开输入接口的映射；
- 应用状态仍由 `ShellState`、`ChartRequest` 与视图模型持有，World 只是
  语义投影；四柱用时另由 `ChartInputCurrent`/`FourPillars` 与活动规则
  输入保存，没有第二套业务状态或领域计算；
- 语义 `click` 与真实指针共用 `handle_shell_pointer`，命令
  `chart.set_kind` 与菜单选择共用 `select_chart_kind`；输入面板的字段
  点击、基准/宫制选择、应用/取消与真实指针共用同一状态机，
  `input.inject` 与 LAP 语义动作最终都进入窗口的公开输入/文本回调；
- `input.local_time` 与 `input.time` 是两个独立字段；`input.apply` 会经
  `parse_chart_input` 调 `four_pillars`。四柱用时存在时，主程序用其年柱、
  节气月支与时柱更新规则输入和 `ChartRequest` 时支；清空后这些派生值
  保留为显式输入。四柱用时留空时，`input.year_pillar` 接受有效六十甲子
  （中文或拼音），`input.month_branch` 与 `input.hour_branch` 接受十二支
  （中文或拼音），空值沿用当前显式年/月柱/时支；四柱用时非空时忽略
  这三个字段。时支非空值写入 `ChartRequest::hour_branch`，从而改变命宫、
  大限区间与盘面。四柱模式下年/月/时柱快捷键被锁，`↑`/`↓` 身法仍可用；
  六个步进按钮共用 `handle_shell_pointer`；字段为空时以
  `ChartInputCurrent` 当前活动值为起点，四柱用时非空时按钮禁用；
- `input.time`/`input.local_time` 的滚轮步进也走
  `handle_shell_pointer` 的 scroll 分支：只接受 `wheel=true`，按
  `scroll_y` 方向调整小时或 Shift 日，经 `shift_civil_time` 修改草稿后
  用 `resolve_civil_time`/`four_pillars` 前后校验；不改动
  `ChartInputCurrent` 或已提交状态。原生命令行不新增选项，
  LAP 通过 `input.inject` 的 pointer scroll 事件覆盖该路径；
- 干支选择菜单状态由 `ShellState::input_picker_field`/`input_picker_stem`
  持有：年柱字段 2 先为 `-1`（天干阶段），点击天干后设为 0..9 的序号
  （地支阶段，菜单显示六个相配完整干支）；月支/时支字段 3/4 直接使用
  十二支。`shell_input_picker_rect` 按字段与菜单项数计算浮层矩形；
  选择、外部点击、Esc 与输入面板关闭都清除菜单状态；选择分支只写
  `input_edits[field]` 并 `set_input_focus`，不改已提交输入或自动应用；
- 窗口关闭或应用正常退出时，应用先停止 host tick 线程，再销毁
  CanvasAgency、World host 与帧提供器；`lap stop` 以 SIGTERM 终止常驻
  进程，socket 由系统清理/下次 `lap run` 处理。

当前投影盘种菜单、时间/地点输入面板、星盘/四柱用时、提交后的共享输入
状态（含昼夜）、当前四柱/规则摘要/卦气与盘种状态；
没有为输入面板增加独立命令，文本字段的写入通过 `input.inject` 完成。
没有 `time` 能力、AT-SPI 投影或独立视觉旁路；LAP 看到的是应用当前
已绘制帧之后的语义状态。

## 已执行验证

2026-12-25 在本机 Wayland 会话中执行：

- `lap probe` 成功完成握手、`describe`、`observe.snapshot` 和
  `render.snapshot`，捕获 `2430×1320` 窗口帧；
- `act` 点击 `topbar.chart_kind` 后菜单展开，状态节点变为
  `state.menu_open=true`，并出现七政四余、西洋占星、太阳返照、太阴返照、
  流年、推运、组合盘、关系盘八个菜单项对象；
- `act` 点击 `chart_menu.western` 后盘种变为 `western`、菜单关闭；
- `command chart.set_kind` 切回七政四余，命令结果（0.3 内嵌 `result.result.kind`）返回新盘种；
- `input.inject` 的 pointer 按下打开菜单，随后 key `Escape` 关闭菜单；
- `act` 打开 `topbar.time_location` 后面板展开，`input.time`/`local_time`/
  `latitude`/`longitude`/`flow_age`/`return_target`/`target_time`、UTC/UT1、
  宫制、昼夜、应用/取消对象与 `state.input_*` 节点出现；
- `act` 打开 `topbar.partner` 后第二盘面板展开，`partner_input.time`/
  `latitude`/`longitude`、UTC/UT1、应用/取消对象与 `state.partner_*` 节点
  出现，且第一盘面板同时关闭；
- `act` 打开 `topbar.composite_reference` 后组合盘宫头面板展开，
  `composite_input.method.midpoint`/`.method.reference_place`、
  `.latitude`/`.longitude`、应用/取消对象与 `state.composite_*` 节点出现，
  且其它面板同时关闭；
- 通过 `act` 聚焦字段并用 `input.inject` 写入
  `2025-08-01T12:00:00`、`39.9042`、`116.4074`，切换整宫制后点击
  `input.apply`，面板关闭且 `state.time_text`、`state.latitude`、
  `state.longitude`、`state.house_system` 更新；各盘用新输入重建，
  切到西洋盘可见页头经纬度与页脚时间变化；
- 输入非法纬度 `90` 并应用时，`state.input_error` 显示中文错误且面板
  保持打开；取消、`Esc`、点击面板外均能关闭并丢弃草稿；
- 空时刻下只修改经纬度并应用，`state.has_civil_time` 保持 `false`、
  `state.time_text` 保持空，`state.latitude`/`longitude` 更新；
  面板打开时执行 `chart.set_kind` 会关闭面板并保留已提交值；此时
  `describe` 的 roles 动态包含 `text_field`、`radio_button` 与 `button`；
- 按“四柱应用”流程填写星盘时刻 2020-01-01T00:00:00（UTC）与四柱用时
  2025-08-01T12:00:00，应用后 `state.four_pillars_active` 为 `true`、
  `state.four_pillars` 为“乙巳 癸未 壬寅 丙午”、`state.rule_subtitle` 为
  “四柱 乙巳年 · 癸未月 · 壬寅日 · 丙午时”、`state.time_text` 为
  “2020-01-01 00:00:00”，确认两个时刻独立；四柱模式下注入 `]` 与
  `Left`，清空四柱用时后得到 `state.rule_subtitle` 为
  “显式 乙巳年 · 未月 · 午时”（快捷键锁生效）；清空后再次注入 `Left`，
  摘要变为“显式 乙巳年 · 未月 · 巳时”（快捷键恢复）；非法四柱日期
  `2025-02-30T12:00:00` 显示“四柱用时无效”并保持面板打开；十个文本字段
  的 Tab 顺序为 time/local_time/year_pillar/month_branch/hour_branch/
  latitude/longitude/flow_age/return_target/target_time；直接输入
  乙丑/卯/亥应用后 `state.rule_subtitle` 为“显式 乙丑年 · 卯月 · 亥时”，
  无效六十甲子、月支与时支显示对应错误并保持面板，填写四柱用时后直接
  输入被忽略；`input.local_time` 聚焦/预填也已核对；
  `input.year_pillar.next` 点击把空年柱草稿改为“乙丑”，
  `state.rule_subtitle` 仍保持“显式 甲子年 · 寅月 · 戌时”，证明步进
  只改草稿；四柱用时非空时六个步进按钮对象带 disabled 标志；
- 时刻字段滚轮步进的 LAP 验证：打开面板并在 `input.time`/
  `input.local_time` 写入 `2025-08-01T12:00:00` 后，向两个字段中心注入
  pointer scroll（`wheel=true`）：滚轮加一小时得到 `13:00:00`，Shift
  滚轮加一日得到次日 `13:00:00`，反向步进回到原位；步进后
  `state.input_focus` 分别为 `time`/`local_time`，而 `state.time_text`/
  `state.local_time_text` 尚未改变；随后应用得到
  `state.time_text=2025-08-01 12:00:00` 与
  `state.local_time_text=2025-08-01 13:00:00`。应用测试另覆盖字段为空
  且已有提交文本时以当前文本为起点；
- 干支选择器的 LAP 验证：点击 `input.year_pillar.pick` 后
  `state.input_picker` 为 `year_stem`，`input.picker.0..9` 名称为
  “甲”..“癸”；选择“乙”后为 `year_branch`，六个选项名称为
  “乙丑/乙卯/乙巳/乙未/乙酉/乙亥”；再选“乙丑”后
  `state.input_focus=year_pillar`；`input.month_branch.pick` 选“卯”，
  `input.hour_branch.pick` 选“亥”，应用后 `state.rule_subtitle` 为
  “显式 乙丑年 · 卯月 · 亥时”；四柱用时非空时选择按钮不打开菜单，
  Esc 与菜单外点击只关闭菜单且 `state.input_open` 仍为 `true`；
- 星曜点选提示的 LAP 验证：默认七政页（1620×880 窗口）向太阳圆点注入
  pointer press 后 `state.wheel_tip` 为
  “日 · 奴仆·卯 · 氐土 13.25° · 黄经 238.92°”；点击 (1200,800) 后
  `state.wheel_tip` 为空。提示只由真实指针点击写入，不新增 LAP 命令或
  输入对象；
- 西洋星曜点选提示的 LAP 验证：以 `--chart-kind western`、2025-08-01
  12:00 UTC、北京地点启动后，向太阳圆点注入 pointer press，
  `state.wheel_tip` 为“太阳 · 狮子 9°30′ · 6宫 · 顺 0.96°/日”；
  点击 (1200,800) 后为空；与七政共用同一状态、窗口坐标换算和提示浮层；
- 西洋星名标签提示的 LAP 验证：同一西洋本命盘点太阳星名标签
  (1027,507) 后 `state.wheel_tip` 为“太阳 · 狮子 9°30′ · 6宫 · 顺
  0.96°/日”，与点击太阳圆点相同，点月亮星名标签 (860,242) 为
  “月亮 · 天蝎 9°11′ · 8宫 · 顺 11.86°/日”；流年双轮页内圈月亮标签
  (854,269) 为“内圈 月亮 · 天蝎 9°11′ · 8宫 · 顺 11.86°/日”，外圈
  太阳标签 (1027,507) 为“外圈 流年 太阳 · 狮子 9°30′ · 6宫 · 顺
  0.96°/日”，内/外圈福点标签 (809,264)/(809,236) 为
  “内圈 福 · 天蝎 22°36′”与“外圈 流年 福 · 天蝎 22°36′”；
  标签矩形按绘制时半径、宽度与文本高度生成，标签与圆点之间的空白
  不命中，点击 (10,50) 清空；
- 西洋星座带与宫位环提示的 LAP 验证：同一西洋本命盘点击宫位环右侧
  (1077.3,458.1) 后 `state.wheel_tip` 为“宫位 · 夫妻 · 宫头 狮子
  22°17′ · 宫支 午 · 宫主 日 · 卦 离”，点击星座带 (1131.2,458.1) 为
  “星座 · 狮子 · 宫支 午 · 宫主 日 · 卦 离”；点击圆心得中心摘要，
  点击 (10,50) 为空；星座带 `0.83R–1.0R`、宫位环 `0.74R–0.83R`，
  星曜圆点仍先命中；
- 西洋上升/中天标记提示的 LAP 验证：同一西洋本命盘点击上升标签
  (685.0,458.1) 得“上升 · 水瓶 22°17′”，点击中天标签 (775.1,338.1)
  得“中天 · 射手 8°29′”，点击上升内缘圆点 (671.1,458.1) 得同一文本；
  点击 (10,50) 清空；标记半径 `0.36R/0.40R`，不命中中心区域；
- 西洋中心摘要提示的 LAP 验证：同一西洋本命盘点击中心 (810,458.1) 后
  `state.wheel_tip` 为“中心 · 本命盘 · Placidus · 上升 水瓶 22°17′ ·
  中天 射手 8°29′ · 福点 天蝎 22°36′”；点击 (1200,800) 清空；只命中
  `0.10R` 中心小圆，优先于经过中心的相位线；
- 比较盘上升/中天标记提示的 LAP 验证：同一比较盘点击第一盘上升标签
  (357.7,348.0) 得“第一盘 · 上升 · 天秤 29°00′”，点击第二盘上升标签
  (1113.7,348.0) 得“第二盘 · 上升 · 天秤 27°25′”；点击 (10,50) 清空；
  两列各用自己的轮盘中心/半径与本命角度；
- 比较盘中心摘要提示的 LAP 验证：同一比较盘点击第一盘中心
  (436.7,348.0) 后 `state.wheel_tip` 为“第一盘 · 中心 · 本命盘 ·
  Placidus · 上升 天秤 29°00′ · 中天 狮子 4°06′ · 福点 摩羯 25°03′”，
  点击第二盘中心 (1192.7,348.0) 为“第二盘 · 中心 · 本命盘 · Placidus ·
  上升 天秤 27°25′ · 中天 巨蟹 29°46′ · 福点 天蝎 13°52′”；点击
  (1200,800) 清空；两列中心各按自己的 `0.10R` 小圆命中；
- 西洋相位线提示的 LAP 验证：以 `--chart-kind western`、2025-08-01
  12:00 UTC、北京启动，点击 (893.459,405.874) 后 `state.wheel_tip` 为
  “相位 · 日月 刑相 89.7°/0.3°”，点击 (824.037,518.873) 为
  “相位 · 水海 拱相 126.7°/6.7°”；点击上升内缘圆点 (671.1,458.1) 仍为
  “上升 · 水瓶 22°17′”，点击 (10,50) 清空；相位线只在 `0.40R` 相位圆
  内命中，取最近线段；
- 比较盘相位线提示的 LAP 验证：以同一比较盘参数启动，点击第一盘
  (512.856,344.981) 得“第一盘 · 相位 · 土天 六合 59.3°/0.7°”，点击
  第二盘 (1254.231,333.757) 得“第二盘 · 相位 · 金木 刑相
  87.8°/2.2°”；点击 (10,50) 清空；两列各用自己的盘内相位线；
- 比较盘星曜点选提示的 LAP 验证：以 `--chart-kind comparison`、
  2025-08-01 04:00 UTC、北京第一盘与 2010-05-15 08:30 UTC、上海第二盘
  启动，分别向两列太阳圆点注入 pointer press，`state.wheel_tip` 为
  “第一盘 · 太阳 · 狮子 9°10′ · 10宫 · 顺 0.96°/日”与
  “第二盘 · 太阳 · 金牛 24°25′ · 7宫 · 顺 0.96°/日”；点击
  (1200,800) 后为空；复用同一状态与浮层，不新增 LAP 命令或输入对象；
- 比较盘双列环提示的 LAP 验证：同一比较盘点击左列星座带
  (639.55,348.0) 后 `state.wheel_tip` 为“第一盘 · 星座 · 白羊 ·
  宫支 戌 · 宫主 火 · 卦 乾”，点击右列宫位环 (1361.53,348.0) 为
  “第二盘 · 宫位 · 奴仆 · 宫头 白羊 1°48′ · 宫支 戌 · 宫主 火 ·
  卦 乾”；点击 (10,50) 为空；左列中心 (436.7,348.0) 在 ADR-0150 后由
  中心摘要命中，返回“第一盘 · 中心 · …”而不再被相位线命中；两列各用
  自己的中心/半径与本命视图，星曜圆点仍先命中；
- 比较盘双列星名标签提示的 LAP 验证：同一比较盘点击第一盘太阳标签
  (412,210) 得“第一盘 · 太阳 · 狮子 9°10′ · 10宫 · 顺 0.96°/日”，
  与点击第一盘太阳圆点 (409.18,194.72) 相同；点击第二盘月亮标签
  (1295,251) 得“第二盘 · 月亮 · 双子 10°52′ · 8宫 · 顺 13.68°/日”；
  第一盘福点标签 (427,488) 得“第一盘 · 福 · 摩羯 25°03′”，第二盘
  福点标签 (1058,388) 得“第二盘 · 福 · 天蝎 13°52′”；点击 (10,50)
  清空；标签矩形按各列实际落位与列前缀生成；
- 七政星格外环标签提示的 LAP 验证：默认七政页的 `state.star_patterns`
  为 34 个命中，点击“日月并明”标签（约 (1002.97,246.45)）后
  `state.wheel_tip` 为“星格 · 吉 · 日月并明 · 日、月同宫，昼生”；
  点击 (10,50) 后为空；命中只在神煞环外缘至流年神煞环内缘之间的星格
  环带，不命中星曜圆点或神煞，不新增 LAP 命令或输入对象；
- 七政神煞环标签提示的 LAP 验证：默认七政页的神煞环标签按绘制时的
  字体度量生成命中矩形（本轮实测 119 个矩形两两不重叠）；点击“禄勋”
  标签中心 (808,196) 后 `state.wheel_tip` 为
  “神煞 · 寅 · 禄勋 · 年干表”，点击“岁驾”标签中心 (597,305) 为
  “神煞 · 子 · 岁驾 · 年支表”，点击空亡标签 (631,606) 为“空亡 · 戌”，
  点击孤虚标签 (1024,337) 为“孤虚 · 辰”；点击 (10,50) 后为空；
  复用同一状态与浮层，不新增 LAP 命令或输入对象；
- 七政流年神煞环标签提示的 LAP 验证：默认七政页打开时间/地点面板、
  填写流年虚岁 15 并应用后，流年神煞环共 44 个命中矩形；点击
  “太岁”(843,154) 后 `state.wheel_tip` 为
  “流年神煞 · 寅 · 太岁 · 年支表”，点击“太阳”(976,202) 为
  “流年神煞 · 卯 · 太阳 · 年支表”，点击“禄勋”(1111,403) 为
  “流年神煞 · 巳 · 禄勋 · 年干表”，点击“吊客”(574,264) 为
  “流年神煞 · 子 · 吊客 · 年支表”；点击 (10,50) 后为空；与出生神煞环
  共用命中矩形列表、状态与浮层；
- 七政大限起岁环标签提示的 LAP 验证：默认七政页点击相貌起岁标签
  (661.46,735.02) 后 `state.wheel_tip` 为“大限 · 相貌 · 15–25 岁 ·
  2039–2048 年”，点击夫妻标签 (807.14,143.93) 为“大限 · 夫妻 · 66–77 岁 ·
  2090–2100 年”，点击命宫标签 (812.91,772.34) 为“大限 · 命宫 · 1–15 岁 ·
  2025–2038 年”；点击 (10,50) 为空
  （圆心现由中心摘要提示命中，见 ADR-0134）；只命中十二个起岁标签
  中心约 8 窗口像素内，起岁标签提示不命中大限整段、年格或其他环层
  （年格另有行限提示，见下）；
- 七政大限年格行限提示的 LAP 验证：默认七政页点击年格
  (727.0,770.2) 后 `state.wheel_tip` 为“行限 · 相貌 · 15 岁 · 2039 年 ·
  戊寅 · 小限 午 · 飞限 酉 · 毕月 6.78°–毕月 3.82°”；点击 (10,50) 清空；
  相貌起岁标签
  (661.46,735.02) 仍优先返回“大限 · 相貌 · 15–25 岁 · 2039–2048 年”；
  行限按年格
  起止虚岁映射环角后换算宿度，点击环外为空；
- 七政二十八宿带提示的 LAP 验证：默认七政页点击角宿带
  (930.15,388.48) 后 `state.wheel_tip` 为“二十八宿 · 角 · 度主 木 ·
  宿界 203.76°–216.44°”；点击 (10,50) 为空（圆心由中心摘要提示
  命中，见 ADR-0134）；命中宿带
  `0.36R–0.45R` 内按黄经落入宿界，不命中宿带之外；
- 七政十二宫环标签提示的 LAP 验证：默认七政页点击宫支排子支
  (746.80,418.42) 后 `state.wheel_tip` 为“宫支 · 子 · 宫主 土 ·
  卦 坎”，点击星座排申支 (810.84,548.40) 为“星座 · 双子 · 宫支 申”，
  点击宫位排命宫 (810.98,564.02) 为“宫位 · 命宫 · 宫支 申 · 宫主 水”；
  点击 (10,50) 为空（圆心由中心摘要提示命中，见 ADR-0134）；命中宫环
  `0.17R–0.34R` 内按宫界扇区与
  标签半径三排区分，不命中环带之外；
- 七政星名标签提示的 LAP 验证：默认七政页点击日星名标签中心
  (917,281) 后 `state.wheel_tip` 为“日 · 奴仆·卯 · 氐土 13.25° ·
  黄经 238.92°”，点击月星名标签中心 (892,268) 为“月 · 奴仆·卯 ·
  房日 4.74° · 黄经 246.70° · 庙旺 喜”；点击 (10,50) 后为空；星名
  标签与对应星曜圆点返回同一文本，命中矩形按绘制时三层标签半径与
  实测宽度生成；
- 七政中心摘要提示的 LAP 验证：默认七政页点击中心 (810,458.1) 后
  `state.wheel_tip` 为“中心 · 命宫 申 · 身宫 卯 · 起限 15 岁 ·
  UT1 2025-11-21 00:00:00 · 农历乙巳年十月初二 · 当前 丙午年 ·
  2 岁 · 农历十一月十八 · 童限 未 · 小限 未 · 月限 午 · 飞限 申”，
  点击 (10,50) 清空；打开面板设流年虚岁 15 后点击中心为
  “中心 · 命宫 申 · 身宫 卯 · 起限 15 岁 · 小限 午 · 飞限 酉 · 大限 相貌 ·
  流年 戊寅 · 15 岁 · UT1 2025-11-21 00:00:00 · 农历乙巳年十月初二 ·
  当前 丙午年 · 2 岁 · 农历十一月十八 · 童限 未 · 小限 未 ·
  月限 午 · 飞限 申”，
  再次点击 (10,50) 清空；流年虚岁 5 时
  `state.flow_child_limit` 为“童限 戌”、`state.flow_small_limit` 为
  “小限 辰”、`state.flow_fly_limit` 为“飞限 子”，点击中心为
  “中心 · 命宫 申 · 身宫 卯 · 起限 15 岁 · 童限 戌 · 小限 辰 ·
  飞限 子 · 大限 命宫 · 流年 戊辰 · 5 岁 · UT1 2025-11-21 00:00:00 ·
  农历乙巳年十月初二 · 当前 丙午年 · 2 岁 · 农历十一月十八 ·
  童限 未 · 小限 未 · 月限 午 · 飞限 申”；所选流年虚岁等于当前虚岁
  时不重复追加当前块；只命中
  `0.14R` 中心小圆，不命中宫环或环外；
- 卦气昼夜的 LAP 验证：打开面板后点击 `input.day.night`，
  `state.input_day_birth` 为 `night` 而 `state.day_birth` 仍为 `day`；
  点击 `input.apply` 后 `state.day_birth` 为 `night`、`state.guaqi` 以
  “夜生”开头且为月宫；再点击 `input.day.day` 并应用后恢复“昼生”与
  日宫；
- 七政星格的 LAP 验证：默认七政页 `state.star_patterns` 为
  “土在木宫、地雌战室、孛犯太阳、日出扶桑、日月并明、日陷奴宫、
  月躔日宿、水乘火位、水火相刑、火孛共战、火罗犯日、火金交战、
  火金侍月、荧惑居垣、身坐两歧、金乘火位、金水从阳、金水相涵、
  命居奴仆、身入奴宫、禄守财宫、妻守财宫、田入奴宫、福陷奴宫、
  子入奴宫、官星升殿、福星居垣、妻星升殿、财星失躔、田星失躔、
  嗣星失垣、命临飞廉、命坐天雄、身坐刃乡”，
  `state.star_pattern_natures` 为
  “忌、忌、忌、未分、吉、忌、忌、忌、忌、忌、忌、忌、吉、吉、未分、忌、吉、吉、忌、忌、吉、吉、忌、忌、忌、吉、吉、吉、忌、忌、忌、忌、忌、忌”，
  `state.star_pattern_summary` 为
  “吉格：日月并明、火金侍月、荧惑居垣、金水从阳、金水相涵、禄守财宫\n　　　
  妻守财宫、官星升殿、福星居垣、妻星升殿\n
  忌格：土在木宫、地雌战室、孛犯太阳、日陷奴宫、月躔日宿、水乘火位\n　　　
  水火相刑、火孛共战、火罗犯日、火金交战、金乘火位、命居奴仆\n　　　
  身入奴宫、田入奴宫、福陷奴宫、子入奴宫、财星失躔、田星失躔\n　　　
  嗣星失垣、命临飞廉、命坐天雄、身坐刃乡\n未分：日出扶桑、身坐两歧”，
  与页面分组摘要一致，
  盘圈外环也显示这 34 个命中名并按
  吉/忌/未分着绿/红/正文色；第十二批的月相/夜生上下文规则在默认
  昼生示例盘上不命中；第十三批的出干入坤/戴天履地同样不命中默认示例盘；
  第十四批的寒月单行/苍龙入井同样不命中默认示例盘；
  第十五批中火金侍月命中默认示例盘（吉格），金莺宿柳/金计同垣不命中；
  第十六批的土孛混杂/山泽沉埋/金罗同克在默认示例盘上不命中；
  第十七批的刃临妻位/天狗临儿/福宫坐刃在默认示例盘上不命中；
  第十八批的地雌战室命中默认示例盘（忌格），刃雄守命/雄破禄宫不命中；
  第十九批的水涵蟾魄/炁孛朝斗/玉猿守昆在默认示例盘上不命中；
  第二十批的孤阳无辅/水火相射/祥云捧月在默认示例盘上不命中；
  第二十一批的日月失垣/日月失殿/日月联辉在默认示例盘上不命中；
  第二十二批的日月并明在默认示例盘上命中（吉格），众曜拱南/群星朝北
  在默认示例盘上不命中；
  第二十三批的金水从阳命中默认示例盘（吉格），木炁连枝/木计逢鱼
  在默认示例盘上不命中；
  第二十四批的太乙抱蟾/斗杓指禄在默认示例盘上不命中；
  第二十五批的五曜环阳/四余捧月/文武两班在默认示例盘上不命中；
  第二十六批的罗月交辉/阴阳俱晦在默认昼生示例盘上不命中；切换夜生后
  示例盘命中阴阳俱晦（罗月交辉不命中，日月并明不再命中）；
  第二十七批的命坐两歧不命中默认示例盘，身坐两歧命中（未分）；
  第二十八批的八杀朝天/金木同宫在默认示例盘上不命中；
  第二十九批的五星随月/五曜随阳在默认昼生示例盘上不命中；
  参数化第一组日月拱夹十二宫在默认昼生示例盘上不命中；
  参数化命入某宫在默认示例盘命中“命居奴仆”、身居某宫命中“身入奴宫”
  （均忌）；参数化财田官福妻嗣守/入在默认示例盘命中“禄守财宫”
  “妻守财宫”（吉）与“田入奴宫”“福陷奴宫”“子入奴宫”（忌）；
  参数化命临/身临神煞在默认示例盘命中“命临飞廉”“命坐天雄”
  “身坐刃乡”（均忌）；28 条名单与吉忌序列按新规则更新；
  参数化日月拱夹神煞在默认示例盘与四柱用时图均不命中，28 条/16 条
  名单与吉忌序列不变；
  参数化财田官福妻嗣失躔垣/星殿垣在默认示例盘命中“官星升殿”
  “福星居垣”“妻星升殿”（吉）与“财星失躔”“田星失躔”“嗣星失垣”
  （忌）、四柱用时图命中“财星升殿”“妻星升殿”（吉）与“财星失垣”
  “田星失垣”“福星失垣”“妻星失垣”“嗣星失垣”（忌）；34 条/23 条
  名单与吉忌序列按新规则更新；
  参数化第一组某星/某主变体在默认示例盘与四柱用时图均不命中，
  34 条/23 条名单不变，5 张七政截图保持上一轮字节；
  重拍默认、
  流年虚岁、四柱、盘种菜单与输入面板图，核对左栏神煞规则、盘圈神煞环
  （含十二长生、空亡/孤虚标签）、星格外环、分组摘要、卦气与说明
  无重叠；分组摘要超过两行时卦气与说明随行数下移；应用摘要的无命中
  文本尚未单独断言；99 表网格已由 ADR-0055
  改为盘圈神煞环，ADR-0056 又在环内加入十二长生与空亡/孤虚，ADR-0057
  将神煞环收窄并新增星格命中名外环；
- 西洋返照的 LAP 验证：盘种菜单有 `chart_menu.solar_return`/
  `chart_menu.lunar_return`；点击后 `state.chart_kind` 为
  `solar-return`/`lunar-return`、`state.chart_kind_label` 为“太阳返照”/
  “太阴返照”；目标留空时 `state.solar_return`/`state.lunar_return` 含
  本命、返照、目标、相差与“说明 目标留空，取下一返照”；在面板填写
  `input.return_target` 为 `2026-11-21T00:00:00` 并应用后，
  `state.return_target_text` 为该文本，`state.solar_return` 的目标为
  `UT1 2026-11-21 00:00:00` 且不再含“目标留空”；写入非法目标显示
  “返照目标时刻格式无效”并保持面板打开；清空并应用后恢复默认下一返照；
  真实快照核对太阳/太阴返照页与“返照”信息块；
- 西洋流年的 LAP 验证：盘种菜单有 `chart_menu.transit`；点击后
  `state.chart_kind` 为 `transit`、标签为“流年”；初始
  `state.transit` 含本命/流年 UT1 时间、流年上升/中天与“目标时刻留空，
  取星盘时刻”；在面板填写共享的 `input.target_time` 为
  `2026-08-01T04:00:00` 并应用后，`state.target_time_text` 为该文本，
  `state.transit` 的流年时间更新且不再含留空说明；写入非法时刻显示
  “目标时刻格式无效”并保持面板打开；清空并应用后恢复默认；真实快照核对
  内圈本命、外圈流年、三列本命/流年宫头表、流年上升/中天、双宫位十曜、
  跨盘/自身相位表与两套页脚；
- 流年/推运/太阳弧搜索的 LAP 验证：以默认参数启动时，七政与西洋本命页
  不存在 `topbar.transit_search`；流年页存在该按钮（名“流年搜索”），
  推运页与太阳弧页也存在同一 ID 的按钮（名“推运搜索”“太阳弧搜索”）。
  在流年页打开面板后，
  `transit_search.start`/`.end` 为文本字段，`transit_search.body.sun` 到
  `transit_search.body.pluto` 为十项单选，`.apply`/`.prev`/`.next`/
  `.close` 为按钮；填写
  `2025-08-01T00:00:00` 至 `2025-09-01T00:00:00` 并选太阳，搜索后
  `state.transit_search` 以“太阳 · 共 6 条 · 输入 UTC · 事件 UT1”开头
  并含 6 个“ UT1  流日→”行，`state.transit_search_page` 为 `1/1`；同
  区间改选月亮得到 90 条、8 页，点击 `next` 后页码为 `2/8`，点击
  `prev` 回到 `1/8`；起始时刻写入 `bad` 并点击 `apply` 后
  `state.transit_search_error` 以“起始时刻格式无效：”开头、面板保持打开
  且上一条结果与页码保留；切换到非搜索页时搜索按钮消失、面板关闭，
  切换到推运或太阳弧页时同一按钮保留但名称/模式切换；
- 推运搜索的 LAP 验证：以 `--chart-kind progression` 启动后
  `state.transit_search_mode` 为 `progression`，打开面板搜索太阳
  2025-08-01 至 2060-08-01 得到 5 条，`state.transit_search` 以
  “推运 太阳 · 共 5 条 · 输入 UTC · 事件 UT1”开头并含
  “ UT1  推日→”与年龄，页码为 `1/1`；面板与流年结果互不预填；
- 太阳弧搜索的 LAP 验证：以 `--chart-kind solar-arc` 启动后
  `state.transit_search_mode` 为 `solar_arc`，打开面板搜索太阳
  2025-08-01T04:00:00 至 2060-08-01T04:00:00 得到 5 条，`state.transit_search`
  以“太阳弧 太阳 · 共 5 条 · 输入 UTC · 事件 UT1”开头并含
  “ UT1  弧日→”与“弧 …°”，页码为 `1/1`；太阳弧搜索面板与流年/推运
  结果互不预填；
- 西洋推运的 LAP 验证：盘种菜单有 `chart_menu.progression`；点击后
  `state.chart_kind` 为 `progression`、标签为“推运”；初始
  `state.progression` 含年龄 0 与“目标时刻留空，取星盘时刻”；在面板
  填写共享的 `input.target_time` 为 30 年后并应用后，
  `state.progression` 含本命/目标/推运 UT1 与约 30 岁年龄；写入非法
  时刻显示“目标时刻格式无效”并保持面板打开；写入早于本命的目标
  `2020-01-01T00:00:00` 后 `state.progression` 含目标 UT1 2020-01-01、
  推运 UT1 2025-07-26 与“-5.583 年（逆向）”；清空并应用恢复默认；
  真实快照核对顺向/逆向推运双轮盘（内圈本命/外圈推运、自身与跨盘相位）
  与推运信息行；
- 西洋太阳弧的 LAP 验证：以 `--chart-kind solar-arc` 启动后
  `state.chart_kind` 为 `solar-arc`、标签为“太阳弧角”；初始
  `state.solar_arc` 含本命/目标/推进 UT1、年龄 0、太阳弧 0.000° 与
  “目标时刻留空，取星盘时刻”；菜单十项含 `chart_menu.solar_arc`（第 9
  项）；在面板填写共享的 `input.target_time` 为 2055-08-01T04:00:00 并
  应用后，`state.solar_arc` 含目标 UT1 2055-08-01、推进 UT1 2025-08、
  年龄约 30 与太阳弧约 28.84°；写入非法时刻显示“目标时刻格式无效”并
  保持面板；写入早于本命的目标后 `state.solar_arc` 为空且页面显示不可用；
  清空并应用恢复默认；真实快照核对十项菜单、双轮太阳弧页与太阳弧信息行；
- 西洋组合盘的 LAP 验证：以 `--chart-kind western` 启动并在启动参数中
  提供 `--partner-utc`/`--partner-latitude`/`--partner-longitude`；点开
  盘种菜单确认含 `chart_menu.composite`（第 7 项）与十项菜单，点击后
  `state.chart_kind` 为 `composite`、标签为“组合盘”；`state.composite`
  含第一盘/第二盘 UT1、地点一/地点二与“说明 中点合成 · 不合成速度”；
  打开面板修改第一盘时刻与经度并应用后组合盘保持选中，第一盘时间/地点
  更新、第二盘不变；真实快照核对组合盘单轮页、组合信息块与速度“—”；
- 西洋关系盘的 LAP 验证：以 `--chart-kind western` 启动并在参数中提供
  第二盘 UTC 与上海经纬度；十项菜单含 `chart_menu.relationship`（第 8 项）、
  `chart_menu.solar_arc`（第 9 项）与 `chart_menu.comparison`（第 10 项），
  点击后 `state.chart_kind` 为 `relationship`、标签为“关系盘”；
  `state.relationship` 含第一盘/第二盘 UT1、地点一/地点二与“说明 跨盘
  相位与互落宫位”；打开第二盘面板修改第二盘时刻并应用后
  `state.relationship`/`state.composite` 同时更新；清空第二盘时刻并应用后
  关系盘第二盘时间跟随第一盘；`state.relationship_partner_ascendant`/
  `midheaven` 非空，`state.relationship_partner_houses` 恰有 12 段、以
  “1宫 ”开头并含“12宫 ”；真实快照核对双轮关系页、左上“一/二”上升/
  中天、三列两盘宫头表、圆盘上浅灰第一盘与细蓝第二盘两套宫头线（蓝线
  对应第二盘数值且说明含灰/蓝线图例）、关系十曜互落宫位表、跨盘相位表
  与关系信息块；
- 关系盘相位筛选的 LAP 验证：点击 `topbar.relationship_filter` 后
  `state.relationship_filter_open` 为 `true`，`relationship_filter.aspect.*`、
  `relationship_filter.body.*`、`relationship_filter.apply` 与 `.close`
  可见；选择 `relationship_filter.aspect.hard` 并应用后
  `state.relationship_filter_label` 为“合冲刑”，
  `state.relationship_aspects` 只含合相/冲相/刑相且条数等于
  `state.relationship_aspect_count`；再选 `relationship_filter.body.sun`
  并应用后只保留任一侧为日的相位；第二盘时刻改为 2011-06-01 后筛选
  标签与筛选结果保留；清除筛选后标签为空且条数恢复；真实快照核对
  “相位筛选”按钮、面板、筛选后标题与圆盘连线，以及打开面板时的预填；
  硬筛选应用由真实指针注入（`input.inject` 的 `pointer` press）触发，
  星体筛选应用由真实键盘 `Return` 触发，验证主程序指针/键盘回调；
- 西洋比较盘的 LAP 验证：以 `--chart-kind western` 启动，第二盘参数
  提供上海 UTC 与经纬度，打开十项菜单点击 `chart_menu.comparison` 后
  `state.chart_kind` 为 `comparison`、标签为“比较盘”；`state.comparison`
  含两盘时间、地点、上升/中天/宫制四行摘要；在第二盘面板改
  2011-06-01T00:00:00 后状态第二盘时间更新，清空后跟随第一盘；真实快照
  核对左右独立轮盘、各自十曜表、右半栏盘内相位文本表与两盘页脚；
- 比较盘盘内相位表的 LAP 验证：同一比较盘参数下
  `state.comparison_aspects` 以“第一盘：日月 刑相 86.1°/3.9°”开头，
  含“ | 第二盘：日火 刑相 84.3°/5.7°”，以“天冥 刑相 84.5°/5.5°”
  结尾；第一盘 22 条、第二盘 16 条，共 36 个“ · ”分隔；真实快照核对
  两列右半栏“盘内相位（22）”/“盘内相位（16）”表与左半栏十曜表并排；
- 第二盘输入面板的 LAP 验证：以 `--chart-kind composite` 且不提供第二盘
  启动参数时初始 `state.composite` 的第二盘等于第一盘；点击
  `topbar.partner` 后 `state.partner_open` 为 `true`，三个字段初始为空；
  `partner_input.time`/`.latitude`/`.longitude` 聚焦与 Tab 循环可用，写入
  民用时与坐标后 `partner_input.apply` 关闭面板并更新
  `state.partner_time_text`/`state.partner_latitude`/
  `state.partner_longitude` 与 `state.composite`/`state.relationship`/
  `state.comparison`；修改第一盘时显式第二盘
  保持不变；清空三个字段并应用后恢复沿用第一盘，之后修改第一盘时第二盘
  跟随；非法时刻/纬度显示“第二盘时刻格式无效”/“第二盘纬度超出范围”并
  保持面板；`Esc` 取消不改写状态；以 `--partner-jd-*` 启动时打开面板
  `state.partner_time_jd_override` 为 `true`、时刻字段为空，留空应用保持
  原 JD，写入民用时覆盖之；真实快照核对第二盘面板、字段与顶部“第二盘”
  按钮；
- 组合盘参考地点宫头法的 LAP 验证：以 `--chart-kind composite` 且第二盘
  提供上海时刻/坐标启动；初始 `state.composite_house_method` 为
  `midpoint`、参考地点纬度/经度为空；点击 `topbar.composite_reference`
  后 `state.composite_panel_open` 为 `true`，两个方法选项、两个文本框与
  应用/取消对象存在，初始 `state.composite_input_method` 为 `midpoint`；
  选择 `composite_input.method.reference_place` 后直接应用显示“参考地点
  宫头法需要填写参考地点纬度与经度”并保持面板；写入 `22.3193`/`114.1694`
  并应用后面板关闭、`state.composite_house_method` 为 `reference_place`、
  `state.composite_reference_latitude`/`state.composite_reference_longitude`
  为 `22.3193`/`114.1694`、`state.composite` 含“说明 参考地点
  22.32°,114.17°”；修改第一盘时刻后仍保持参考地点法；重开面板预填；
  写入 `90` 并应用显示“参考地点纬度超出范围”且保持面板与已提交值；
  `Esc` 取消不提交草稿；第二盘面板打开时替换参考地点面板；切回
  `composite_input.method.midpoint` 并应用后 `state.composite` 恢复“说明
  中点合成 · 不合成速度”；清空两个参考地点字段并应用中点法后已提交参考
  地点为空；真实快照核对参考地点面板与组合盘参考地点页；
- 第二盘 JD 覆盖清除的 LAP 验证：以 `--partner-jd-tdb 2457800.5
  --partner-jd-ut1 2457800.5` 与第二盘上海经纬度启动，初始
  `state.composite` 第二盘 UT1 为 `2017-02-16 00:00:00`；打开第二盘面板
  后 `state.partner_time_jd_override` 为 `true`，时刻字段为空，存在
  `partner_input.clear_jd`（名称“沿用第一盘时刻”）；点击后面板保持打开、
  `state.partner_time_jd_override` 变为 `false`、按钮消失、时刻字段为空、
  `state.partner_time_text` 为空，组合盘与关系盘第二盘 UT1 变为第一盘的
  `2025-08-01 04:00:00`，`state.partner_latitude`/
  `state.partner_longitude` 仍为 `31.2304`/`121.4737`；再点“应用”仍跟随
  第一盘；重开面板不再有清除按钮；填写民用时 `2010-05-15T08:30:00` 后
  正常覆盖，清空并应用恢复跟随第一盘；真实快照核对带第三按钮的 JD 覆盖
  面板；
- 组合盘参考地点预设的 LAP 验证：以第一盘北京（39.9042/116.4074）、
  第二盘上海（31.2304/121.4737）启动组合盘；打开组合盘宫头面板后存在
  `composite_input.preset.first`（名称“取第一盘地点”）与
  `.preset.second`（“取第二盘地点”）；点击第一预设后
  `state.composite_input_method` 变为 `reference_place`，字段值为
  `39.9042`/`116.4074`，`state.composite_house_method` 仍为 `midpoint`；
  点击应用中点法提交后说明为“参考地点 39.90°,116.41°”；重开面板点击
  第二预设后字段为 `31.2304`/`121.4737`，应用后说明为
  “参考地点 31.23°,121.47°”；在第二盘面板把经度改为 `120.0000` 并
  应用后重开组合盘宫头面板，点击第二预设得到 `31.2304`/`120.0000`，
  应用后说明为“参考地点 31.23°,120.00°”；真实快照核对带预设按钮的面板
  与预填值；
- 当前虚岁按钮的 LAP 验证：默认七政页启动时 `state.current_date` 为运行
  日期的 `YYYY-MM-DD`，`state.current_lunar` 以“农历”开头并含“年”
  “月”，`state.current_year_pillar` 为两个汉字、
  `state.current_lunar_month_day` 为 `state.current_lunar` 的后缀，
  `state.current_age` 为当前虚岁、`state.current_limits` 含
  “小限 ”与“月限 ”；默认盘（无民用时刻）打开面板点击
  `input.flow_now` 后 `state.input_error` 为“星盘时刻没有民用日期，无法
  填入当前虚岁”，`input.flow_age` 仍为空且焦点不在该字段；输入并应用
  2000-01-01T12:00:00 后重开面板再点该按钮，`input.flow_age` 为当前
  本地年份 − 2000 + 1，`state.current_age` 为同一虚岁、
  `state.current_limits` 含“小限 ”与“月限 ”，`state.input_focus` 为
  `flow_age`，而
  `state.flow_age` 仍为空；再点 `input.apply` 后 `state.flow_age` 与草稿
  一致，流年年柱、大限宫、小限与月限非空，`state.flow_month_limit`
  以“月限 ”开头且取值为十二宫支之一，`state.current_date` 与
  `state.current_lunar` 保持不变，`state.current_year_pillar` 与
  `state.current_lunar_month_day` 也保持不变，
  `state.current_age`/`state.current_limits` 与当前出生年份对应；
- 流年虚岁的 LAP 验证：`input.flow_age` 存在，十个文本字段的 Tab 顺序为
  time/local_time/year_pillar/month_branch/hour_branch/latitude/longitude/flow_age/return_target/target_time；写入 15 并应用后
  `state.flow_age` 为 `15`、`state.flow_year` 为 `戊寅`、
  `state.flow_limit_house` 为 `相貌`、`state.flow_small_limit` 为
  `小限 午`、`state.flow_fly_limit` 为 `飞限 酉`、
  `state.flow_child_limit` 为空、`state.flow_month_limit` 为空、
  `state.flow_shensha` 以“吊客 子 · 病符 丑 · 太岁 寅”
  开头并以“天德 亥”结尾、`state.flow_after_shensha` 为
  “丑 红鸾 · 寅 披头 · 辰 天哭 · 未 天喜 · 申 血刃、浮沉、解神”、
  `state.flow_extra_shensha` 为
  “子 灾杀 · 丑 寡宿、天杀 · 寅 地杀 · 卯 咸池 · 辰 豹尾 ·
  巳 孤辰、三刑、六害、亡神 · 午 将星 · 未 黄幡、板鞍 ·
  申 地解、驿马 · 酉 的杀 · 戌 大杀、华盖 · 亥 劫杀”、
  `state.flow_aux_shensha` 为
  “子 游奕 · 丑 天乙 · 巳 禄勋 · 午 天厨、羊刃、擎天”、
  面板关闭，重新
  打开时预填 15；写入 101 显示“流年虚岁须在 1 至 100 之间”，写入 0 显示
  “流年虚岁无效：请输入正整数”，两者均保持面板打开且不改变已应用值；
  清空并应用后 `state.flow_age`/`state.flow_year`/
  `state.flow_limit_house`/`state.flow_child_limit`/`state.flow_small_limit`/
  `state.flow_month_limit`/`state.flow_fly_limit`/`state.flow_shensha`/
  `state.flow_after_shensha`/`state.flow_extra_shensha`/`state.flow_aux_shensha`
  为空；再次应用 15 后注入
  `Right` 改变时支，`state.flow_age` 被清空且规则摘要更新；真实快照核对
  相貌段蓝色大限高亮、[15,16) 粉色年格高亮、圆心五行
  （“起限 15 岁 · 小限 午”与“大限 相貌”与“流年 戊寅 · 15 岁”），
  以及 71 岁跨 0°、100 岁大限财帛与半岁年格；
- LAP 的输入流程与普通过程共用同一窗口输入/提交路径；连续抓帧读取
  到动作后的帧（`frame_generation` 递增）；
- 普通 `--snapshot` 模式在未启用 `--agency` 时仍正常保存 PNG；
- 当前默认测试 18/18、开启应用 19/19；严格警告构建为零警告。
