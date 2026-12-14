<div align="center">

# CIMC 2026 · 工业嵌入式温度采集与监测系统

**GD32F470 · PT100 三板测温 · RS485 上报 · Bootloader 升级**

![工业嵌入式温度采集与监测系统主展示图，展示三块板、GD32F470 主控及 RS485 上位机](docs/images/system-overview.png)

![竞赛](https://img.shields.io/badge/CIMC-2026-1D7182)
![奖项](https://img.shields.io/badge/初赛-一等奖-C48B34)
![主控](https://img.shields.io/badge/MCU-GD32F470VE-284A64)
![工具链](https://img.shields.io/badge/Keil-ARMCC%205.06-495C6B)

[![Stars](https://img.shields.io/github/stars/imsquner/cimc-2026-industrial-embedded?style=flat)](https://github.com/imsquner/cimc-2026-industrial-embedded/stargazers)
[![Forks](https://img.shields.io/github/forks/imsquner/cimc-2026-industrial-embedded?style=flat)](https://github.com/imsquner/cimc-2026-industrial-embedded/forks)
[![Issues](https://img.shields.io/github/issues/imsquner/cimc-2026-industrial-embedded?style=flat)](https://github.com/imsquner/cimc-2026-industrial-embedded/issues)

</div>

系统面向工业测温场景。电源板为采样链路提供 5 V，PT100 采样板完成恒流激励、放大、滤波与模数转换。GD32F470 读取采样结果，进行温度换算、阈值判断、记录和 RS485 上报。精密电阻模拟板通过拨码切换等效阻值，便于开展多点校验。

2026 年 CIMC「西门子杯」中国智能制造挑战赛 · 工业嵌入式系统开发（试） · 初赛一等奖 · 武汉理工大学 · 队伍 `2026580972`。[竞赛与测试记录](docs/pdf/competition-evidence.pdf)

## 演示与联调

<p align="center">
  <a href="docs/images/presentation-page-08.png"><img src="docs/images/presentation-page-08.png" alt="答辩第 8 页：三块参赛实物板、供电测试和精密电阻模拟测试" width="850"></a>
</p>

**三板实物与测试记录** · [答辩 PDF 第 8 页](docs/pdf/presentation.pdf#page=8)

<p align="center">
  <a href="docs/images/preliminary-auto-evaluation.png"><img src="docs/images/preliminary-auto-evaluation.png" alt="CIMC 2026 初赛自动评测界面，队伍 2026580972，显示评测进度和串口日志" width="850"></a>
</p>

**初赛自动评测实录** · 上位机显示 27/37 的评测进度和串口收发日志。

[RS485 心跳与收发](docs/images/serial.jpg) · [阈值告警](docs/images/threshold-alarm.png) · [自动上报](docs/images/automatic-reporting.png) · [升级请求](docs/images/upgrade-request.png) · [上位机交互](docs/images/rs485-commands.png)

PT100 温度拟合校准见答辩第 15 页，RS485、告警及固件联调见第 16–18 页。[完整答辩 PDF](docs/pdf/presentation.pdf)

## 功能

| 功能 | 实现 |
| --- | --- |
| 工业直流供电 | 宽压降压板输出 5 V，电源设计和负载测试记录见硬件及答辩资料 |
| PT100 采样 | 三线制接口、恒流激励、INA333 放大、RC 滤波、GD30AD3344，经 SPI 接入主控 |
| 温度标定 | 精密电阻模拟板提供等效阻值，支持多点拟合，固件通过查表换算温度 |
| 设备通信 | RS485 心跳、参数配置、数据上报和告警查询 |
| 存储 | 采样记录、告警日志与设备参数管理 |
| 固件升级 | App 与 Bootloader 分区，使用参赛工程的升级接收和校验流程 |

## 系统架构

[![PT100 三板采样、四点校准、RS485 通信与固件升级](docs/images/cimc-method.png)](docs/images/cimc-method.png)

[查看 PDF](docs/images/cimc-method.pdf) · [答辩第 15 页校准记录](docs/pdf/presentation.pdf#page=15)

图 c 为 AI 辅助绘制的三板示意图，实际布线和元件位置见下方硬件资料。图 d 用 CH2 的四组 ADC 读数与参考阻值重新拟合，未独立验证测温精度。

```mermaid
flowchart LR
    R["PT100 探头"] --> A["PT100 采样板"]
    T["精密电阻模拟板"] -. 台架校验 .-> A
    D["外部直流电源"] --> P["降压电源板"]
    P == 5 V ==> A
    A -->|SPI| M["GD32F470"]
    M <-->|RS485| H["上位机"]
    M --> C["温度换算 · 告警 · 日志"]
    M --> B["Bootloader / App"]
```

比赛答辩还记录了多通道采集、空闲/主动上报/睡眠等工作状态及 Bootloader 与 App 的联调过程。软硬件细节以原始工程及下方资料为准。

## 硬件

<p align="center">
  <a href="docs/images/hardware-design-page-22.png"><img src="docs/images/hardware-design-page-22.png" alt="硬件设计第 22 页：PT100 温度采样板 PCB 和布局说明" width="540"></a>
</p>

**PT100 温度采样板 PCB 与布局说明** · [硬件设计说明第 22 页](docs/pdf/hardware-design.pdf#page=22)

| 板卡 | 用途 | 文件 |
| --- | --- | --- |
| 供电电源板 | 工业直流输入降压 | [原理图](hardware/boards/power/schematic.png) · [PCB](hardware/boards/power/pcb.png) · [BOM](hardware/boards/power/bom.txt) |
| PT100 温度采样板 | 激励、调理和 ADC | [原理图](hardware/boards/pt100/schematic.png) · [PCB](hardware/boards/pt100/pcb.png) · [BOM](hardware/boards/pt100/bom.txt) |
| 精密电阻模拟板 | 用精密电阻模拟不同温度点 | [原理图](hardware/boards/resistance-simulator/schematic.png) · [PCB](hardware/boards/resistance-simulator/pcb.png) · [BOM](hardware/boards/resistance-simulator/bom.txt) |

[嘉立创 EDA 6 月 7 日工程](hardware/eda/cimc-2026-06-07.epro2) · [板级图纸、BOM 和网表 PDF](docs/pdf/board-design-package.pdf)

### 三块 PCB 的顶层与底层

下图为 **2026 年 6 月 6 日同版嘉立创 EDA 导出**。点击可查看原尺寸。上表链接到 6 月 7 日版图纸。

**供电电源板**

| 顶层（正面） | 底层（反面） |
| --- | --- |
| [![供电电源板顶层](hardware/boards/power/pcb-2026-06-06-top.png)](hardware/boards/power/pcb-2026-06-06-top.png) | [![供电电源板底层](hardware/boards/power/pcb-2026-06-06-bottom.png)](hardware/boards/power/pcb-2026-06-06-bottom.png) |

**PT100 温度采样板**

| 顶层（正面） | 底层（反面） |
| --- | --- |
| [![PT100 温度采样板顶层](hardware/boards/pt100/pcb-2026-06-06-top.png)](hardware/boards/pt100/pcb-2026-06-06-top.png) | [![PT100 温度采样板底层](hardware/boards/pt100/pcb-2026-06-06-bottom.png)](hardware/boards/pt100/pcb-2026-06-06-bottom.png) |

**精密电阻模拟测试板**

| 顶层（正面） | 底层（反面） |
| --- | --- |
| [![精密电阻模拟测试板顶层](hardware/boards/resistance-simulator/pcb-2026-06-06-top.png)](hardware/boards/resistance-simulator/pcb-2026-06-06-top.png) | [![精密电阻模拟测试板底层](hardware/boards/resistance-simulator/pcb-2026-06-06-bottom.png)](hardware/boards/resistance-simulator/pcb-2026-06-06-bottom.png) |

## 固件与构建

在 Keil MDK-ARM 中分别打开 [Bootloader 工程](firmware/bootloader/project/CIMC_first_2026580972.uvprojx) 和 [App 工程](firmware/app/project/CIMC_first_2026580972.uvprojx)。两个工程均配置为 `GD32F470VE`、`GigaDevice.GD32F4xx_DFP 3.0.0`、`ARMCC 5.06 update 5`。[构建说明](docs/BUILD.md)

发布前静态检查了两个工程中 92 项文件引用。比赛期的构建产物保存在 [固件归档](firmware/artifacts/README.md)，本次归档未重新编译或实机烧录。

## PDF 资料

PDF 均逐页带有半透明水印「老夫不懂爱」。

| 文档 | 内容 |
| --- | --- |
| [系统中心图](docs/pdf/system-overview.pdf) | 三板功能、供电路径与数据流示意 |
| [竞赛答辩](docs/pdf/presentation.pdf) · [讲解稿](docs/pdf/presentation-notes.pdf) | 设计、调试与讲解记录 |
| [硬件系统设计说明](docs/pdf/hardware-design.pdf) | 电源、采样和精密电阻模拟设计 |
| [板级图纸与清单](docs/pdf/board-design-package.pdf) | 三板原理图、PCB、BOM 和网表 |
| [竞赛结果与测试记录](docs/pdf/competition-evidence.pdf) | 初赛一等奖和主要测试证据索引 |
| [App 代码阅读版](docs/pdf/app-code.pdf) · [Bootloader 代码阅读版](docs/pdf/bootloader-code.pdf) | 业务代码、驱动和 Keil 工程定义 |

## 作者与整理

**作者**　高子明、李梦琪、杨子骞（按姓氏首字母排序，排名不分先后）

三位队员对本项目同等贡献。

**整理人**　高子明

## 资料来源与许可

比赛与赛题见 [组委会赛项页面](https://www.siemenscup-cimc.org.cn/Project/PorjectResourceDetail?id=18)。2025 年作品另见 [CIMC 2025 仓库](https://github.com/imsquner/CIMC)。

本仓库用于展示 2026 年 CIMC 参赛成果。团队原创内容由相应权利人保留权利。商业使用须事先取得权利人书面授权。获准转载、改编或再分发时，请注明作者高子明、李梦琪、杨子骞，并附原仓库链接。第三方代码及素材按各自原许可使用。

- 团队原创文档和展示图片采用 [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/legalcode)。
- 团队原创固件采用 [PolyForm Noncommercial 1.0.0](https://polyformproject.org/licenses/noncommercial/1.0.0)，再分发时请随附 [固件署名通知](firmware/NOTICE)。
- PCB/EDA 源文件的转载、再分发及打板生产授权见 [许可范围](LICENSE.md)，第三方材料见 [第三方说明](docs/THIRD_PARTY.md)。

上述标准许可已授予的权利及署名义务，以各自正式条款为准。
