# 应用 LAP 调试与观察接口

应用在启动时传入 `--agency SOCKET` 会创建一个
[libliui Agency Protocol（LAP）](https://github.com/wrz1911/libliui)
host 与 Unix socket。LAP 是开发/验收接口：不传 `--agency` 时应用不创建
host、World、定时 tick 或额外线程，正常界面与领域计算不受影响。

接入决定见 [ADR-0017](adr/0017-lap-debug-and-observation.md)。

## 构建依赖

启用 `QIZHENG_BUILD_APP` 后额外需要：

- libliui 的 `liblibliui_agency.so`、`liblibliui_agency_host.so`、
  `liblibliui_canvas_agency.so`；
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
| `qizheng:object:topbar.time_location` | button | `click` | 顶部“时间/地点”按钮；打开/收起输入面板 |
| `qizheng:object:chart_menu.qizheng` | menu_item | `click` | 菜单展开时才存在；切到七政四余，当前项带 checked |
| `qizheng:object:chart_menu.western` | menu_item | `click` | 菜单展开时才存在；切到西洋占星，当前项带 checked |
| `qizheng:object:input.time` | text_field | `click` | 面板打开时才存在；时刻文本，点击聚焦 |
| `qizheng:object:input.latitude` | text_field | `click` | 面板打开时才存在；纬度文本 |
| `qizheng:object:input.longitude` | text_field | `click` | 面板打开时才存在；经度文本 |
| `qizheng:object:input.basis.utc` | radio_button | `click` | 面板打开时才存在；时刻基准 UTC |
| `qizheng:object:input.basis.ut1` | radio_button | `click` | 面板打开时才存在；时刻基准 UT1 |
| `qizheng:object:input.house.placidus` | radio_button | `click` | 面板打开时才存在；西洋宫制 Placidus |
| `qizheng:object:input.house.whole_sign` | radio_button | `click` | 面板打开时才存在；西洋宫制整宫制 |
| `qizheng:object:input.apply` | button | `click` | 面板打开时才存在；提交草稿并重建两盘 |
| `qizheng:object:input.close` | button | `click` | 面板打开时才存在；取消并关闭面板 |

状态节点：

| 节点 | 含义 |
|---|---|
| `state.chart_kind` | `qizheng` 或 `western` |
| `state.chart_kind_label` | 当前盘种中文名 |
| `state.menu_open` | 盘种菜单是否展开 |
| `state.input_open` | 时间/地点面板是否展开 |
| `state.input_error` | 提交校验/换算错误；空字符串表示无错误 |
| `state.input_focus` | 文本框焦点：`none`、`time`、`latitude`、`longitude` |
| `state.input_time_basis` | 面板当前选中的 UTC/UT1（草稿选择） |
| `state.input_house_system` | 面板当前选中的宫制（草稿选择） |
| `state.has_civil_time` | 当前已提交输入是否带民用时文本 |
| `state.time_text` | 已提交民用时文本（`YYYY-MM-DD HH:MM:SS`） |
| `state.time_basis` | 已提交时间基准：`utc`/`ut1` |
| `state.latitude` | 已提交纬度（四位小数） |
| `state.longitude` | 已提交经度（四位小数） |
| `state.house_system` | 已提交宫制：`placidus`/`whole_sign` |

`input.*` 只在面板打开时投影。`state.input_time_basis` 与
`state.input_house_system` 反映面板选择，即使已取消也可能保留上次草稿
值；已提交值以 `state.time_basis` 与 `state.house_system` 为准。
`state.time_text` 使用应用的民用时格式（秒与日期之间是空格；解析同时
接受 `T` 分隔）。空的文本字段表示保持当前 TDB/UT1，不一定表示没有
已提交的民用时间。

`<prefix>:canvas` 及其 `state` 子节点由 CanvasAgency 提供窗口尺寸、
缩放和变换信息。状态节点使用零尺寸 bounds；它们用于观察，不是点击目标。
LAP 客户端应使用 `observe.snapshot` 得到的 bounds，而不是假设固定坐标。

应用在当前帧绘制后更新 World；执行 `act`/`command` 后请重新
`observe.snapshot` 或 `render.snapshot`，不要只依赖动作返回时的旧节点。

## 命令

当前提供：

```json
{
  "name": "chart.set_kind",
  "args": {"kind": "qizheng"}
}
```

`kind` 接受 `qizheng`、`western`，也接受中文盘种名。命令会关闭盘种菜单并
收起已打开的时间/地点面板，然后切换当前盘种；结果返回
`{"kind":"qizheng"}` 或 `{"kind":"western"}`。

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
会调用与真实“应用”按钮相同的提交函数并重建两盘：

```sh
../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock act \
  --params '{"node":"qizheng:object:topbar.time_location","action":"click","args":{}}'

../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock act \
  --params '{"node":"qizheng:object:input.time","action":"click","args":{}}'

../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock act \
  --params '{"node":"qizheng:object:input.house.whole_sign","action":"click","args":{}}'

../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock act \
  --params '{"node":"qizheng:object:input.apply","action":"click","args":{}}'
```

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

# 聚焦时刻字段后：Ctrl+A 全选，再写入新的 UTC 时刻
../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock input.inject \
  --params '{"event":{"type":"key","phase":"press","key":"a","mods":2}}'

../libliui/scripts/lap call --socket /tmp/qizheng-lap.sock input.inject \
  --params '{"event":{"type":"text","text":"2025-08-01T12:00:00"}}'
```

上例坐标是当前默认布局下按钮中心；实际测试应先从 `observe.snapshot` 或
语义对象读取 bounds。键盘 `mods` 使用 shift=1、ctrl=2、alt=4、super=8。
`text`/`ime` 事件只有在有焦点文本字段时才会写入；字段点击、焦点和值
由 `input.*` 与 `state.input_focus` 观察。`Tab`、`Shift+Tab`、回车与
`Esc` 同样通过 `key` 事件进入面板的键盘路径。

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
  语义投影；没有第二套业务状态或领域计算；
- 语义 `click` 与真实指针共用 `handle_shell_pointer`，命令
  `chart.set_kind` 与菜单选择共用 `select_chart_kind`；输入面板的字段
  点击、基准/宫制选择、应用/取消与真实指针共用同一状态机，
  `input.inject` 与 LAP 语义动作最终都进入窗口的公开输入/文本回调；
- 窗口关闭或应用正常退出时，应用先停止 host tick 线程，再销毁
  CanvasAgency、World host 与帧提供器；`lap stop` 以 SIGTERM 终止常驻
  进程，socket 由系统清理/下次 `lap run` 处理。

当前投影盘种菜单、时间/地点输入面板、提交后的共享输入状态与盘种状态；
没有为输入面板增加独立命令，文本字段的写入通过 `input.inject` 完成。
没有 `time` 能力、AT-SPI 投影或独立视觉旁路；LAP 看到的是应用当前
已绘制帧之后的语义状态。

## 已执行验证

2026-12-25 在本机 Wayland 会话中执行：

- `lap probe` 成功完成握手、`describe`、`observe.snapshot` 和
  `render.snapshot`，捕获 `2430×1320` 窗口帧；
- `act` 点击 `topbar.chart_kind` 后菜单展开，状态节点变为
  `state.menu_open=true`，并出现两个菜单项对象；
- `act` 点击 `chart_menu.western` 后盘种变为 `western`、菜单关闭；
- `command chart.set_kind` 切回七政四余，命令结果返回新盘种；
- `input.inject` 的 pointer 按下打开菜单，随后 key `Escape` 关闭菜单；
- `act` 打开 `topbar.time_location` 后面板展开，`input.time`/`latitude`/
  `longitude`、UTC/UT1、宫制、应用/取消对象与 `state.input_*` 节点出现；
- 通过 `act` 聚焦字段并用 `input.inject` 写入
  `2025-08-01T12:00:00`、`39.9042`、`116.4074`，切换整宫制后点击
  `input.apply`，面板关闭且 `state.time_text`、`state.latitude`、
  `state.longitude`、`state.house_system` 更新；两盘用新输入重建，
  切到西洋盘可见页头经纬度与页脚时间变化；
- 输入非法纬度 `90` 并应用时，`state.input_error` 显示中文错误且面板
  保持打开；取消、`Esc`、点击面板外均能关闭并丢弃草稿；
- 空时刻下只修改经纬度并应用，`state.has_civil_time` 保持 `false`、
  `state.time_text` 保持空，`state.latitude`/`longitude` 更新；
  面板打开时执行 `chart.set_kind` 会关闭面板并保留已提交值；此时
  `describe` 的 roles 动态包含 `text_field`、`radio_button` 与 `button`；
- LAP 的输入流程与普通过程共用同一窗口输入/提交路径；连续抓帧读取
  到动作后的帧（`frame_generation` 递增）；
- 普通 `--snapshot` 模式在未启用 `--agency` 时仍正常保存 PNG；
- 该里程碑完成时 CTest 为 18/18，严格警告构建为零警告。
