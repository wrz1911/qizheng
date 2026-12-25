# qizheng

七政四余（果老星宗）的现代化 C++26 实现工程。目标是以公开天文数据、
独立星表与有出处的传统数表重建排盘链路，**不依赖 Swiss Ephemeris，不移植
Moira/Java，不把 GPL 代码或整表带入 MIT 工程**。

> 当前状态：仓库初始化（2026-12-25）。目前只有项目骨架与
> [ADR-0001](docs/adr/0001-license-ephemeris-data.md)，领域算法、星历与
> 数表尚未实现或导入。

## 定位

`qizheng` 是领域库，不是 GUI 框架。它负责：

- 七政与四余的星曜位置输入、命宫/命度、身宫/身度、十二宫、二十八宿；
- 庙旺、恩难仇用、化曜、神煞、星格、大限与其他七政四余规则；
- 纯值、显式选项、可追溯数据来源的排盘结果；
- 可选的 JPL DE 星历后端。

界面与交互属于另一个应用层，使用 [libliui](https://github.com/wrz1911/libliui)；
本仓库不依赖 libliui、Qt 或其他 UI 框架。

## 计划中的依赖关系

```text
应用（七政四余 GUI，后续基于 libliui）
  ├── libliui
  └── qizheng
        ├── tyme4cpp                通用历法、时间与干支
        └── qizheng_ephemeris       仓库内可选星历模块（JPL DE）
```

星历先放在本仓库内，作为 `qizheng` 的可选依赖模块，不单独建设
`libephemeris` 仓库；等出现第二个消费者再决定是否拆出。

## 当前阶段

- [x] 仓库、许可证与架构决策落盘；
- [x] 最小可编译的 `Qizheng::Core` 目标与烟雾测试；
- [ ] 天文归算与 JPL DE 星历后端；
- [ ] 七政四余最小垂直切片；
- [ ] 规则、限运与数据导入；
- [ ] 基于 libliui 的应用（独立仓库或独立应用目录）。

## 数据与许可

- 本仓库代码：MIT，见 [LICENSE](LICENSE)；
- JPL DE440/DE441 星历数据：公开星历数据，不提交进 Git，引入时记录来源；
- ERFA：BSD-3-Clause（用于标准天文归算时保留声明）；
- 计划中的七政四余数表来源：GoodStar `qizheng-data`（CC BY 4.0）及
  何柏良《中国古代天文基本参考星表》（CC BY 4.0），导入前进行来源与许可核对；
- 不使用 Swiss Ephemeris、`.se1` 数据、Moira 代码或 GPL 数表。

完整说明见 [NOTICE.md](NOTICE.md) 与
[ADR-0001](docs/adr/0001-license-ephemeris-data.md)。

## 构建

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

要求 C++26 编译器（本机验证环境为 Clang 23 / libstdc++）与 CMake 3.25+；
当前最小目标为 `Qizheng::Core`，星历与领域算法随后加入。

## 文档

- [AGENTS.md](AGENTS.md)：项目记忆与硬约束
- [ADR-0001](docs/adr/0001-license-ephemeris-data.md)：许可、星历与数据来源决策
- [NOTICE.md](NOTICE.md)：第三方来源与许可

## 与 Moira 的关系

Moira 是功能调研与行为对照参考，不是本项目的代码或数据上游。本项目按公共
天文学标准、公开星历与本工程自行定义的接口重新实现；不复制 Moira Java、
`moira_s.prop` 整表或其 GPL 基线数据。
