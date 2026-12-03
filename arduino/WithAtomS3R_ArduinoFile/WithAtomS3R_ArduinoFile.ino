
#include <M5Unified.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <TJpg_Decoder.h>

// Wi-Fi設定
const char* ssid = "";
const char* password = "";

// MacのIPアドレス
const char* serverIP = "";

// 動画・通信設定
const int FPS = 10;
const unsigned long FRAME_INTERVAL = 1000 / FPS;

// JPEG用バッファ（毎回確保しない）
const size_t JPEG_BUFFER_SIZE = 60000;
uint8_t jpgBuffer[JPEG_BUFFER_SIZE];

// 再生状態
bool isPaused = false;
unsigned long lastFrameTime = 0;

// JPEG描画コールバック
bool jpegDraw(
  int16_t x,
  int16_t y,
  uint16_t w,
  uint16_t h,
  uint16_t* data
) {
  M5.Display.pushImage(x, y, w, h, data);
  return true;
}


void setup() {

  auto cfg = M5.config();
  M5.begin(cfg);

  M5.Display.setRotation(0);
  M5.Display.fillScreen(TFT_BLACK);

  TJpgDec.setCallback(jpegDraw);
  TJpgDec.setJpgScale(1);

  M5.Display.setTextColor(TFT_WHITE);
  M5.Display.setTextSize(1);
  M5.Display.setCursor(5, 55);
  M5.Display.println("Connecting...");

  WiFi.begin(ssid, password);

  unsigned long startTime = millis();

  while (WiFi.status() != WL_CONNECTED) {

    M5.update();

    if (millis() - startTime > 20000) {
      M5.Display.fillScreen(TFT_BLACK);
      M5.Display.setCursor(5, 55);
      M5.Display.println("WiFi Failed");
      return;
    }

    delay(100);
  }

  M5.Display.fillScreen(TFT_BLACK);
  M5.Display.setCursor(5, 55);
  M5.Display.println("WiFi Connected");

  delay(500);
}


void loop() {

  M5.update();

  // ボタンAで停止・再開
  if (M5.BtnA.wasPressed()) {
    isPaused = !isPaused;
  }

  // 停止中は最後の画像を保持
  if (isPaused) {
    delay(5);
    return;
  }

  // Wi-Fiが切れていたら再接続
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.reconnect();
    delay(10);
    return;
  }

  // 10fpsに制限
  unsigned long now = millis();

  if (now - lastFrameTime < FRAME_INTERVAL) {
    delay(1);
    return;
  }

  lastFrameTime = now;

  // 最新画像を取得
  String url =
    "http://" + String(serverIP) +
    ":8000/live.jpg";

  HTTPClient http;
  http.setTimeout(1500);

  if (!http.begin(url)) {
    return;
  }

  int response = http.GET();

  if (response == HTTP_CODE_OK) {

    int contentLength = http.getSize();

    if (contentLength > 0 &&
        contentLength <= (int)JPEG_BUFFER_SIZE) {

      WiFiClient* stream = http.getStreamPtr();

      size_t received =
        stream->readBytes(jpgBuffer, contentLength);

      if (received == (size_t)contentLength) {

        TJpgDec.drawJpg(
          0,
          0,
          jpgBuffer,
          received
        );
      }
    }
  }

  http.end();

  delay(1);
}
