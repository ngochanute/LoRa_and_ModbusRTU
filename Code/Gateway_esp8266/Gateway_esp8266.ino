#include <LoRa.h>
#include <ESP8266WiFi.h>
#include <FirebaseESP8266.h>
#include <LCDI2C_Multilingual.h>

// Thông tin kết nối WiFi
#define WIFI_SSID "HAN_NGUYEN"
#define WIFI_PASSWORD "hoichivay"

// Thông tin Firebase
#define FIREBASE_HOST "https://do-an-2-lora-default-rtdb.firebaseio.com/"
#define FIREBASE_AUTH "l8K4k6GYELhpJMNYcZsBgdeYCqMzL79IrkRjxxJv"

// Thông số chân điều khiển LoRa
#define SS 15
#define RST 16
#define DIO0 2

#define BUZZER_PIN 2

LCDI2C_Vietnamese lcd(0x27, 20, 4);
FirebaseData firebaseData; 

int previousRelayStatus[4] = {0, 0, 0, 0};

String temperature = "";
String humidity = "";

void connectToWiFi() {
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected to WiFi");
}

// Khởi tạo
void setup() {
  Serial.begin(9600);
  Wire.begin(4, 0); // Đặt GPIO4 (D2) là SDA và GPIO0 (D3) là SCL
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("       GATEWAY      ");
  lcd.setCursor(0, 1);
  lcd.print("ND:");
  lcd.setCursor(10, 1);
  lcd.print("DA:");
  
  lcd.setCursor(0, 2);
  lcd.print("Relay1: ");
  lcd.setCursor(10, 2);
  lcd.print("Relay2: ");

  lcd.setCursor(0, 3);
  lcd.print("Relay3: ");
  lcd.setCursor(10, 3);
  lcd.print("Relay4: ");

  pinMode(BUZZER_PIN, OUTPUT); 
  digitalWrite(BUZZER_PIN, LOW); 
  while (!Serial);

  Serial.println("LoRa Gateway with Firebase");

  // Kết nối WiFi
  connectToWiFi();

  // Khởi tạo Firebase
  Firebase.begin(FIREBASE_HOST, FIREBASE_AUTH);
  Firebase.reconnectWiFi(true);

  // Khởi tạo LoRa
  LoRa.setPins(SS, RST, DIO0);
  if (!LoRa.begin(433E6)) {
    Serial.println("LoRa Error - Unable to initialize");
    while (1);
  } else {
    Serial.println("LoRa initialized successfully");
  }
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    connectToWiFi();
  }

  receiveAndSendSensorData();

  checkAndSendRelayCommand();

}

void receiveAndSendSensorData() {
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String receivedData = "";
    while (LoRa.available()) {
      receivedData += (char)LoRa.read();
    }

    Serial.println("Received Data: " + receivedData); // In dữ liệu nhận được

    // Tách dữ liệu nhiệt độ và độ ẩm từ chuỗi nhận
    int tempIndex = receivedData.indexOf("a");
    int humIndex = receivedData.indexOf("b");

    if (tempIndex != -1 && humIndex != -1) {
      // Lấy giá trị nhiệt độ
      temperature = receivedData.substring(tempIndex + 1, humIndex);
      Serial.println("Extracted Temperature: " + temperature);

      // Lấy giá trị độ ẩm
      humidity = receivedData.substring(humIndex + 1);
      Serial.println("Extracted Humidity: " + humidity);
    } else {
      Serial.println("Invalid Data Format"); // In thông báo nếu dữ liệu không hợp lệ
      return;
    }
  }

  // Cập nhật giá trị cảm biến lên Firebase
  if (!temperature.isEmpty() && Firebase.setString(firebaseData, "/NodeData/nhiet_do", temperature)) {
    Serial.println("Temperature sent to Firebase");
    delay(10);
  } else if (!temperature.isEmpty()) {
    Serial.print("Error sending temperature: ");
    Serial.println(firebaseData.errorReason());
  }

  if (!humidity.isEmpty() && Firebase.setString(firebaseData, "/NodeData/do_am", humidity)) {
    Serial.println("Humidity sent to Firebase");
    delay(10);
  } else if (!humidity.isEmpty()) {
    Serial.print("Error sending humidity: ");
    Serial.println(firebaseData.errorReason());
  }

  lcd.setCursor(0, 1);
  lcd.print("ND:" + temperature + "C   ");
  lcd.setCursor(10, 1);
  lcd.print("DA: " + humidity + "%   ");
}

// Hàm kiểm tra và gửi lệnh relay nếu có sự thay đổi
void checkAndSendRelayCommand() {
  int currentRelayStatus[4]; // Mảng lưu trạng thái hiện tại của relay
  bool hasChange = false;    // Biến kiểm tra có sự thay đổi

  String relayCommand = ""; // Chuỗi lệnh điều khiển

  // Lấy trạng thái từng relay từ Firebase
  for (int i = 0; i < 4; i++) {
    String path = "/App/Thietbi_" + String(i);
    if (Firebase.getString(firebaseData, path)) {
      currentRelayStatus[i] = firebaseData.stringData().toInt();
    } else {
      Serial.print("Error retrieving ");
      Serial.print(path);
      Serial.print(" from Firebase: ");
      Serial.println(firebaseData.errorReason());
      currentRelayStatus[i] = previousRelayStatus[i]; // Giữ nguyên trạng thái cũ nếu lỗi
    }

    // Kiểm tra xem trạng thái hiện tại có khác trạng thái trước đó không
    if (currentRelayStatus[i] != previousRelayStatus[i]) {
      hasChange = true; // Đánh dấu có thay đổi
    }
    
  }

  // Nếu không có thay đổi, thoát khỏi hàm
  if (!hasChange) {
    Serial.println("No change in relay status, not sending command.");
    return;
  }

  // Cập nhật trạng thái trước đó
  for (int i = 0; i < 4; i++) {
    previousRelayStatus[i] = currentRelayStatus[i];
  }

  // Tạo chuỗi lệnh điều khiển
  relayCommand += "c" + String(currentRelayStatus[0]);
  relayCommand += "d" + String(currentRelayStatus[1]);
  relayCommand += "e" + String(currentRelayStatus[2]);
  relayCommand += "f" + String(currentRelayStatus[3]);

  Serial.print("Relay Command to send: ");
  Serial.println(relayCommand);

  // Gửi chuỗi lệnh qua LoRa
  LoRa.beginPacket();
  LoRa.print(relayCommand);
  LoRa.endPacket();
  Serial.println("Relay command sent successfully.");

  /////
  lcd.setCursor(0, 2);
  lcd.print("Relay1: " + String(previousRelayStatus[0]));
  lcd.setCursor(10, 2);
  lcd.print("Relay2: " + String(previousRelayStatus[1]));

  lcd.setCursor(0, 3);
  lcd.print("Relay3: " + String(previousRelayStatus[2]));
  lcd.setCursor(10, 3);
  lcd.print("Relay4: " + String(previousRelayStatus[3]));
}
  

