# ADR-0561：上游 libliui 大改（LAP 0.3、SOVERSION 3 与日志库独立）适配

- 状态：已接受（2027-01-02）
- 实现状态（2027-01-02）：快进同步 `tyme4cpp`（`d4832e5` → `a453289`）与 `qizheng`（`1d046f7` → `e63d563`，均为远端 README Gitee 镜像说明提交）；清理并用 `clang`/`clang++` Release 重新构建 `libliui/build` 的 `libliui_core`、`libliui_ui`、`libliui_agency`、`libliui_agency_host`、`libliui_canvas_agency`（自动连同依赖 `libliui_log`、`libliui_agency_atspi`）；`app/CMakeLists.txt` 增导 `libliui::log` 并由 `libliui::core` 传播；`app/src/main.cpp` 的 `lap_command_result` 补第 5 参 `out_error_message`；同步 `LAP.md`、`APP.md`、`README.md`、`AGENTS.md`。
- 范围：应用构建与 LAP 接入适配；不改领域算法、排盘结果、页面布局或视觉。
- 关联：承接 [ADR-0004](0004-optional-app-libliui.md) 的应用外部依赖边界；用户指令“上游已经大改，看看改了什么，适配继续完成未完成的”。

## 背景与上游变化核查（2027-01-02 实地核对）

距离上次里程碑（2026-12-31 的 ADR-0560，`1d046f7`）约两天半后检查三个仓库，发现：

1. **`tyme4cpp`**：本地停在 `d4832e5`（1.6.0），远端多 1 个提交 `a453289`（`docs: add Gitee mirror notice to README`，README +2 行），无代码/ABI 改动，`/home/wrz/jing/tyme4cpp/install` 无需重安。已 `--ff-only` 快进。
2. **`qizheng` 自身远端**：`origin/main` 多 1 个提交 `e63d563`（同样是 README Gitee 镜像 +2 行），无代码改动。已 `--ff-only` 快进。
3. **`libliui`（大改主体）**：源码树本地与远端已在 `4f08b77d`（我们上次适配时是 `05217c4`），从 `05217c4` 到 `4f08b77d` 有几十个提交，关键变化：
   - **协议与 ABI**：`176d759c` 一次性升级 **LAP 0.3**（`libliui-agency/0.3`，`session.hello` 强校验拒绝 0.2/0.1）与 `libliui_agency` SOVERSION 1→2；`ac9516a6` R11 真推送/背压/写租约；`eb9ba9ea` P3-G 增加 `pending_auth_timeout_ms` 后 `libliui_agency` **SOVERSION 2→3**；`libliui_agency_host` SOVERSION 为 **1**。
   - **回调签名**：`libliui_agency_action_result_fn` 与 `libliui_agency_command_result_fn` 末尾新增 `char **out_error_message`（用于把宿主错误文本原样传给 LAP 客户端 `error.message`）；`libliui_result` 新增 `PERMISSION_DENIED=7`、`LIMIT_EXCEEDED=8`、`TIMEOUT=9`。
   - **日志库独立**：`6aa8fa49` 公库公共化把日志总线等下沉，`libliui_core` 以 `PUBLIC` 链接新增的 **`liblibliui_log.so`**（SOVERSION 0），`ui`/`canvas_agency`/`agency_atspi` 亦依赖它。
   - **线协议行为（0.3）**：`act`/`command` 成功响应为内嵌变更对象 `{"result": ..., "seq": ..., "semantic_changed": ..., "changes": [...], "visual_pending": ...}`；写租约 fencing（`lease_token` + `lease_epoch` 必须成对且匹配）；**完全不带租约凭证键且当前无有效租约持有者时默认自由写**（单客户端零摩擦）；`describe.methods` 改为结构化对象数组；`observe.snapshot` 支持 `prefixes`/`roles`/`since_seq` 过滤与 diff。
   - **拆分与打包**：`bcc8a199` “景”迁移至独立公开仓库并从公库移除源码/测试/开关；`llms.txt` 成为唯一文档索引；强调自带「巽为风」声明式解析与布局引擎（`xun.hpp`，qizheng 已在用且其头未变）；`scripts/lap` 经 F2 Agent First 重构（`probe` 默认 compact，`call` 外层仍输出 `{"method", "ok", "result"}`，支持租约缓存与 `session` JSONL 租约步骤）。
   - **构建产物陈旧风险**：`libliui` 源码已更新到 `4f08b77d`，但 `/home/wrz/jing/libliui/build/` 里的 `.so` 仍是 12月27日 编译的旧 Debug 二进制（`liblibliui_agency.so.0`、无 `liblibliui_log.so`），而 qizheng 直接链接该目录并包含新源码树头文件——属于“新头文件配旧二进制”的 ABI 不一致隐患，必须先重建 libliui。

