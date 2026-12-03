# esp32c3-wifi-clock

ESP32-C3 + 0.96" SSD1306 中文 WiFi 时钟（Arduino，24 小时制，东八区，底部显示「12月3日 星期四」）。

源于 Abaymelethil/rolling-digit-wifi-clock-esp32（MIT License）。

每次 push 由 GitHub Actions 编译，Releases 里提供 bin；构建日志自动提交为 `compile.log`。

刷机（Flash Download Tool）：

| 文件 | 地址 |
|---|---|
| ClockCN.ino.bootloader.bin | 0x0 |
| ClockCN.ino.partitions.bin | 0x8000 |
| boot_app0.bin（在 arduino 核心 tools/partitions 里） | 0xE000 |
| ClockCN.ino.bin | 0x10000 |

接线：SDA=GPIO8，SCL=GPIO9，VCC=3.3V。
