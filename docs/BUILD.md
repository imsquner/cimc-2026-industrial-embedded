# Keil 工程与构建

| 组件 | 配置 |
| --- | --- |
| IDE | Keil µVision 5 / MDK-ARM |
| 设备 | GD32F470VE |
| Device Family Pack | `GigaDevice.GD32F4xx_DFP.3.0.0` |
| 工程编译器 | ARMCC 5.06 update 5 (build 528) |
| Bootloader 链接起始地址 | `0x08000000` |
| App 链接起始地址 | `0x08011000` |

1. 在 Pack Installer 中安装设备包，确认 MDK 可调用上述 ARMCC 版本。
2. 分别打开 [Bootloader](../firmware/bootloader/project/CIMC_first_2026580972.uvprojx) 和 [App](../firmware/app/project/CIMC_first_2026580972.uvprojx) 工程，在各自的项目窗口执行 **Rebuild**。
3. 检查链接器映射中的两个 Flash 起始地址以及构建成功状态。Bootloader 工程配置了 HEX 输出，App 工程的默认设置未启用 HEX 输出。烧录与联调前，先核对目标板和两个镜像的分区。

发布前已核对 Bootloader 的 25 个工程文件引用和 App 的 67 个工程文件引用，并对照工程及 Bootloader 源码中的 Flash 地址。尚缺本次构建日志和烧录验证，比赛期间结果可见 [竞赛答辩](pdf/presentation.pdf) 第 16–18 页。
