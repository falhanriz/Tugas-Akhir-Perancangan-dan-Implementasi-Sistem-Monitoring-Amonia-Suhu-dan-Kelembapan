#include <esp_now.h>
#include <WiFi.h>
#include <DHT11.h>
#include <MQUnifiedsensor.h>

#define BOARD "Esp-32"
#define VOLTAGE_RESOLUTION 5.0
#define ADC_BIT_RESOLUTION 12
#define SENSOR_TYPE "MQ-135"
#define RATIO_MQ135_CLEAN_AIR 3.6
#define PIN_MQ135 33

MQUnifiedsensor MQ135(BOARD, VOLTAGE_RESOLUTION, ADC_BIT_RESOLUTION, PIN_MQ135, SENSOR_TYPE);
DHT11 dht11(27);

// Masukkan MAC address penerima
uint8_t broadcastAddress[] = { 0x10, 0x06, 0x1C, 0x87, 0x74, 0xDC };
int ident = 3;
unsigned long previousMillis = 0;
const int interval = 1000;

// Mendefinisikan struktur data
typedef struct struct_message {
  int id;
  int a;    // a = suhu
  int b;    // b = kelembaban
  float c;  // c = NH3
} struct_message;

// Membuat struktur data dengan variabel myData
struct_message myData;

// Membuat peer interface
esp_now_peer_info_t peerInfo;

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
void OnDataSent(const wifi_tx_info_t *info, esp_now_send_status_t status)
#else
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status)
#endif
{
  Serial.print("Last Packet Send Status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Delivery Success" : "Delivery Fail");
  Serial.println("===================================");
}

void setup() {
  Serial.begin(9600);

  MQ135.setRegressionMethod(1);
  MQ135.init();
  MQ135.setR0(70.00);

  WiFi.mode(WIFI_STA);

  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  // Daftarkan callback
  esp_now_register_send_cb(OnDataSent);

  // Daftarkan peer
  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add peer");
    return;
  }
}

void loop() {
  unsigned long currentMillis = millis(); 

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    int suhu = 0;
    int kelembaban = 0;

    MQ135.update();
    MQ135.setA(102.0503);
    MQ135.setB(-2.5066);
    float NH3 = MQ135.readSensor();

    int hasil = dht11.readTemperatureHumidity(suhu, kelembaban);
    if (hasil == 0) {
      Serial.print("Suhu: ");
      Serial.print(suhu);
      Serial.print(" °C | Kelembaban: ");
      Serial.print(kelembaban);
      Serial.println(" %");
    } else {
      Serial.println(DHT11::getErrorString(hasil));
    }

    Serial.print("NH3: ");
    Serial.println(NH3);

    myData.id = ident;
    myData.a = suhu;
    myData.b = kelembaban;
    myData.c = NH3;

    esp_now_send(broadcastAddress, (uint8_t *)&myData, sizeof(myData));
  }
}
