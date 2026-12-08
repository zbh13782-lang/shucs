# Pixel Studio：8086 像素画


## 启动

在 macOS 中双击本目录的 **`run.command`**，或在终端中进入本目录后执行：

```sh
python3 tools/project.py run
```

每次启动都会先重新编译，避免修改源代码后仍运行旧版本。运行文件生成在 `build/`，画作保存在 `data/`。脚本使用临时英文路径适配旧 DOS 工具，项目目录可以包含中文。

当前电脑已具有 DOSBox-X 和 `~/dosenv/MASM-v6.11/masm` 工具链。换电脑时可通过以下变量指定工具位置：

```sh
export PIXEL_DOSBOX=/path/to/dosbox-x
export PIXEL_MASM_DIR=/path/to/masm
```

`PIXEL_MASM_DIR` 目录中需要 `MASM.EXE`、`ML.EXE`、`LINK.EXE` 和 `DOSXNT.EXE`。项目不附带这些编译器文件。

## 操作

| 按键 | 功能 |
| --- | --- |
| 方向键 | 移动画布上的白色光标，边界不会越界 |
| Space | 使用当前颜色绘制一个像素 |
| Delete / Backspace | 擦除当前像素，即设为黑色 0 |
| `[` / `]` | 切换上一种 / 下一种颜色，循环经过 0～F |
| U | 单步撤销；再次按下可重做 |
| C | 清空画布；需要 Y 确认，N 或 Esc 取消 |
| S 存档 | 打开六档存档界面，选择 save1～save6 保存 |
| L 读档 | 选择已有内容的档位，按 Enter 读取 |
| E | 导出为 `data/SPRITE.INC`，供另一个 MASM 程序使用 |
| Esc | 退出；存在未保存修改时先确认 |

字母按键不区分大小写。坐标与颜色编号以十六进制显示，范围为 `00`～`0F`。右侧小图是去除网格后的实时预览。“未存档”表示当前内容与最近保存 / 读取的画作不同，“无修改”表示一致；初始空白画布显示“无修改”，并不代表磁盘已存在文件。

黑色既是颜色 0，也是擦除后的背景；当前版本不含透明通道。操作、状态和确认提示均为中文。程序内嵌 12 像素点阵字库，Mac 和 Windows 均无需安装额外字体或中文 DOS。底部只显示操作提示，不再展示内部文件名。

## 演示导出结果

先在编辑器里绘画并按 **E** 导出，再从终端执行：

```sh
python3 tools/project.py preview
```


导出格式示意：

```asm
SPRITE_WIDTH EQU 16
SPRITE_HEIGHT EQU 16
sprite_pixels LABEL BYTE
    DB 00h, 00h, 04h, 0Fh ; 每行实际包含 16 个字节，共 16 行
```

## 原生文件格式与保存保护

每个 `.PIX` 存档固定为 **264 字节**，采用从左到右、从上到下的行优先顺序。

| 偏移 | 长度 | 内容 |
| --- | --- | --- |
| 0 | 4 | ASCII 标识 `PXL1` |
| 4 | 1 | 宽度 16 |
| 5 | 1 | 高度 16 |
| 6 | 2 | 保留字节，必须为 0 |
| 8 | 256 | 每像素一个字节，值为 0～15 |

读取时先在临时缓冲区检查文件长度、完整文件头和所有颜色。不存在、损坏、截断或含多余数据的文件会被拒绝，当前画作和撤销记录保留。

固定六个档位 `save1`～`save6`，分别对应 `data/SAVE1.PIX`～`data/SAVE6.PIX`。每个档位存放一张画作。

- 按 S 打开存档界面，用上下方向键或数字 1～6 选择，Enter 保存，Esc 返回。已有内容的档位需要 Y 确认覆盖，N 或 Esc 取消。
- 按 L 打开读档界面，用相同方式选择并按 Enter。空档会提示“这个档位是空的”，不会丢弃当前画作；有未存档修改时，在读取已有档位前先确认。
- Home/End 跳到第一个/最后一个档位。六个档位始终显示，无需翻页。

