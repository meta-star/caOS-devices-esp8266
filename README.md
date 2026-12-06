# caOS-devices-esp8266

caOS 的 ESP8266 裝置端韌體，以 ESP-IDF（C）打造。

> 適用於 ESP8266 晶片的 caOS 智慧裝置韌體 —— 開機後自動開啟 Wi-Fi AP 供手機配對，配對完成後連線上層路由器，並透過 caOS 雲端 API 輪詢裝置狀態、接收 ON/OFF 控制指令來驅動 Relay GPIO。

## 系統架構

```
app_main()
  │
  ├─ 1. nvs_flash_init()          初始化非揮發儲存
  ├─ 2. wifi_ap_start()            開啟 SoftAP 熱點（SSID: caOS-Device_<MAC>）
  ├─ 3. setup_server_start()       啟動 HTTP 配對伺服器（192.168.4.1）
  │     ├─ GET  /                  配對表單頁面
  │     └─ POST /provision         接收 Wi-Fi 憑證，存入 NVS，觸發 STA 連線
  └─ 4. 若 NVS 中已有憑證 → wifi_sta_connect() → caos_client_start_polling()
                                              │
                                              └─ 每 5 秒輪詢雲端 API
                                                 解析 JSON {"message":"ON"/"OFF"}
                                                 驅動 Relay GPIO
```

## 主要模組

| 模組 | 檔案 | 說明 |
|------|------|------|
| 進入點 | `main/init_main.c` | 開機流程協調 |
| Wi-Fi AP | `main/wifi_ap.c/.h` | SoftAP 熱點，SSID 含 MAC，密碼可由 sdkconfig 設定 |
| Wi-Fi STA | `main/wifi_sta.c/.h` | 連線上層路由器，憑證從 NVS 讀取 |
| 配對伺服器 | `main/setup_server.c/.h` | AP 上的 HTTP 伺服器，接收手機配對請求 |
| 雲端客戶端 | `main/caos_client.c/.h` | 輪詢雲端 API，解析 JSON，控制 Relay GPIO |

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

組態設定（Wi-Fi AP 密碼、API 端點、GPIO 等）：

```sh
make menuconfig  # 選擇 caOS Device Configuration
```

燒錄到裝置：

```sh
make flash      # 或 idf.py -p /dev/ttyUSB0 flash
```

監看輸出：

```sh
make monitor    # 或 idf.py -p /dev/ttyUSB0 monitor
```

## 裝置配對流程

1. 裝置開機後建立 Wi-Fi熱點 `caOS-Device_XXXXXX`（XXXXXX 為 MAC 位址）
2. 手機連線到該熱點，瀏覽器開啟 `http://192.168.4.1/`
3. 在表單輸入家中 Wi-Fi 的 SSID 與密碼，送出
4. 裝置將憑證存入 NVS，自動連線上層路由器並開始輪詢雲端

## 授權

caOS-devices-esp8266 以 [MIT License](LICENSE) 授權。

> (c) 2022 [Star Inc.](https://starinc.xyz)
