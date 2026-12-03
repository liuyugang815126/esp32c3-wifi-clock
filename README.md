# esp32c3-wifi-clock

ESP32-C3 + 0.96" SSD1306 中文 WiFi 时钟（Arduino，24 小时制，东八区，底部显示「12月3日 星期四」）。

源于 Abaymelethil/rolling-digit-wifi-clock-esp32（MIT License）。

每次 push 会由 GitHub Actions 自动编译，并在 Releases 里生成：

- `ClockCN_merged.bin` —— 单文件，刷到 0x0
- `ClockCN.ino.bin` / `.bootloader.bin` / `.partitions.bin` —— 分开刷（0x10000 / 0x0 / 0x8000，另需 boot_app0.bin 到 0xe000）

接线：SDA=GPIO8，SCL=GPIO9，VCC=3.3V。
