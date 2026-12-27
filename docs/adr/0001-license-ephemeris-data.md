# ADR-0001：许可证、星历与数据来源

- 状态：已接受（2026-12-25）
- 范围：`qizheng` 仓库与后续基于 libliui 的应用

## 背景

Moira 是 GPL-2.0 的 Java 排盘程序，使用旧的 Swiss Ephemeris Java 移植和
`moira_s.prop` 规则表。它适合作为功能清单与行为对照，但不适合作为新工程的
代码或数据源。另一方面，Swiss Ephemeris 当前为 AGPL/Professional 双许可，
与 MIT 工程的运行时组合会带来分发义务。

## 决定

1. **自有代码统一采用 MIT。** 仓库代码由本项目原创；Copyright (c) 2026 地天泰。
2. **不使用 Swiss Ephemeris 运行时。** 不使用 SWE 源码、`.se1` 数据、AGPL
   运行时或 Moira Java；SWE 最多作为外部数值对照工具，测试结果不进入运行时依赖。
3. **星历先放在 `qizheng` 仓库内。** 不新建独立 `libephemeris` 仓库；
   `qizheng_core` 定义自己的 `EphemerisProvider`，`qizheng_ephemeris` 作为
   可选模块实现 JPL DE 后端；后续用 `Qizheng::Full` 组合。
4. **数值星历采用 JPL DE440/DE441。** 数据文件不提交进 Git，通过配置路径或
   本地数据包提供；SPK 读取、视位置归算、时间尺度与星表计算由本项目实现，
   可使用 BSD-3 的 ERFA 处理标准归算并保留许可声明。
5. **不使用 SWE/Moira 的数值口径作为验收真值。** 精度目标、时间尺度、
   节点/远地点定义、宿度边界与舍入策略由本项目的规范定义，并用 JPL Horizons、
   ERFA 或公开数据交叉验证。
6. **传统规则数据采用可署名公开来源。** 优先候选：
   - GoodStar `qizheng-data`（CC BY 4.0）：宿度、量天尺、起法、庙旺、神煞、
     化曜、星格、限运、距星、《郑氏星案》四十盘、ΔT；导入时保留署名、许可链接
     并标出修改；
   - 何柏良《中国古代天文基本参考星表》（CC BY 4.0，DOI 10.12149/100877）：
     二十八宿距星；
   - 古籍原文属于公有领域；现代整理中由 GoodStar 拟定的 `decided` 口径按其
     CC BY 4.0 署名使用，或由本项目另行定义并标记。
7. **本轮范围只做七政四余。** Moira 中的西占、合盘、推运、Gauquelin、天星择日
   等功能暂不迁入；如果未来支持，另行设计，不污染 `qizheng_core`。
8. **libliui 只作为应用层依赖。** 领域库不依赖 libliui；应用负责 Canvas 绘制、
   控件、交互、无障碍与 Agent 入口。

## 后果

- 需要自行承担星历读取、视位置归算、月球节点/远地点、恒星自行与宿度边界等工作；
- 需要维护许可证与数据来源清单，不能把 CC BY 数据写成 MIT；
- 星历数据体积、年代覆盖与更新策略需要单独管理；
- 结果不能承诺与 Moira/SWE 逐位相同；差异必须由明确定义与测试解释；
- 换来 MIT 自有代码、无 SWE 运行时、无 Java 遗产与可替换星历后端。

## 待办

- 核对并锁定 GoodStar `qizheng-data` 其余数据的具体版本、文件哈希与导入格式；
  ΔT 年表、授时历宿度、距星、量天尺、起法（`methods.json`）、庙旺表
  （`dignity.json`）、恩难表（`life-helpers.json`）、大限年数表
  （`limits.json`）、化曜表（`huayao.json`）与神煞表
  （`shensha.json`）已经锁定
  （v1.0.0，见
  [docs/GOODSTAR-DATA.md](../GOODSTAR-DATA.md)）；
- 确定其余宿制与流派；四余默认口径见
  [ADR-0002](0002-four-remainders.md)，命宫/命度当前实现了 GoodStar
  `methods.json` 的授时历口径（见 [docs/LIFE.md](../LIFE.md)），
  十二人事宫宫序见 [ADR-0003](0003-twelve-houses.md)，身宫/身度见
  [ADR-0005](0005-self-palace-and-degree.md)；其他流派待定义；
- 定义精度门槛、边界相等/容差策略与舍入策略；
- 选择并记录 JPL DE 文件范围（注意《郑氏星案》1312–1376 年需要覆盖该年代的星历）；
- 决定是否拆出应用仓库及其名称。

## 后续

- GoodStar `qizheng-data` 的 ΔT 年表（CC BY 4.0）已迁移到外部依赖
  tyme4cpp 1.3.0 的 `tyme::time`，其来源、署名与许可记录见该仓库的
  `NOTICE.md`、`data/goodstar-delta-t.json` 与 `licenses/CC-BY-4.0.txt`；
  本仓库其余 GoodStar 数据与许可记录不变。
