# caOS-devices-esp8266

caOS 的 ESP8266 裝置端韌體，以 ESP-IDF（C）打造。

>適用於 ESP8266 晶片的 caOS 智慧裝置韌體 —— 提供 Wi-Fi 連線、caOS雲端客戶端與裝置配對伺服器。

caOS-devices-esp8266 是 caOS 生態系中的裝置端系統，燒錄到 ESP8266 後會開啟 Wi-Fi AP 供手機配對（setup server），並透過 caos client 與 caOS-central／雲端 API 保持連線，回報裝置狀態與接收控制指令。

## Prerequisites

需要已安裝並啟用的 **ESP-IDF**（舊版 Make 建置系統，`IDF_PATH` 環境變數需指向 ESP-IDF 目錄），以及 ESP8266 開發板。

```bash
export IDF_PATH=~/esp/esp-idf   # 依實際安裝位置調整
. $IDF_PATH/export.sh
```

## Get Started

建置：

```sh
make            # 或 idf.py build
```

燒錄到裝置：

```sh
make flash      # 或 idf.py -p /dev/ttyUSB0 flash
```

監看輸出：

```sh
make monitor    # 或 idf.py -p /dev/ttyUSB0 monitor
```

## System Architecture

主要專案結構：

```plaintext
├── CMakeLists.txt         (專案設定，project(caOS-devices-esp8266))
├── Makefile               (舊式 Make 入口，PROJECT_NAME := caOS-devices-esp8266)
├── sdkconfig              (ESP-IDF組態)
├── main
│   ├── CMakeLists.txt     (元件註冊)
│   ├── init_main.c        (進入點 app_main：初始化 Wi-Fi AP)
│   ├── wifi_ap.c/.h       (SoftAP 模式：開啟配對熱點)
│   ├── wifi_sta.c/.h      (Station 模式：連線上層路由器)
│   ├── caos_client.c/.h   (caOS 雲端客戶端：裝置狀態 ONLINE/OFFLINE/UNAUTHORIZED 等)
│   └── setup_server.c/.h  (配對伺服器：接收手機配對請求)
└── README.md
```

## Configuration

組態集中在 `sdkconfig`（由 `make menuconfig` 編輯），包含 Wi-Fi 名稱、密碼與 caOS API 端點等設定。

## 授權

caOS-devices-esp8266 以 [MIT License](LICENSE) 授權。

> (c) 2022 [Star Inc.](https://starinc.xyz)
