#include <Arduino.h>
#include <esp_camera.h>

#if defined(USE_USB)
#include "driver/temp_sensor.h"
#else
#include <WiFi.h>
#include <WiFiClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#endif

const char* ssid = "SSID";
const char* password = "password";

#if !defined(USE_USB)
WebServer server(80);
#endif

#define PWDN_GPIO_NUM     -1
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM     10
#define SIOD_GPIO_NUM     40
#define SIOC_GPIO_NUM     39
#define Y9_GPIO_NUM       48
#define Y8_GPIO_NUM       11
#define Y7_GPIO_NUM       12
#define Y6_GPIO_NUM       14
#define Y5_GPIO_NUM       16
#define Y4_GPIO_NUM       18
#define Y3_GPIO_NUM       17
#define Y2_GPIO_NUM       15
#define VSYNC_GPIO_NUM    38
#define HREF_GPIO_NUM     47
#define PCLK_GPIO_NUM     13

#ifndef CAMERA_FRAME_SIZE
#define CAMERA_FRAME_SIZE FRAMESIZE_QVGA
#endif

#if !defined(USE_USB)
static const char* STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=123456789000000000000987654321";
static const char* JPG_BOUNDARY = "--123456789000000000000987654321\r\n";
static const char* JPG_CONTENT_TYPE = "Content-Type: image/jpeg\r\n\r\n";
#else
#define FRAME_MARKER      0xFF
#define FRAME_START       0xD8
#define FRAME_END         0xD9

bool temp_available = false;
int cam_width = 0;
int cam_height = 0;

void initTempSensor() {
    temp_sensor_config_t temp_config = TSENS_CONFIG_DEFAULT();
    esp_err_t ret = temp_sensor_set_config(temp_config);
    if (ret == ESP_OK) {
        ret = temp_sensor_start();
        if (ret == ESP_OK) {
            temp_available = true;
        }
    }
}

float getTemperature() {
    if (!temp_available) return 0.0f;
    float celsius;
    esp_err_t ret = temp_sensor_read_celsius(&celsius);
    if (ret != ESP_OK) return 0.0f;
    return celsius;
}

void getFrameSize(int framesize, int& w, int& h) {
    switch (framesize) {
        case FRAMESIZE_QQVGA:   w = 160; h = 120; break;
        case FRAMESIZE_QVGA:    w = 320; h = 240; break;
        case FRAMESIZE_CIF:     w = 400; h = 296; break;
        case FRAMESIZE_VGA:     w = 640; h = 480; break;
        case FRAMESIZE_SVGA:    w = 800; h = 600; break;
        case FRAMESIZE_XGA:     w = 1024; h = 768; break;
        case FRAMESIZE_HD:      w = 1280; h = 720; break;
        case FRAMESIZE_SXGA:    w = 1280; h = 1024; break;
        case FRAMESIZE_UXGA:    w = 1600; h = 1200; break;
        default:                w = 320; h = 240; break;
    }
}
#endif

bool initCamera() {
    camera_config_t config;
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;
    config.pin_d0 = Y2_GPIO_NUM;
    config.pin_d1 = Y3_GPIO_NUM;
    config.pin_d2 = Y4_GPIO_NUM;
    config.pin_d3 = Y5_GPIO_NUM;
    config.pin_d4 = Y6_GPIO_NUM;
    config.pin_d5 = Y7_GPIO_NUM;
    config.pin_d6 = Y8_GPIO_NUM;
    config.pin_d7 = Y9_GPIO_NUM;
    config.pin_xclk = XCLK_GPIO_NUM;
    config.pin_pclk = PCLK_GPIO_NUM;
    config.pin_vsync = VSYNC_GPIO_NUM;
    config.pin_href = HREF_GPIO_NUM;
    config.pin_sccb_sda = SIOD_GPIO_NUM;
    config.pin_sccb_scl = SIOC_GPIO_NUM;
    config.pin_pwdn = PWDN_GPIO_NUM;
    config.pin_reset = RESET_GPIO_NUM;
    config.xclk_freq_hz = 10000000;
    config.frame_size = CAMERA_FRAME_SIZE;
    config.pixel_format = PIXFORMAT_JPEG;
    config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
    config.fb_location = CAMERA_FB_IN_DRAM;
    config.jpeg_quality = 12;
    config.fb_count = 1;

    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        Serial.printf("Camera init failed with error 0x%x\n", err);
        return false;
    }

    sensor_t* s = esp_camera_sensor_get();
    if (s == NULL) {
        Serial.println("Failed to get camera sensor");
        return false;
    }

    Serial.println("Camera sensor detected");
    s->set_framesize(s, CAMERA_FRAME_SIZE);
    s->set_quality(s, 10);

