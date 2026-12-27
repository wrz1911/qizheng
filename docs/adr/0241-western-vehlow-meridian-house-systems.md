# ADR-0241：西洋宫制 Vehlow 与 Meridian

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`HouseSystem` 末尾追加 `Vehlow` 与
  `Meridian`，并在 `house_cusps` 中实现两套宫制；`app/src/western_view_model.cpp`
  仅补宫制名称映射；不修改其余宫制、`Chart`、星历、盘种、应用输入
  选择器、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `app/src/western_view_model.cpp`、`tests/western_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0157](0157-western-house-systems-completion.md) 的
  后续说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0155](0155-western-house-systems-extension.md) 的
  Porphyry/Equal/Alcabitius/Campanus/Regiomontanus 与
  [ADR-0157](0157-western-house-systems-completion.md) 的
  Koch/Equal(MC)/Morinus/Topocentric
- 决定：按公开几何定义补两套较少见宫制——Vehlow 为上升点位于第一宫
  中间的等宫变体；Meridian（Axial Rotation）把天赤道按赤经每 30° 等分
  并以时圈投影到黄道

## 背景

第三方功能缺口对照在第 25 域记录“更多少见宫制”仍缺。ADR-0155 已实现
Porphyry、Equal、Alcabitius、Campanus、Regiomontanus，ADR-0157 实现了
Koch、Equal(MC)、Morinus、Topocentric，共 11 种；本 ADR 按公开几何
定义补两套：

- **Vehlow**：等宫变体，上升点落在第一宫中间（不是宫头）；多个公开
  说明给出 `start = (Asc − 15°) mod 360°`、每宫 30°；
- **Meridian（Axial Rotation / Equatorial / Zariel）**：把天赤道按赤经
  等分十二段，各分点用通过南北天极的时圈投影到黄道；公开说明与讨论
  都描述其不随地理纬度变化，且第一宫头是赤道上升点。

两者都只需 `house_cusps` 已有的 LAST、真黄赤交角与纬度参数，不需要
星历或新数据。

## 决定

1. `HouseSystem` 末尾追加 `Vehlow` 与 `Meridian`（保持既有枚举值不变）。
2. `house_cusps` 的 Vehlow 分支：
   - 用既有 `degree_angles` 求精确上升 `A`；
   - 对第 n 宫头（1..12）取 `normalize(A − 15° + 30°(n−1))`；
   - 每宫 30°，上升点恰在第一宫 `15°` 处；第 10 宫头一般不等于中天。
3. `house_cusps` 的 Meridian 分支：
   - 令 `θ` 为地方视恒星时、`ε` 为真黄赤交角；
   - 对第 n 宫头（1..12）取赤经
     `α = normalize(θ + 90° + 30°(n−1))`；
   - 投影到黄道：`λ = normalize(atan2(sin α, cos α·cos ε))`；
   - 第 10 宫头为精确中天（`α = θ`），第 4 宫头为天底，第 1 宫头是
     赤道上升点，不保证与真上升重合；不依赖地理纬度。
4. 公共输入校验、未知宫制错误与其余宫制行为不变；不改变 `Chart`、
   相位、落宫、盘种或默认宫制。
5. 应用侧只在 `house_system_name` 增加两个名称映射，避免枚举 switch
   未覆盖；输入选择器仍只提供 Placidus/整宫制，LAP 与截图不变。

## 验证

- 六组参考地点（J2000 51.5N 0E、2025 北京、2025 赤道、2025 60N 10W、
  2025 悉尼、2025 65N 0E）核对两套宫制全部 12 宫头，阈值 `1e-4°`；
  参考宫头由 ERFA GAST 与已有参考上升/中天按公开公式独立推出，不复制
  任何软件代码或数据表；
- 性质测试：Vehlow 的 12 宫头相对上升偏移恰为 `−15° + 30°(n−1)`；
  Meridian 在纬度 `0`/`−60` 下宫头一致、第 10 宫头等于本命中天、第 4
  宫头等于中天 + 180°；两者在 `89°N` 均可计算；
- 非法 `HouseSystem` 仍返回 `unknown house system`；
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用仅补宫制名称映射、界面与截图未改动；本地 Markdown
  链接无缺失。

## 来源

- Vehlow 的“上升点位于第一宫中间、宫头 1 = 上升 − 15°、每宫 30°”定义
  参考
  [libephemeris-core Vehlow 文档](https://docs.rs/libephemeris-core/1.0.0-beta.1/libephemeris_core/houses/fn.houses_vehlow.html)
  与 Johannes Vehlow《Erlebte Sternenwelt》的公开转述；
- Meridian（Axial Rotation）的“天赤道十二等分、时圈投影到黄道”定义
  参考
  [公开宫位制说明](https://aminoapps.com/c/astrology42/page/item/house-systems/VoV3_K3FvI3jKY42aMlRwWmNJQqaVd8jEl#1)
  与
  [Astrodienst 论坛存档](https://www.astro.com/forarch/pdf/1593564616.pdf)
  中关于赤道上升点与 axial rotation 的说明；
- 本仓库按上述公开几何定义独立实现，不复制其代码、数据表、字符串表
  或资源；不包含更多少见宫制（如 Pullen 正弦、Krusinski、Gauquelin）
  或盘种/界面的宫制选择器。
- Pullen SD 与 Pullen SR 由
  [ADR-0242](0242-western-pullen-sinusoidal-house-systems.md) 追加；本 ADR
  的 Vehlow/Meridian 与错误策略不变。
