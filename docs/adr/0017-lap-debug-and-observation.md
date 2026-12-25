# ADR-0017：应用接入 LAP 调试与观察接口

- 状态：已接受（2026-12-25）；已实现
- 范围：`app/src/main.cpp`、`app/src/lap_frame.*`、`app/src/lap_input.*`、
  应用构建依赖与调试文档
- 承接：[ADR-0004](0004-optional-app-libliui.md)、
  [ADR-0016](0016-western-astrology-and-chart-menu.md)

## 背景

下一步要在单页中加入时间/地点输入，并验证真实的指针点击、文本编辑焦点、
菜单展开和视图重建。只用 `--snapshot` 只能看到第一帧；只用无头 Xun/视图
测试无法覆盖窗口事件路径。libliui 已提供 Agency Protocol（LAP）：
`World` 语义快照、`act`/`command`、`input.inject` 和 `render.snapshot`，
并有本地 `scripts/lap` 客户端和 `--agency SOCKET` 约定。

用户要求优先接入 LAP，以便后续输入面板的调试与端到端测试。

## 决定

1. 只有在应用参数含 `--agency SOCKET` 时创建 LAP host、Unix socket、
   World、CanvasAgency、定时 host tick 和渲染提供器；正常启动不创建这些
   对象，也不启动额外线程。
2. 使用 libliui 的 `agency_host`、`CanvasAgency` 与公开 `render.snapshot`
   提供器约定；语义对象（按钮、菜单项、状态）通过 CanvasAgency 发布，
   渲染帧通过缓存 BGRA8 + inline/artifact 返回。应用不做 PNG 编码，
   LAP 客户端负责把 BGRA8 转成 PNG。
3. grant 提供 `observe`、`act`、`input`、`command`、`render`；暂不提供
   AT-SPI 投影或 `time` 能力。
4. 初始投影盘种菜单按钮、展开的菜单项，以及盘种/菜单开关状态；
   注册 `chart.set_kind` 命令。语义 `click` 由对象当前 bounds 合成左键
   `press` 并调用与真实指针相同的 `handle_shell_pointer`；
   `chart.set_kind` 与菜单选择共用 `select_chart_kind` 状态转换。
5. `input.inject` 的 pointer、key、text、ime、touch 通过公开窗口注入接口
   进入真实回调链；不建立第二条输入旁路。
6. 应用状态仍由 `ShellState`、`ChartRequest`、视图模型与星历计算持有；
   World 只是可观察投影，不是第二业务状态或第二真源。
7. LAP 所需的 libliui agency 库、`nlohmann_json` 与 `xkbcommon` 只属于
   app-only 链接；领域库与默认构建不依赖它们。
8. 后续输入面板完成后，在同一 World 中补充文本字段、按钮、命令与状态，
   并用 `scripts/lap` 的真实输入注入验收；不在这里预造尚未实现的字段。

## 备选方案

- 只用 `--snapshot`：无法覆盖菜单、焦点、编辑和动作后的帧变化；
- 只用无头应用测试：无法覆盖 Wayland 窗口事件和真实输入仲裁；
- 自行写一个调试 socket/JSON 协议：违反 libliui 已有 LAP 的唯一协议边界；
- 在应用层引入另一套保留型控件或第二 World：会与单页 Canvas 界面和现有
  状态机重复，当前不必要。

## 后果

- 开发时可以用 `scripts/lap` 观察语义对象、执行动作/命令、注入真实输入并
  截取 PNG；测试输入面板时不再依赖合成器提供的虚拟键盘/截图协议；
- 构建应用时多出三个 libliui 共享库与两个 app-only 依赖；默认领域构建、
  测试与正常运行路径不变；
- LAP 是实验性接口；World 节点必须与界面状态保持同步，动作/命令后需要
  等待下一帧再观察；
- 初始 LAP 只覆盖盘种菜单和 `chart.set_kind`；时间/地点输入相关的对象、
  命令与端到端测试随后续里程碑增加。

## 验证

- `scripts/lap probe` 成功完成握手、`describe`、`observe.snapshot` 和
  `render.snapshot`（2430×1320）；
- `act` 点击盘种按钮打开菜单，再点击 `chart_menu.western` 切到西洋盘；
- `command chart.set_kind` 切回七政四余；
- `input.inject` 的 pointer 按下打开菜单，key `Escape` 关闭菜单；
- 未传 `--agency` 的普通 `--snapshot` 仍正常；
- 该里程碑完成时 CTest 18/18 通过，严格警告构建零警告。

## 参考

- [libliui](https://github.com/wrz1911/libliui) 的
  `docs/AGENCY-PROTOCOL.md`、`examples/lap-starter/` 与公开 agency/canvas
  头文件；只使用公开 API，未复制示例实现；
- 本仓库 [LAP.md](../LAP.md)、[APP.md](../APP.md) 与
  `app/src/lap_frame.*`、`app/src/lap_input.*`。