#if defined(USE_USB)
    getFrameSize(s->status.framesize, cam_width, cam_height);
    Serial.printf("Resolution: %dx%d @ 10 FPS\n", cam_width, cam_height);
#endif

    return true;
}

#if defined(USE_USB)

unsigned long last_temp_read = 0;
float cached_temp = 0.0f;

void sendFrameOverUSB() {
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
        return;
    }

    unsigned long now = millis();
    if (now - last_temp_read > 1000) {
        cached_temp = getTemperature();
        last_temp_read = now;
    }

    float temp = cached_temp;
    uint16_t temp_raw = (uint16_t)(temp * 10);
    uint16_t jpeg_len = (uint16_t)fb->len;

    Serial.write(FRAME_MARKER);
    Serial.write(FRAME_START);
    Serial.write((uint8_t)(cam_width & 0xFF));
    Serial.write((uint8_t)((cam_width >> 8) & 0xFF));
    Serial.write((uint8_t)(cam_height & 0xFF));
    Serial.write((uint8_t)((cam_height >> 8) & 0xFF));
    Serial.write((uint8_t)(temp_raw & 0xFF));
    Serial.write((uint8_t)((temp_raw >> 8) & 0xFF));
    Serial.write((uint8_t)(jpeg_len & 0xFF));
    Serial.write((uint8_t)((jpeg_len >> 8) & 0xFF));
    Serial.write(fb->buf, fb->len);
    Serial.write(FRAME_MARKER);
    Serial.write(FRAME_END);
    Serial.flush();

    esp_camera_fb_return(fb);
}

#else

void handleRoot() {
    String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'>"
                  "<meta name='viewport' content='width=device-width,initial-scale=1'>"
                  "<title>ESP32S3 Camera Stream</title>"
                  "<style>body{margin:0;padding:20px;font-family:Arial;background:#1a1a1a;color:#fff;text-align:center}"
                  "h1{color:#4CAF50}img{max-width:100%;height:auto;border:2px solid #4CAF50;border-radius:8px}</style>"
                  "</head><body><h1>ESP32S3 Camera Stream</h1>"
                  "<img src='/stream' alt='Camera Stream'>"
                  "</body></html>";
    server.send(200, "text/html", html);
}

void handleStream() {
    WiFiClient client = server.client();
    if (!client) return;

    String response = "HTTP/1.1 200 OK\r\n";
    response += "Content-Type: " + String(STREAM_CONTENT_TYPE) + "\r\n";
    response += "Access-Control-Allow-Origin: *\r\n\r\n";
    client.print(response);

    while (client.connected()) {
        camera_fb_t* fb = esp_camera_fb_get();
        if (!fb) {
            delay(100);
            continue;
        }

        client.print(JPG_BOUNDARY);
        client.print(JPG_CONTENT_TYPE);
        client.write(fb->buf, fb->len);
        client.print("\r\n");

        esp_camera_fb_return(fb);
        delay(10);
    }
}

void handleNotFound() {
    server.send(404, "text/plain", "404: Not found");
}

#endif

void setup() {
    Serial.begin(115200);
    while (!Serial) {
        ;
    }
    delay(2000);

    Serial.println("\n=== ESP32S3 Camera Stream ===");
#if defined(USE_USB)
    Serial.println("Mode: USB Serial Streaming");
    Serial.println("Use scripts/viewer.py on PC");
#else
    Serial.println("Mode: WiFi HTTP Streaming");
#endif

    if (!psramFound()) {
        Serial.println("PSRAM not found!");
    } else {
        Serial.println("PSRAM found");
    }

    delay(500);
    Serial.println("Initializing camera...");
    if (!initCamera()) {
        Serial.println("Failed to initialize camera");
        while (1) delay(1000);
    }
    Serial.println("Camera initialized successfully");

#if defined(USE_USB)
    initTempSensor();
    if (temp_available) {
        Serial.println("Temperature sensor ready");
    } else {
        Serial.println("Temperature sensor not available");
    }
    Serial.println("USB streaming ready");
#else
    WiFi.begin(ssid, password);
    Serial.print("Connecting to WiFi");
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nWiFi connected");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());

    if (MDNS.begin("esp32s3-camera")) {
        Serial.println("MDNS: http://esp32s3-camera.local");
    }

    server.on("/", handleRoot);
    server.on("/stream", handleStream);
    server.onNotFound(handleNotFound);
    server.begin();
    Serial.println("HTTP server started");
    Serial.print("Open browser at http://");
    Serial.println(WiFi.localIP());
#endif
}

void loop() {
#if defined(USE_USB)
    sendFrameOverUSB();
    delay(50);  // 20 FPS
#else
    server.handleClient();
    delay(2);
#endif
}
