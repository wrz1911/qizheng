# ADR-0303：西洋相位格局之五分相三角与七分相三角（谐波格局）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`AspectPatternKind` 末尾追加 `QuintileTriangle`
  与 `SeptileTriangle`；`AspectPatternOptions` 末尾追加可选
  `biquintile_orb_deg` 与 `septile_orb_deg`；`aspect_patterns` 新增两类
  检测，角点/虚点入口沿用既有子集复用自动获得；名称表追加“五分相三角”
  “七分相三角”；默认仍不检测；不修改 `Chart`、既有格局默认输出、
  应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0171](0171-western-aspect-patterns.md) 的格局框架与十曜
  黄经输入、[ADR-0288](0288-western-grand-quintile-pattern.md) 的大
  五分相可选检测、[ADR-0293](0293-western-aspect-patterns-with-angles.md)
  与 [ADR-0297](0297-western-aspect-patterns-with-lunar-points.md) 的
  子集复用，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 19 域
  “其他次相位/谐波格局未实现”
- 决定：在既有 `aspect_patterns` 入口新增两个显式可选的谐波格局：
  - 五分相三角（`QuintileTriangle`）：三曜中两曜成五分相 72°，第三曜
    （顶点）与二者皆补五分相 144°；需 `quintile_orb_deg` 与
    `biquintile_orb_deg` 同时非空才检测；
  - 七分相三角（`SeptileTriangle`）：三曜两两角距分别为 1/7、2/7、3/7
    周（约 51.43°、102.86°、154.29°），共用 `septile_orb_deg`；
  - 两类的可选容许度均须有限非负；默认选项不检测，既有结果不变

## 背景

缺口清单第 19 域在“Group、其他次相位/谐波格局与中点/宫头/恒星参与
未实现”处仍记缺口。本仓库已有 15 类格局：十曜常规格局与大五分相
（ADR-0171、0182、0184、0186、0288）。公开格局整理（含功能清单与
几何定义，例如公开的 Moira “Patterns Backend Standard”）另外列出两类
较小的谐波格局：

- **五分相三角**：两曜为五分相（72°），顶点与二者皆为补五分相（144°），
  是三曜闭合的 5 次谐波三角形；
- **七分相三角**：三曜两两由一条 1/7 周（约 51.43°）、一条 2/7 周
  （约 102.86°）与一条 3/7 周（约 154.29°）相连，即闭合的 7 次谐波
  三角形。

本决定只采用上述公开几何定义与自有格局框架，自行编写检测；不复制
第三方代码、数据表、字符串或资源。两类的启用都通过显式可选容许度
控制，避免改变既有默认结果。

## 决定

1. 在 `AspectPatternKind` 末尾追加 `QuintileTriangle`、
   `SeptileTriangle`；`aspect_pattern_name` 在名称表末尾追加“五分相
   三角”“七分相三角”，未知枚举仍返回空。
2. 在 `AspectPatternOptions` 末尾追加：
   - `std::optional<double> biquintile_orb_deg;`（默认空，不检测五分相
     三角；有值时须有限非负）；
   - `std::optional<double> septile_orb_deg;`（默认空，不检测七分相
     三角；有值时须有限非负）。
3. 五分相三角检测口径：
   - 只在 `quintile_orb_deg` 与 `biquintile_orb_deg` 都非空时进入；
   - 对十曜中每个三曜组合枚举三种顶点选择：另两曜须在
     `quintile_orb_deg` 内成 72°，所选顶点须分别在 `biquintile_orb_deg`
     内与二者成 144°；
   - 命中时报告一条 `QuintileTriangle`：先列五分相两曜（按 `Body`
     枚举升序），再列顶点；同一三曜最多一条（按成员顺序取第一个满足
     的顶点）；不填写 `sign`。
4. 七分相三角检测口径：
   - 只在 `septile_orb_deg` 非空时进入；
   - 对十曜中每个三曜组合取三条两两最小角距，若存在一种对应使三条
     角距分别落在 1/7、2/7、3/7 周（`360/7`、`720/7`、`1080/7`）的
     `± septile_orb_deg` 内，则报告一条 `SeptileTriangle`；
   - 成员按 `Body` 枚举升序；同一三曜最多一条；不填写 `sign`。