## 决定

1. **干净重建 libliui**：删除已核实 `CMAKE_HOME_DIRECTORY=/home/wrz/jing/libliui` 的旧 `libliui/build`，按 libliui 当前基线用 `-G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++` 重新配置（Clang 23.1.7 符合 libliui 基线，Release 避免与 qizheng Release 混用旧 Debug 库且实测更快），只编译 qizheng 需要的 5 个共享库 target（其 CMake 链接依赖自动构建 `libliui_log` 与 `libliui_agency_atspi`，均为新版并指向 `liblibliui_agency.so.3`）。核对 `readelf -d`：`liblibliui_agency.so` SONAME 为 `liblibliui_agency.so.3`，`agency_atspi`/`agency_host`/`canvas_agency` 的 `NEEDED` 均为 `liblibliui_agency.so.3`（无旧 `so.0` 混载），`RUNPATH` 指向 `/home/wrz/jing/libliui/build`。
2. **`app/CMakeLists.txt` 适配 `libliui_log`**：存在性检查加入 `log`；声明 `libliui::log` SHARED IMPORTED target；给 `libliui::core` 设置 `INTERFACE_LINK_LIBRARIES libliui::log`，使 `libliui::ui` 与 `libliui::canvas_agency`（其 `INTERFACE_LINK_LIBRARIES` 均含 `libliui::core`）自动传递链接 `log`，与上游 `PUBLIC libliui_log` 依赖一致。
3. **`main.cpp` 回调签名适配**：`lap_command_result` 改为 5 参 `(void* userdata, const char* name, const char* args_json, char** out_result_json, char** out_error_message)`，进入函数即把 `*out_error_message` 置 `nullptr`（保留原有错误码返回语义，由 Agency 用默认错误文本）。其余 handler（`lap_world_action`、`lap_world_input`）与 `libliui_canvas_agency_*` 接口签名未变，无需改动。`lap_frame.*` 使用的是 qizheng 自有快照封装与 `libliui_agency_render` 回调（签名未变），不受影响。
4. **LAP 0.3 契约与文档同步**：在 `docs/LAP.md` 明确当前协议 `libliui-agency/0.3`、SOVERSION 值、`act`/`command` 内嵌变更响应与 `command chart.set_kind` 的路径（`result.result.kind`）、无租约持有者时的自由写规则，以及“更新 libliui 源码必须先重建 `libliui/build` 再重编 qizheng”的防呆纪律；同步 `APP.md`/`README.md` 的 `liblibliui_log.so` 依赖与 libliui `4f08b77d` 基线说明。

## 验证

- 真实 LAP 0.3 冒烟（`XDG_RUNTIME_DIR=/run/user/1000` 等 Wayland 环境下经 `/home/wrz/jing/libliui/scripts/lap` 启停 `build-app/app/qizheng_app`）：
  - `lap run` 返回 `protocol: "libliui-agency/0.3"`，`observe.snapshot` 正常返回 `objects` 状态节点；
  - `command chart.set_kind {"kind":"western"}` 走新签名的 `lap_command_result`，返回 `{"result":{"kind":"western"},"seq":...,"semantic_changed":false,"changes":[],"visual_pending":false}`，`state.chart_kind` 实际变为 `western`（再切回 `qizheng`）；
  - `act` 与 `input.inject` 在 LAP 0.3 下不带租约凭证正常写入四柱用时，`state.pillars_shensha_bridge` 变为 `四柱神煞桥接 · 甲子年 寅月 子时 · 99 表`，清空后恢复空且 `four_pillars_active=false`；默认西洋 `state.circumambulations` 正常可读（`埃及界 · 斜升绕行 · Ptolemy 键 · 15 段`）；
  - `lap stop` 后无 `qizheng_app` 残留进程。
- 三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn`）零告警；串行 CTest 19/19、20/20、20/20（`qizheng.western` 2.21 秒、`qizheng.chart_jpl` 4.60 秒、`qizheng.app` 8.41 秒，warn 套 `app` 8.47 秒）；文档相对链接 6817 个 0 缺失；`git diff --check` 通过。

## 参考

- libliui 提交 `4f08b77d` 及其 `docs/IMPLEMENTATION-STATUS.md`、`docs/AGENCY-PROTOCOL.md`、`docs/ABI-POLICY.md`、`llms.txt`、`scripts/lap`；
- [APP.md](../APP.md)、[LAP.md](../LAP.md)、[ADR-0004](0004-optional-app-libliui.md)。
