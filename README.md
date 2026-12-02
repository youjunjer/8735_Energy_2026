# 115 智慧節能

以 HUB-8735 Ultra 為主的 Arduino 實作專案，從環境感測、OLED 顯示與網路資料傳輸，延伸到攝影機串流、物件辨識及 LED 控制。

## 範例

| 範例 | 功能 |
| --- | --- |
| [01_led](01_led/) | IO18 LED 亮 2 秒、熄 3 秒，每 5 秒循環一次。 |
| [09_oled_dht_led_beep](09_oled_dht_led_beep/) | 顯示溫濕度，透過三色 LED 與蜂鳴器提示異常。 |
| [11_wifi_oled_aqi_dht](11_wifi_oled_aqi_dht/) | 以 OLED 輪播溫濕度與中壢測站的 AQI、PM2.5。 |
| [12_thingspeak](12_thingspeak/) 與 [13_mqtt](13_mqtt/) | 示範以 ThingSpeak 或 MQTT 傳送感測資料。 |
| [14_rtsp](14_rtsp/) 與 [17_face_sg90](17_face_sg90/) | 示範 RTSP 串流、人臉辨識與 SG90 控制。 |
| [18_yolo](18_yolo/) 與 [19_yolo_person](19_yolo_person/) | 示範物件偵測，以及只標記人物並顯示人數。 |
| [20_bread](20_bread/) | 從 microSD 載入自製 YOLOv7-tiny，辨識六種麵包並用 RTSP 顯示結果。信心門檻為 20%。 |
| [21_http_yolo](21_http_yolo/) | 使用內建 YOLOv4-tiny 及 COCO 類別，透過 HTTP 提供動態 JPEG。偵測到至少一人時點亮 IO18，沒有偵測到人時熄燈。 |

## 設定與燒錄

1. 在 Arduino IDE 安裝 ideasHatch AmebaPro2 板卡核心（本專案使用 `4.0.15-Release`），選取 **HUB-8735 Ultra** 及實際的 USB 序列埠。
2. 開啟欲執行的範例。使用 OLED 的範例需要 **U8g2** 函式庫。
3. 編譯 `20_bread` 或 `21_http_yolo` 前，在各自的草稿資料夾建立 `WiFiPassword.local.h`，填入下方設定。若使用其他 Wi-Fi，請在草稿內修改 `ssid`。Git 會忽略這個本機密碼檔。
4. 在 **工具 → Load NN Model Source** 設定模型來源。`20_bread` 選 **SD Card**，並將自行轉換的 Realtek `.nb` 模型存到 microSD 根目錄下的 `NN_MDL/yolov7_tiny.nb`。`21_http_yolo` 選 **Flash**。
5. 上傳程式。執行 `21_http_yolo` 時，在同一個區域網路的瀏覽器開啟 `http://<開發板 IP>/`。板端 IP 會顯示在 OLED 和 115200 baud 序列監控視窗。

```cpp
#define WIFI_PASSWORD "填入你的 Wi-Fi 密碼"
```

IO18 的外接 LED 請串接限流電阻並接到 GND。`01_led` 和 `21_http_yolo` 都以高電位點亮 LED。

電腦端的麵包模型訓練、相容性補丁與 webcam 測試見 [YOLOv7 訓練指南](yolo-training/README.md)。

進一步的硬體與操作資訊見 [交接紀錄](HANDOFF.md)，各版功能見 [變更紀錄](CHANGELOG.md)。
