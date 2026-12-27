[← 返回项目首页](../README.md) · [接线与操作](guide.md)

# 编译、烧录与测试

从 GitHub 克隆的仓库需要先导入本地课程驱动。如果已经拿到包含 `CORE`、`HALLIB`、`HARDWARE` 以及 `USER/assets.h` 和 `USER/web_page.h` 的完整工程，可以直接跳到[用 Keil 烧录](#用-keil-烧录)。只想检查生长或手势算法，可以跳到[电脑端测试](#电脑端测试)。

## 准备开发环境

项目使用 Windows、Python 3.11 或更新版本、Pillow、Keil µVision 5、ARM Compiler 5 和 `Keil.STM32F4xx_DFP 2.9.0`。建议将仓库放在纯英文路径。生成图形要用到 Windows 字体 `msyhbd.ttc`（微软雅黑粗体）和 `consolab.ttf`（Consolas 粗体）。

课程驱动仅限学习使用，不随仓库分发。请从有权使用的阿波罗 STM32F429 HAL 实验资料中找到以下五个压缩包，放在同一个目录。即使只接一种 P7 模块，也需要完整的驱动，因为同一份固件支持两种接法。

| 文件名 | 导入脚本查找的原始目录 | 用途 |
| --- | --- | --- |
| `实验4.zip` | `OLED显示实验` | OLED 驱动 |
| `实验5.zip` | `实验10 电容触摸按键实验` | TPAD 触摸 |
| `实验6.zip` | `DHT11数字温湿度传感器实验`、`IIC实验` | 启动文件、HAL、DHT11、EEPROM 等 |
| `实验9.zip` | `实验44 照相机实验` | DCMI、OV5640 与 SCCB |
| `实验10.zip` | `网络通信实验` | LAN8720、lwIP 和内存管理 |

保留压缩包里的原始路径。尤其注意 `实验9.zip` 里可能有不止一套摄像头例程，工程使用「实验44 照相机实验」。

## 导入课程文件

在仓库根目录打开 PowerShell。如果压缩包放在当前用户的 `Downloads` 下，执行：

```powershell
python -m pip install Pillow
python tools/prepare.py
```

如果压缩包放在其他目录，将第二行改为 `python tools/prepare.py D:\CourseZips`，路径替换为实际位置。

[prepare.py](../tools/prepare.py) 读取本地压缩包，对导入副本应用时序、网络配置等适配，随后生成 `USER/assets.h` 和 `USER/web_page.h`，检查 Keil 工程引用的文件。它不会修改原压缩包，也不会覆盖与预期内容不同的本地驱动。

| 提示 | 处理方法 |
| --- | --- |
| `FileNotFoundError` | 根据报错里的完整路径检查文件名和压缩包目录。 |
| `missing ...` | 核对压缩包内的目录名，包括数字、空格和中文字符。 |
| `Unexpected driver version` | 课程驱动与适配脚本预期版本不同。先对照 [脚本中的适配项](../tools/prepare.py)。 |
| `Not replacing a changed file` | 目标文件已有改动。先备份自己的改动，或在全新工作目录导入后再比较。 |

## 用 Keil 烧录

1. [断电接好模块](guide.md#硬件接线)，连接 ST-Link 和开发板。
2. 用 µVision 打开 [USER/PlantLab.uvprojx](../USER/PlantLab.uvprojx)，选 `PlantLab` 目标和 ARM Compiler 5。按 `F7` 编译，确认没有错误，生成 `OBJ/PlantLab.hex`。
3. 在 **Options for Target → Debug** 选择 ST-Link，在 **Settings** 中选 `SW`，时钟可从约 1 MHz 开始。调试器序列号和个人 IDE 配置未入库。
4. 执行 **Flash → Download**。校验通过后运行或复位开发板。启动时手移开镜头、U12 和触摸区，等主屏出现约 2 秒。
5. 按 `KEY2` 进入演示。按 `KEY0` 后看到雨滴、虚拟水分增加，即可继续[一分钟演示](../README.md#一分钟演示)。

## 修改网页或像素画

| 修改内容 | 在仓库根目录执行 | 生成文件 |
| --- | --- | --- |
| [网页布局和交互](../web/index.html) | `python web/pack.py` | `USER/web_page.h` |
| [背景、字体和中文词组](../art/generate.py) | `python art/generate.py` | `USER/assets.h` |

生成资源后重新编译并烧录。网页随固件存放在 Flash 中；浏览器打开的地址由板子提供。若页面仍为旧版，请重新开启网页服务并按 `Ctrl + F5`。

## 电脑端测试

在 Windows 上准备 GCC、Python、Pillow 和上面列出的字体即可，不需要开发板、Keil 或课程压缩包。以下命令在仓库根目录执行：

```powershell
python -m pip install Pillow
python art/generate.py
$sources = @('USER/garden.c', 'USER/scene.c', 'USER/interaction.c')
foreach ($case in 'garden_test','upgrade_test','interaction_test') {
    gcc -std=c99 -DHOST_PREVIEW -IUSER @sources "tests/$case.c" -o "$case.exe"
    if ($LASTEXITCODE) { throw "Build failed: $case" }
    & ".\$case.exe"
    if ($LASTEXITCODE) { throw "Test failed: $case" }
}
```

- [garden_test.c](../tests/garden_test.c)：检验生长、缺水、温湿度异常和实测/演示进度隔离。
- [upgrade_test.c](../tests/upgrade_test.c)：检验三种植物的阈值、肥效、历史记录和遥控器解码。
- [interaction_test.c](../tests/interaction_test.c)：用合成图像和加速度序列检验倾斜、摇动、近距、横挥、张掌和防重复触发。输出的 `.raw` 文件为 480×272 RGB565 画面。

合成测试只验证算法对给定输入的反应。镜头朝向、现场光线、传感器遮挡和网线连接需要在[实板上检查](guide.md#故障排查)。
