# Pixel Studio Windows 使用说明

这是 MASM 8086 编写的 16 位 DOS 应用，通过 Windows 版 DOSBox-X 运行。Windows 启动和编译流程使用 CMD / BAT，**不需要安装 Python**。

## 直接体验

1. 从 [DOSBox-X 官网](https://dosbox-x.com/) 安装 Windows 版本。
2. 把 Windows 压缩包完整解压到英文路径，例如 `C:\PIXELSTUDIO`。不要直接在压缩包中启动。
3. 双击项目根目录的 **`START-WINDOWS.CMD`**。
4. 程序启动后按 **L**，选择“save1”后按 Enter，可载入附带的心形示例。

Windows 包已包含 `BUILD\PIXEL.EXE`；只运行它时无需安装 MASM。该 EXE 是 16 位 DOS 程序，应通过 DOSBox-X 运行。[Microsoft 的说明](https://learn.microsoft.com/en-us/troubleshoot/windows-client/application-management/x64-windows-not-support-16-bit-programs)指出，64 位 Windows 不直接支持 16 位程序。

启动器会寻找 PATH 中的 `dosbox-x.exe`、Program Files 下的 DOSBox-X，以及项目根目录下的 `DOSBox-X\dosbox-x.exe`。如果无法找到，在 Windows 命令提示符中指定路径：

```bat
set "PIXEL_DOSBOX=C:\Tools\DOSBox-X\dosbox-x.exe"
START-WINDOWS.CMD
```

`set` 只影响当前命令提示符；需要在这个窗口内执行启动命令。

## 键盘操作

| 按键 | 功能 |
| --- | --- |
| 方向键 | 移动白色光标 |
| Space | 绘画 |
| Delete / Backspace | 擦除 |
| `[` | 上一种颜色 |
| `]` | 下一种颜色 |
| U | 撤销 / 重做一次操作 |
| C | 清空，Y 确认，N 或 Esc 取消 |
| S 存档 | 选择 save1～save6 保存，已有内容时先确认覆盖 |
| L 读档 | 选择已有内容的档位，按 Enter 读取 |
| E | 导出至 `DATA\SPRITE.INC` |
| Esc | 退出，有未保存修改时先确认 |

方括号键位于字母 P 的右侧，不用按 Shift。颜色和坐标编号为十六进制 `00`～`0F`。初次启动为空白画布；按 L 选择存档并按 Enter 即可读取。

## 六个固定档位

界面始终显示 `save1`～`save6`，文件分别为 `DATA/SAVE1.PIX`～`DATA/SAVE6.PIX`。上下方向键或数字 1～6 选择，Enter 确认，Esc 返回，Home/End 到首尾。

按 S 选择存档位置；覆盖已有内容需要按 Y 确认。按 L 选择已有内容读取；空档不会触发放弃修改，取消或读取失败都会保留当前画作。有未保存修改时，读档前先确认。

每档格式仍为 264 字节。保存先完整写入独占 `.TMP`，再通过 `.BAK` 备份替换；失败时保护原 `.PIX`，成功后才清除“未存档”状态。若异常退出留下同名 `.TMP`，应先关闭所有编辑器窗口，再检查临时文件和备份。

旧的 `ART.PIX` 和时间目录不被删除，新界面只列出六个固定档位。导入旧画作时，关闭程序，将需要的旧 `.PIX` 复制到一个空档位的 `SAVE1.PIX`～`SAVE6.PIX` 文件即可，无需格式转换。

中文点阵已嵌入 EXE，无需额外安装字体或中文 DOS。界面底部不显示内部文件名。

## 用 MASM 编译源代码

准备一套 DOS 版 MASM 工具链，例如 MASM 6.11，目录中包含 `MASM.EXE`、`ML.EXE`、`LINK.EXE`、`DOSXNT.EXE` 等配套文件。不要使用 Visual Studio 的现代 32/64 位 `ml.exe` 替代这套 DOS 工具。

在 Windows 命令提示符中设置路径，例如：

```bat
cd /d C:\PIXELSTUDIO
set "PIXEL_MASM_DIR=C:\MASM611\MASM"
START-WINDOWS.CMD build
```

成功后生成 `BUILD\PIXEL.EXE`，日志在 `BUILD\COMPILE.LOG`。也可以把完整 MASM 工具目录放到项目的 `tools\masm` 下，让启动器自动识别；发行包没有捆绑编译器和模拟器。

配置了 MASM 后，`START-WINDOWS.CMD` 每次运行会先重新编译。编译失败时不会启动旧程序。没有配置 MASM 时，启动的是包中已有的 EXE；修改源码后需配置 MASM 并重新编译。

如果已经设置了 `PIXEL_MASM_DIR`，启动器会检查整套工具是否存在；路径错误或文件不完整时会停止，避免误运行旧程序。

## 演示导出的精灵

在编辑器中画好图并按 E，配置好 MASM 后执行：

```bat
START-WINDOWS.CMD preview
```

脚本把 `DATA\SPRITE.INC` 与 `EXAMPLES\DEMO.ASM` 编译成独立程序，再显示导出的图案，任意键退出。

## 手动挂载

如果自动启动遇到问题，在 DOSBox-X 中输入：

```dos
mount c C:\PIXELSTUDIO
mount m C:\MASM611\MASM
path z:\;m:\
c:
call WINDOWS\RUN.BAT
```

只运行预编译程序时可省略 `mount m`。仅编译使用 `call WINDOWS\BUILD.BAT`，演示导出使用 `call WINDOWS\PREVIEW.BAT`。这些 BAT 要在 DOSBox-X 中执行；双击启动请使用根目录的 CMD。

## 文件与实现

- `SRC\`：全部应用汇编源码，包括编辑、显存绘制、DOS 文件读写、撤销和 DB 导出。
- `WINDOWS\`：在 DOSBox-X 内执行的构建、运行与预览脚本。
- `DATA\`：保存的画作及导出文件。
- `EXAMPLES\HEART.PIX`、`HEART.INC`：心形画作与导出数据示例。
- `BUILD\PIXEL.EXE`：预编译的 DOS 可执行文件。
- `SRC\FONT.INC`、`UI\zh-CN.json`：已生成的点阵和中文界面文案。
- `LICENSES\`：内嵌 [Fusion Pixel Font](https://github.com/TakWolf/fusion-pixel-font) 的字体许可证。

原生格式固定为 264 字节：`PXL1`、宽高各 16、两个保留零字节、256 个行优先颜色字节。所有绘画功能均由汇编实现。

验证范围：DOS 批处理、汇编编译和应用测试在 macOS 的 DOSBox-X 内验证；Windows 主机上的 CMD 自动发现与启动流程尚未在真实 Windows 系统上实测。若自动启动失败，可使用上面的手动挂载步骤。
