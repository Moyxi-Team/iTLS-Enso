# iTLS-Enso 简体中文汉化版（zh-CN）

本仓库为 [SKGleba/iTLS-Enso](https://github.com/SKGleba/iTLS-Enso) 的简体中文汉化分支，基于上游 `v3.2.1`（commit `52de568`）。

- 上游项目：<https://github.com/SKGleba/iTLS-Enso>
- 上游版本：v3.2.1（`git describe`：`v3.2.1-2-g52de568`）
- 汉化分支：`zh-CN`
- 汉化范围：安装器界面（菜单、标题、状态提示、结果提示）
- 未变更：所有功能模块二进制、安装逻辑、系统文件写入行为

## 汉化成品

成品随 [Releases](https://github.com/Moyxi-Team/iTLS-Enso/releases) 发布，文件名 `iTLS-Enso_v3.2.1-zhCN.vpk`。

安装：用 VitaShell 安装该 VPK，启动后按提示操作（推荐选「安装完整 iTLS 包」），安装完成会自动重启设备。

## 汉化实现

上游安装器使用 `font.c` 内置的 8x8 MSX ASCII 点阵字体，直接写入中文会显示为乱码方块。汉化做法：

1. 新增 `font_cn.c` / `font_cn.h`：收录界面全部用字的 16x16 单色点阵共 51 字（与 CJK 全角标点），字模由 SimHei 16px、阈值 70、基线 14 渲染生成，每字 32 字节。
2. 改写 `graphics.c` 的 `printTextScreen()`：原实现按单字节取 `msx[ch*8]` 字模；现改为按 UTF-8 解码码位，ASCII 仍走 8x8 字体并按 2 倍放大，非 ASCII 走 `cn_glyph_find()` 查 16x16 字模绘制，两者共用 16px 网格，可同行混排。折行、回车、清屏逻辑保持不变。
3. `main.c`：菜单数组 `mmit` / `mmut` 与状态输出全部改为中文文本，标题区增加「简体中文版」行。

## 编译

需要 VitaSDK。本仓库在 Windows + VitaSDK（arm-vita-eabi-gcc 15.2.0）下验证通过：

```
vita-elf-create iTLS-Enso.elf iTLS-Enso.velf
vita-make-fself -c iTLS-Enso.velf eboot.bin
vita-mksfoex -s TITLE_ID=SKGTLSE12 "iTLS-Enso" param.sfo
vita-pack-vpk -s param.sfo -b eboot.bin ...
```

新版工具链默认 `-std=gnu23`，上游源码存在三处宽松写法，已在本分支修正（不改变行为）：

| 位置 | 上游写法 | 本分支 |
| --- | --- | --- |
| `main.c` | `int work()` 配合 `work(0)` 调用 | `int work(void)`，调用改为 `work()` |
| `graphics.h` | `void psvDebugScreenSetXY();` | `void psvDebugScreenSetXY(int x, int y);` |
| `main.c` | `vshPowerRequestColdReset()` | `scePowerRequestColdReset()`（等价冷重启，头文件 `psp2/power.h`） |

`kernel.skprx`、`dnsfix.suprx`、`compat.suprx`、`lhttp.suprx`、`lssl.suprx`、`comm2.suprx`、`certs.cer` 沿用上游 v3.2.1 官方发布件，未做任何修改；成品 VPK 与官方包的差异仅 `eboot.bin`。

## 声明

本项目仅为界面文本汉化，不修改网络协议栈行为。使用风险与上游一致，刷写系统插件前请自行备份 `ur0:tai/config.txt`。
