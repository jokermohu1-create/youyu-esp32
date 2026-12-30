# 编译和测试

只想体验时，解压项目后直接打开根目录的 `index.html` 或 `phone.html`。以下操作用于修改源码后重建，命令均从项目根目录的 PowerShell 7 运行。

## 网页与画板

本次使用 Node.js 24.19.0、Zig 0.13.0 和 MinGW g++ 6.3.0。将 Node 和 g++ 加入 PATH。若 Zig 没有放在脚本默认位置，把下面的路径换成实际位置。

```powershell
$env:ZIG = 'C:\tools\zig\zig.exe'
node tools/build-preview.mjs
node tools/build-phone-preview.mjs
./tools/test.ps1
```

第一步将 [C++ 浏览器接口](../web/bridge.cpp)与鱼缸逻辑编译成 WebAssembly，写入 `index.html` 和 `web/preview.html`。第二步复用这个模块与固件的手机界面生成 `phone.html`。两个入口都可以断网打开。若浏览器限制本地打开 HTML，可运行 `node tools/serve-preview.mjs`，再访问 `http://127.0.0.1:53240/`。

**把自绘鱼带到开发板**　在画板中点「导出开发板图案」。先备份 [fish_art.h](../firmware/CyberTank/fish_art.h)，再用导出的同名文件替换并重新编译。网页保存的鱼只留在当前浏览器，导出文件不会自动改写设备。想恢复内置图案，换回原文件再编译即可。

## ESP32-S3 固件

本次使用 Arduino CLI 1.5.1。把 `arduino-cli.exe` 放到 PATH，或给脚本传入 `-Cli` 和文件完整路径。首次运行使用 `-Setup` 下载依赖并编译，之后省去这个参数。

```powershell
./tools/build-firmware.ps1 -ProfileName ili9341 -Phone -Setup
./tools/build-firmware.ps1 -ProfileName ili9341 -Phone
./tools/build-firmware.ps1 -ProfileName ili9341
```

- 前两行构建带手机遥控的版本，最后一行构建串口控制版。目标为 ESP32-S3，16 MB QIO 闪存、OPI PSRAM 和 3 MB 应用分区。配置 `ili9341` 对应 `TANK_PROFILE=3`。历史配置 `screen` 只适用于 ST7789。
- 依赖由[脚本](../tools/build-firmware.ps1)锁定为 esp32:esp32 2.0.17、Adafruit BusIO 1.17.2、Adafruit GFX Library 1.12.1、Adafruit ILI9341 1.7.1 和 Adafruit ST7735 and ST7789 Library 1.11.0。二维码功能来自 ESP32 板包。
- 产物分别位于 `%LOCALAPPDATA%\CyberTankToolchain\build-youyu-public-ili9341-phone` 和 `build-youyu-public-ili9341`。脚本到编译为止。若只看到串口诊断信息，先确认没有使用默认的 `bare` 配置。

## 浏览器回归

Windows 测试环境使用 Python 3.13、Edge、Playwright 1.65.2、NumPy 2.5.2 和 opencv-python-headless 5.1.0.95。先重建两个页面，再运行以下命令。

```powershell
python -m pip install playwright numpy opencv-python-headless
python tests/desk-browser.py
python tests/school-browser.py
python tests/tide-browser.py
python tests/phone-browser.py
```

手机测试用本地 C++ 程序和模拟请求验证遥控命令，以合成数据测试二维码。整个过程不需要连接实物。

## 外壳模型

原始打印模型在 [hardware/P04](../hardware/P04/)。要改尺寸，请保留原件，修改 [source](../hardware/P04/source/) 下的 `尺寸.json` 后在该目录中重建。源码会在 `source` 内输出独立的打印文件、走线路径和检查结果。

```powershell
Set-Location hardware/P04/source
python -m pip install numpy==2.5.2 scipy==1.18.1 trimesh==5.2.5 manifold3d==4.0.0
python wires.py
python design.py
python check_wire.py
python fit.py
```

先生成走线，再生成零件，最后检查线束和试架。修改尺寸后需重新生成走线，并重新试配实物。

## 本次验证记录

| 项目 | 公开版结果 |
| --- | --- |
| C++ 与网页 | 通过 100 次场景切换、16 种视图变换、自绘鱼导出和投喂测试 |
| 浏览器 | 四组脚本通过，包含窄屏、拖动引鱼、演示中断、跨场景专注和模拟断线重连 |
| ILI9341 编译 | 手机版程序 824,469 字节，普通版 341,713 字节。使用已装依赖，未重新下载板包 |
| 结构 | 三盘 3MF 解包后的模型与重建结果逐项一致，走线与试架几何检查通过 |
| 实机 | 公开分支未烧录。历史样机结果和接线见[硬件说明](./hardware.md) |
