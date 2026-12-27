# 一盆晴雨 · PlantLab

基于 STM32F429 的双屏电子盆栽。DHT11 测量空气温湿度，4.3 英寸 RGB LCD 显示彩色像素花园，128×64 OLED 独立显示植物、读数和生长进度。支持按键、触摸、红外遥控和局域网浇水。

![六种场景预览：向日葵、仙人掌、樱花、干燥、历史曲线、遥控指南](docs/preview.png)

上图由同一份固件绘图代码在电脑上生成。下图是通过 ST-Link 从实机读回的屏幕缓冲区：

| LCD | OLED |
| --- | --- |
| ![LCD](docs/lcd-live.png) | ![OLED](docs/oled-live.png) |

## 快速体验

下载 [浏览器交互原型](docs/demo.html)，在本地浏览器打开即可拖动温湿度滑块。它模拟早期单色屏方案，不读取开发板数据。完整彩色界面在 `USER/scene.c` 中实现。

## 构建固件

本仓库公开应用层源码、测试和图形生成工具。配套课程例程包含仅限学习使用的驱动，需从你有权使用的阿波罗 STM32F429 HAL 实验资料中本地导入。导入脚本不下载文件、不改原压缩包。

1. 使用 Windows、Python 3.11 或更新版本、Keil µVision 5、ARM Compiler 5、Keil.STM32F4xx_DFP 2.9.0。建议克隆到纯英文路径。图形脚本使用 Windows 本机的微软雅黑粗体 `msyhbd.ttc` 和 Consolas 粗体 `consolab.ttf`。
2. 将 `实验4.zip`（OLED 显示）、`实验5.zip`（电容触摸）、`实验6.zip`（DHT11 与 IIC）、`实验10.zip`（网络通信）放在同一目录。压缩包内部需要保留课程原始目录名，所用模块见 [导入脚本](tools/prepare.py)。
3. 在仓库根目录用 PowerShell 执行：

```powershell
python -m pip install Pillow
python tools/prepare.py
```

默认在当前用户的 Downloads 目录寻找压缩包。也可用 `python tools/prepare.py D:\CourseZips` 指定目录。脚本会导入本地依赖、生成 `USER/assets.h` 并核对工程文件。若提示驱动版本不匹配，请先核对课程压缩包。

4. 打开 [PlantLab.uvprojx](USER/PlantLab.uvprojx)，选 `PlantLab` 目标，按 F7 编译。固件生成在 `OBJ/PlantLab.hex`。烧录使用 ST-Link、SW 接口，建议时钟 1 MHz。调试器序列号和个人 IDE 配置未入库。

## 接线与操作

先断电。RGB LCD 接 TFTLCD，OLED 采用 8080 并口接 P7，靠板角对齐，留空 PWDN/XCLK 一列。摄像头和 SD 卡与 OLED 共用部分引脚，使用此工程时取下。DHT11 四脚接 U10，网孔面朝板外；P11 短接 ADC 与 TPAD，开机时手指离开触摸区。

| 按键 | 短按 | 长按约 0.85 秒 |
| --- | --- | --- |
| KEY0 | 浇水，TPAD 同效 | 施肥 |
| KEY1 | 实测看曲线，演示换天气，子页返回 | 切换植物 |
| KEY2 | 切换实测与演示 | 自动 / 白天 / 夜晚 |
| WK_UP | 实测保存，演示重播种 | 启动网页服务 |

红外遥控：Logo 开关帮助页；1 浇水，2 切换植物，3 施肥，4 趋势图，5 昼夜，6 模式，0 开启网页。电脑有线网卡直连配置为 `192.168.1.10/24`，开启服务后用浏览器访问 `http://192.168.1.30/`。该服务供实验局域网使用，默认关闭。

## 生长规则

每 3 秒采样一次，最近 60 次记录绘制为曲线。实测与演示分开计数。水分是模拟值，不是土壤湿度。实测每 10 秒、演示每秒更新一次。环境合适且水分至少 20 时，生长值增加 3，施肥后六次有效生长每次增加 5；环境不适时每次减少 4。生长值达到 85 开花。未收到有效读数时冻结实测生长。

| 植物 | 温度 | 相对湿度 |
| --- | --- | --- |
| 向日葵 | 18–30 °C | 40–75% |
| 仙人掌 | 15–38 °C | 15–65% |
| 樱花树 | 12–26 °C | 45–80% |

这些阈值只用于教学模拟。手动存档使用 AT24C02 地址 192–207。没有可用的 LSE 实时时钟时，时钟显示从编译时间开始累计。

## 代码与测试

- [主循环](USER/main.c) · [状态与生长](USER/garden.c) · [传感器时序](drivers/dht11_timing.inc)
- [LCD 渲染](USER/scene.c) · [OLED 绘制](USER/display.c) · [图形生成](art/generate.py)
- [红外输入](USER/remote.c) · [网页服务](USER/plant_web.c) · [板级适配](USER/board.c)

仅做电脑端测试不需要课程压缩包。安装 Pillow，使用上述 Windows 字体并运行：

```powershell
python art/generate.py
gcc -std=c99 -DHOST_PREVIEW -IUSER USER/garden.c USER/scene.c tests/garden_test.c -o garden_test.exe
.\garden_test.exe
gcc -std=c99 -DHOST_PREVIEW -IUSER USER/garden.c USER/scene.c tests/upgrade_test.c -o upgrade_test.exe
.\upgrade_test.exe
```