覆盖时先独占创建同档位的 `.TMP` 文件，完整写入并关闭后，才把旧 `.PIX` 改名为 `.BAK`，再将新文件安装到原档位。写入失败保留原存档，替换失败会尝试还原备份，只有成功完成后才将画作标记为“无修改”。`.BAK` 保存被覆盖的上一版；同名 `.TMP` 已存在时会停止保存，避免干扰未完成的写入。异常退出后可在关闭所有编辑器窗口的情况下检查临时文件与备份。

此前的 `ART.PIX` 和日期目录会保留在文件夹中，新界面不再列出时间存档。想继续使用旧画作，可在关闭程序后把选中的旧 `.PIX` 文件复制到一个空档位对应的 `SAVE1.PIX`～`SAVE6.PIX`；文件格式相同，无需转换。

## 代码结构

```text
src/
  PIXEL.ASM       程序入口、显示模式切换、键盘事件循环
  STATE.INC       画布、保存快照、撤销快照、文件缓冲区
  CORE.INC        光标移动、像素修改、撤销、修改状态比较
  FILES.INC       DOS 文件操作、格式检查、DB 文本导出
  SAVES.INC       六档状态、固定文件名、覆盖保护与失败回退
  INPUT.INC       快捷键和 Y/N 确认状态机
  UIDATA.INC      界面文字及界面状态
  FONT.INC        内嵌中文及 ASCII 点阵，运行时无需字体文件
  DRAW.INC        VGA 绘制、调色板和实时预览
examples/
  DEMO.ASM        独立消费导出数据的示例程序
tests/
  CORETEST.ASM    编辑逻辑测试
  FILETEST.ASM    文件往返、损坏文件与写入失败测试
  SAVETEST.ASM    六档独立保存、授权覆盖、写入失败与替换回退测试
  UITEST.ASM      键盘状态机和真实显存结果测试
tools/
  project.py      本地构建、测试、启动和导出预览工具
  build_font.py   可选的开发工具，重新生成点阵和中文字符串
ui/
  zh-CN.json      中文界面文案源文件
licenses/
  FONT-*.txt      字库及其上游许可证
```


## 编译与测试

```sh
python3 tools/project.py build
python3 tools/project.py test
```

也可以分别运行 `test core`、`test files`、`test saves`、`test ui`。测试会在真正的 DOSBox-X 内用 MASM 编译并执行汇编测试程序，不用 Python 重写应用算法。文件测试还会临时挂接 DOS 写入中断，模拟第二次写入时磁盘空间不足，并检查旧存档仍能读取；中断向量在断言前恢复。

编译日志和各组测试结果保存在 `build/`。文件测试用 Python 逐字节验证 264 字节原生文件及导出的 256 个 DB 数值。界面测试检查显存中的实际颜色，并验证绘制没有越过 64000 字节的可见帧缓冲区；另包含点阵逐像素验证、右下角裁剪以及中英文混排定位测试。

## 界面字库

字形来自 [Fusion Pixel Font 2026.10.25](https://github.com/TakWolf/fusion-pixel-font/releases/tag/2026.10.25) 的 12px monospaced zh_hans 版本，采用 OFL 授权，许可证随项目和 Windows 包附带。程序只嵌入界面所需字形，ASCII 宽 6 像素、汉字宽 12 像素，每个字形存储为 12 行 16 位掩码。

普通 MASM 编译直接使用已生成的 `FONT.INC` 和 `UIDATA.INC`，不需要字体文件或字体处理工具。若开发时修改 `ui/zh-CN.json`，可用 Pillow 和对应字体文件执行 `python3 tools/build_font.py 字体文件路径` 重新生成。这是可选的开发流程，不参与应用运行。

若在 Windows / 原生 DOS 环境中编译，将 `src/` 内所有文件放到同一个 DOS 目录，然后运行：

```dos
masm PIXEL.ASM,PIXEL.OBJ,PIXEL.LST;
link PIXEL.OBJ,PIXEL.EXE,NUL;
PIXEL.EXE
```

本版本每次编辑一张 16×16 画布，支持六个固定档位和单步撤销。后续可以扩展多帧动画、填充工具、更多撤销层或 RLE 压缩；当前代码已经构成可运行的独立课程项目。
