#include <esp_now.h>
#include <WiFi.h>
#include <HardwareSerial.h>
#include <ArduinoQueue.h>
#include <U8g2lib.h>

HardwareSerial LoRaSerial(2);
U8G2_ST7920_128X64_F_SW_SPI u8g2(U8G2_R0, /* clock=*/18, /* data=*/23, /* CS=*/5, /* reset=*/22);
ArduinoQueue<String> dataQueue(10);  // Maksimal 10 data dalam antrian

const int buzzer = 12;

// Struktur data
typedef struct struct_message {
  int id;
  int a;    // suhu
  int b;    // kelembaban
  float c;  // NH3
} struct_message;

struct_message dataFromSenders[3];
struct_message previousData[3];

void u8g2_prepare() {
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.setFontRefHeightExtendedText();
  u8g2.setDrawColor(1);
  u8g2.setFontPosTop();
  u8g2.setFontDirection(0);
}

// ✅ Callback untuk menerima data — versi baru & lama disatukan
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
void OnDataRecv(const esp_now_recv_info *recv_info, const uint8_t *incomingData, int len)
#else
void OnDataRecv(const uint8_t *mac_addr, const uint8_t *incomingData, int len)
#endif
{
  struct_message receivedData;
  memcpy(&receivedData, incomingData, sizeof(receivedData));

  // Cetak MAC pengirim
  char macStr[18];
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
  const uint8_t *addr = recv_info->src_addr;
#else
  const uint8_t *addr = mac_addr;
#endif
  snprintf(macStr, sizeof(macStr), "%02X:%02X:%02X:%02X:%02X:%02X",
           addr[0], addr[1], addr[2], addr[3], addr[4], addr[5]);
  Serial.print("Received from: ");
  Serial.println(macStr);

  int index = receivedData.id - 1;
  if (index >= 0 && index < 3) {
    dataFromSenders[index] = receivedData;
  }

  Serial.printf("Node %d | Suhu: %d°C | Kelembaban: %d%% | NH3: %.2f\n",
                receivedData.id, receivedData.a, receivedData.b, receivedData.c);

  // Tambahkan ke antrean untuk dikirim ke LoRa
  String loRaData = String(receivedData.id) + "," + String(receivedData.a) + "," + String(receivedData.b) + "," + String(receivedData.c);
  dataQueue.enqueue(loRaData);

  Serial.print("Data added to queue: ");
  Serial.println(loRaData);
}

void setup() {
  Serial.begin(9600);
  u8g2.begin();
  u8g2_prepare();
  LoRaSerial.begin(9600, SERIAL_8N1, 16, 17);

  WiFi.mode(WIFI_STA);

  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  esp_now_register_recv_cb(OnDataRecv);

  pinMode(buzzer, OUTPUT);
  digitalWrite(buzzer, LOW);
}

void draw() {
  u8g2.clearBuffer();
  u8g2_prepare();

  u8g2.drawStr(0, 15, "Node1:");
  u8g2.drawStr(0, 30, "Node2:");
  u8g2.drawStr(0, 45, "Node3:");
  u8g2.drawStr(35, 0, "T(C)");
  u8g2.drawStr(65, 0, "K(%)");
  u8g2.drawStr(95, 0, "NH3");

  bool alarm = false;
  for (int i = 0; i < 3; ++i) {
    u8g2.setCursor(36, 15 + i * 15);
    u8g2.print(dataFromSenders[i].a);
    u8g2.setCursor(66, 15 + i * 15);
    u8g2.print(dataFromSenders[i].b);
    u8g2.setCursor(96, 15 + i * 15);
    u8g2.print(dataFromSenders[i].c);

    if (dataFromSenders[i].c > 5) alarm = true;
    previousData[i] = dataFromSenders[i];
  }

  // if (alarm) {
  //   tone(buzzer, 1000);
  //   delay(500);
  //   noTone(buzzer);
  //   delay(500);
  // } else {
  //   digitalWrite(buzzer, LOW);
  // }

  u8g2.sendBuffer();
}

void loop() {
  draw();

  // Kirim data ke LoRa jika ada di antrean
  if (!dataQueue.isEmpty()) {
    String loRaData = dataQueue.dequeue();
    LoRaSerial.println(loRaData);
    Serial.print("Sent to LoRa: ");
    Serial.println(loRaData);
    Serial.println("==========================");
  }

  // Baca ACK dari LoRa
  if (LoRaSerial.available()) {
    String ack = LoRaSerial.readStringUntil('\n');
    Serial.print("ACK received: ");
    Serial.println(ack);
  }
}