5. 两类都沿用既有 1e-9 级角度比较与“所有可行子格局列出”的约定；默认
   选项（两个新可选字段为空）不进入检测，既有 15 类格局的输出与顺序
   不变；结果仍按 `AspectPatternKind` 枚举序排列（两个新类别在末尾）。
6. 角点参与与虚点参与入口沿用既有做法：它们把调用转成 10 点子集并
   复用 `aspect_patterns`，这两类格局各 3 个成员，已在覆盖设计范围内，
   映射到 `ChartPoint` 与 `AspectPatternMember` 即可；`point_count`
   仍为 12 / 16，不新增接口。
7. 合法性：`biquintile_orb_deg` 或 `septile_orb_deg` 非有限或为负时，
   `aspect_patterns`、`aspect_patterns_with_angles`、
   `aspect_patterns_with_lunar_points` 均返回各自上下文的错误；其余
   校验沿用既有格局入口。

## 测试

- `tests/western_test.cpp`（`qizheng.western`）：
  - 名称表扩展为 17 项并逐项核对（含“五分相三角”“七分相三角”）；
  - 桩盘 `Sun 0°、Moon 72°、Mercury 216°`、其余 30°：
    `quintile_orb_deg=1` 但无 `biquintile_orb_deg` 时不报；两者均为 1
    时恰 1 条，成员 `{Sun, Moon, Mercury}`；顶点偏 1.2° 时不报；
  - 七分相桩盘 `Sun 0°、Moon 360/7、Mercury 1080/7`、其余 10°：
    默认不报；`septile_orb_deg=1` 时恰 1 条，成员
    `{Sun, Moon, Mercury}`；乱序排列（0°、2×360/7、3×360/7）也检出；
    顶点偏 1.2° 时不报；
  - 负的 `biquintile_orb_deg` 与 NaN 的 `septile_orb_deg` 返回错误；
  - 角点参与桩盘核对纯十曜 `QuintileTriangle` 映射为
    `{Sun, Moon, Mercury}`；
  - 既有格局名称与检测断言全部继续通过。
- `tests/chart_jpl_test.cpp`：真实 DE440s 的格局逐条复核 switch 增加
  两个新枚举分支（成员数量/顺序与角距条件）；真实盘默认选项不启用新区
  分格局，仍按既有结果核对。
- 验证：三套构建零告警；CTest 19/19、20/20、20/20；LAP 冒烟通过；
  文档相对链接扫描无缺失；`git diff --check` 通过。

## 后果

- 格局领域补上“其他次相位/谐波格局”中的五分相三角与七分相三角；默认
  选项与既有 15 类格局结果不变，调用方显式给出可选容许度后才启用。
- `AspectPatternOptions` 与 `AspectPatternKind` 的布局在末尾扩展（源码
  调用不变）；角点与虚点入口自动获得新类别，无需新增接口。
- 仍未实现：Group、其他谐波格局（如其他 5/7 次谐波、泛音预设）、
  中点/宫头/恒星参与、可配置的星体角色或解释层、页面/LAP。

## 来源与边界

格局框架、成员顺序约定与时间键无关的十曜黄经输入沿用
[ADR-0171](0171-western-aspect-patterns.md) 与其后追加决定；五分相
（72°）与补五分相（144°）角值沿用本仓库既有的次相位定义
（[ADR-0156](0156-western-secondary-aspects.md)）；“两曜五分相、顶点
对二者补五分相”的五分相三角与“1/7、2/7、3/7 周闭合”的七分相三角
是公开谐波格局的几何定义，见公开整理
[Moira Patterns Backend Standard](https://raw.githubusercontent.com/wiki/TheDaniel166/moira/PATTERNS_BACKEND_STANDARD.md)
的格局清单；本决定只采用该几何定义并自行编写检测，不复制其代码、
数据表、字符串或资源。
