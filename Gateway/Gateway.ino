#include <HardwareSerial.h>
#include <WiFi.h>
#include <HTTPClient.h>

// Inisialisasi Serial2 untuk komunikasi LoRa
HardwareSerial LoRaSerial(2);
String URL = "http://monitoring-gas-amonia.online/final-project-iot/insertData.php";

const char* ssid = "MS-PNP@wifi.id"; 
const char* password = "";

// Variabel untuk menyimpan data terakhir dari setiap sensor
struct SensorData {
  String clientId;
  String suhu;
  String kelembaban;
  String nh3;
  bool hasData;
};

SensorData sensor1 = {"1", "", "", "", false};
SensorData sensor2 = {"2", "", "", "", false};
SensorData sensor3 = {"3", "", "", "", false};

unsigned long previousMillis = 0;
const long interval = 5000; // 5 detik

void setup() {
  Serial.begin(9600);
  // Mengatur Serial2 untuk komunikasi LoRa
  LoRaSerial.begin(9600, SERIAL_8N1, 16, 17); // RX2=16, TX2=17
}

void connectWiFi() {
  WiFi.mode(WIFI_OFF);
  delay(100);
  WiFi.mode(WIFI_STA);
  
  WiFi.begin(ssid, password);
  Serial.println("Connecting to WiFi");
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(200);
    Serial.print(".");
  }
    
  Serial.print("\nConnected to: "); Serial.println(ssid);
  Serial.print("IP address: "); Serial.println(WiFi.localIP());
}

void sendDataToServer(SensorData &sensor) {
  if (!sensor.hasData) return; // Skip jika tidak ada data
  
  String postData = "sensor=" + sensor.clientId + "&temperature=" + sensor.suhu + 
                   "&humidity=" + sensor.kelembaban + "&gas=" + sensor.nh3;
  
  HTTPClient http;
  http.begin(URL);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");

  int httpCode = http.POST(postData);
  String payload = http.getString();
  
  Serial.print("Sensor "); Serial.print(sensor.clientId);
  Serial.print(" - URL: "); Serial.println(URL); 
  Serial.print("Data: "); Serial.println(postData);
  Serial.print("httpCode: "); Serial.println(httpCode);
  Serial.print("payload: "); Serial.println(payload);
  Serial.println("--------------------------------------------------");
  
  http.end(); // Tutup koneksi HTTP
}

void loop() {
  if(WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }
  
  // Baca data dari LoRa jika tersedia
  if (LoRaSerial.available()) {
    String loRaData = LoRaSerial.readStringUntil('\n');

    // Memecah data berdasarkan tanda koma
    int commaIndex1 = loRaData.indexOf(',');
    int commaIndex2 = loRaData.indexOf(',', commaIndex1 + 1);
    int commaIndex3 = loRaData.indexOf(',', commaIndex2 + 1);

    if (commaIndex1 != -1 && commaIndex2 != -1 && commaIndex3 != -1) {
      String clientId = loRaData.substring(0, commaIndex1);
      String Suhu = loRaData.substring(commaIndex1 + 1, commaIndex2);
      String Kelembaban = loRaData.substring(commaIndex2 + 1, commaIndex3);
      String NH3 = loRaData.substring(commaIndex3 + 1);
      
      // Menampilkan data yang diterima
      Serial.print("Received - Client ID: "); Serial.println(clientId);
      Serial.print("Temperature: "); Serial.println(Suhu);
      Serial.print("Humidity: "); Serial.println(Kelembaban);
      Serial.print("Ammonia: "); Serial.println(NH3);
      Serial.println();

      // Simpan data ke variabel sesuai clientId
      if(clientId == "1") {
        sensor1.suhu = Suhu;
        sensor1.kelembaban = Kelembaban;
        sensor1.nh3 = NH3;
        sensor1.hasData = true;
      } else if(clientId == "2") {
        sensor2.suhu = Suhu;
        sensor2.kelembaban = Kelembaban;
        sensor2.nh3 = NH3;
        sensor2.hasData = true;
      } else if(clientId == "3") {
        sensor3.suhu = Suhu;
        sensor3.kelembaban = Kelembaban;
        sensor3.nh3 = NH3;
        sensor3.hasData = true;
      }
    }
  }
  
  // Kirim data ke server setiap 5 detik
  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    
    Serial.println("=== Sending data to server (every 5 seconds) ===");
    sendDataToServer(sensor1);
    sendDataToServer(sensor2);
    sendDataToServer(sensor3);
    Serial.println("=== Data sent ===\n");
  }
}