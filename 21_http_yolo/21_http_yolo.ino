/*
  HUB-8735 Ultra - HTTP MJPEG object detection
  Based on HTTPDisplayJPEGContinuous and 20_bread.
  Uses the built-in YOLOv4-tiny model.
*/

#include "WiFi.h"
#include "StreamIO.h"
#include "VideoStream.h"

#include "NNObjectDetection.h"
#include "VideoStreamOverlay.h"
#include "ObjectClassList.h"
#include "U8g2lib.h"

const uint8_t LED_PIN = 18;
const int PERSON_CLASS_ID = 0;

#define CHANNEL   0
#define CHANNELNN 3

#define NNWIDTH  576
#define NNHEIGHT 320

VideoSetting config(640, 360, 10, VIDEO_JPEG, 1);
VideoSetting configNN(NNWIDTH, NNHEIGHT, 10, VIDEO_RGB, 0);
NNObjectDetection ObjDet;
WiFiServer server(80);

StreamIO videoStreamerNN(1, 1);

char ssid[] = "NMK";
#if __has_include("WiFiPassword.local.h")
#include "WiFiPassword.local.h"
#else
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#endif
char pass[] = WIFI_PASSWORD;
int status = WL_IDLE_STATUS;

IPAddress ip;

U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

void drawStatus(const char *line1, const char *line2 = nullptr,
                const char *line3 = nullptr)
{
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(0, 16, line1);
    if (line2 != nullptr) {
        u8g2.drawStr(0, 34, line2);
    }
    if (line3 != nullptr) {
        u8g2.drawStr(0, 52, line3);
    }
    u8g2.sendBuffer();
}

void drawNetworkInfo()
{
    char ipText[24];

    snprintf(ipText, sizeof(ipText), "IP: %u.%u.%u.%u",
             ip[0], ip[1], ip[2], ip[3]);

    drawStatus("YOLO ready", ipText, "HTTP port 80");
}

void connectWiFi()
{
    while (status != WL_CONNECTED) {
        drawStatus("WiFi connecting...", "SSID: NMK");
        Serial.println("Attempting to connect to WPA SSID: NMK");
        status = WiFi.begin(ssid, pass);
        if (status != WL_CONNECTED) {
            drawStatus("WiFi retrying...", "SSID: NMK");
            delay(2000);
        }
    }

    ip = WiFi.localIP();
    char ipText[24];
    snprintf(ipText, sizeof(ipText), "IP: %u.%u.%u.%u",
             ip[0], ip[1], ip[2], ip[3]);
    drawStatus("WiFi connected", ipText, "Starting camera...");
}

void ODPostProcess(std::vector<ObjectDetectionResult> results);

void setup()
{
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);
    Serial.begin(115200);

    u8g2.setI2CAddress(0x3C * 2);
    u8g2.begin();
    drawStatus("YOLO camera", "Starting...");

    connectWiFi();

    Camera.configVideoChannel(CHANNEL, config);
    Camera.configVideoChannel(CHANNELNN, configNN);
    Camera.videoInit();

    ObjDet.configVideo(configNN);
    ObjDet.setResultCallback(ODPostProcess);
    ObjDet.modelSelect(OBJECT_DETECTION, DEFAULT_YOLOV4TINY, NA_MODEL, NA_MODEL);
    ObjDet.begin();

    Camera.channelBegin(CHANNEL);

    videoStreamerNN.registerInput(Camera.getStream(CHANNELNN));
    videoStreamerNN.setStackSize();
    videoStreamerNN.setTaskPriority();
    videoStreamerNN.registerOutput(ObjDet);
    if (videoStreamerNN.begin() != 0) {
        Serial.println("StreamIO NN link start failed");
    }
    OSD.configVideo(CHANNEL, config);
    OSD.begin();
    Camera.channelBegin(CHANNELNN);
    server.begin();

    drawNetworkInfo();

    Serial.print("MJPEG stream: http://");
    Serial.println(ip);
    Serial.println("YOLO object detection ready");
}

void loop()
{
    WiFiClient client = server.available();
    if (!client) {
        delay(10);
        return;
    }

    unsigned long started = millis();
    bool emptyLine = true;
    while (client.connected() && millis() - started < 2000) {
        if (!client.available()) {
            delay(1);
            continue;
        }
        int c = client.read();
        if (c == '\n' && emptyLine) {
            client.print("HTTP/1.0 200 OK\r\n"
                         "Content-Type: multipart/x-mixed-replace; boundary=frame\r\n"
                         "Cache-Control: no-store\r\nConnection: close\r\n\r\n");
            while (client.connected()) {
                uint32_t address = 0;
                uint32_t length = 0;
                Camera.getImage(CHANNEL, &address, &length);
                if (address && length) {
                    char header[96];
                    int size = snprintf(header, sizeof(header),
                                        "--frame\r\nContent-Type: image/jpeg\r\nContent-Length: %lu\r\n\r\n",
                                        (unsigned long)length);
                    if (client.write((const uint8_t*)header, size) != (size_t)size ||
                        client.write((const uint8_t*)address, length) != length ||
                        client.print("\r\n") != 2) {
                        break;
                    }
                }
                delay(100);
            }
            break;
        }
        if (c == '\n') {
            emptyLine = true;
        } else if (c != '\r') {
            emptyLine = false;
        }
    }
    client.stop();
}

void ODPostProcess(std::vector<ObjectDetectionResult> results)
{
    uint16_t im_h = config.height();
    uint16_t im_w = config.width();
    int objectCount = 0;
    bool personDetected = false;

    OSD.createBitmap(CHANNEL);

    if (!results.empty()) {
        for (size_t i = 0; i < results.size(); i++) {
            int obj_type = results[i].type();
            personDetected |= (obj_type == PERSON_CLASS_ID);
            if (obj_type < 0 || obj_type >= sizeof(itemList) / sizeof(itemList[0]) || !itemList[obj_type].filter) {
                continue;
            }

            objectCount++;
            ObjectDetectionResult item = results[i];
            int xmin = (int)(item.xMin() * im_w);
            int xmax = (int)(item.xMax() * im_w);
            int ymin = (int)(item.yMin() * im_h);
            int ymax = (int)(item.yMax() * im_h);

            printf("%s %d:\t%d %d %d %d\n\r", itemList[obj_type].objectName, objectCount,
                   xmin, xmax, ymin, ymax);
            OSD.drawRect(CHANNEL, xmin, ymin, xmax, ymax, 5, OSD_COLOR_RED);

            char text_str[20];
            snprintf(text_str, sizeof(text_str), "%s %d %d%%",
                     itemList[obj_type].objectName, objectCount, item.score());
            OSD.drawText(CHANNEL, xmin,
                         ymin - OSD.getTextHeight(CHANNEL),
                         text_str, OSD_COLOR_RED);
        }
    }

    digitalWrite(LED_PIN, personDetected ? HIGH : LOW);

    char countText[20];
    snprintf(countText, sizeof(countText), "Objects=%d", objectCount);
    OSD.drawText(CHANNEL, 8, 8, countText, OSD_COLOR_RED);
    OSD.update(CHANNEL);
}
