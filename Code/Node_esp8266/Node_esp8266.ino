#include <LoRa.h>
#include <ModbusMaster.h>
#include <SoftwareSerial.h>

#define RELAY_ON 0xFF
#define RELAY_OFF 0x00

// Thông số chân LoRa
#define SS 15
#define RST 16
#define DIO0 2

ModbusMaster node;                  // Đối tượng ModbusMaster

SoftwareSerial modbusSerial(D2, D3); // D2 là RX, D3 là TX

String relayCommand = "";           // Chuỗi nhận lệnh điều khiển relay từ Gateway

unsigned long lastReadTime = 0;     // Biến lưu thời gian đọc dữ liệu cảm biến cuối cùng
unsigned long readInterval = 10000;  // Thời gian giữa các lần đọc cảm biến (5 giây)

void setup() {
  Serial.begin(9600);
  while (!Serial);

  // Khởi tạo LoRa
  LoRa.setPins(SS, RST, DIO0);
  if (!LoRa.begin(433E6)) {
    Serial.println("LoRa Error");
    while (1);
  }
  Serial.println("LoRa initialized successfully.");

  // Khởi tạo Modbus
  modbusSerial.begin(9600);
  Serial.println("Node ready to receive commands.");

  readSHT20();
}

void loop() {
  unsigned long currentMillis = millis(); // Lấy thời gian hiện tại

  // Kiểm tra nếu đã đến lúc đọc dữ liệu từ cảm biến
  if (currentMillis - lastReadTime >= readInterval) {
    lastReadTime = currentMillis;  // Cập nhật thời gian đọc mới

    // Đọc dữ liệu từ cảm biến
    readSHT20();
  }

  // Nhận lệnh điều khiển relay từ Gateway
  receiveAndParseCommand();
}

void readSHT20() {
  node.begin(1, modbusSerial);
  uint8_t result = node.readInputRegisters(1, 2); // Đọc thanh ghi nhiệt độ và độ ẩm từ cảm biến SHT20
  if (result == node.ku8MBSuccess) {
    float temperature = node.getResponseBuffer(0) / 10.0; 
    float humidity = node.getResponseBuffer(1) / 10.0;   
    Serial.print("Temperature: ");
    Serial.println(temperature);
    Serial.print("Humidity: ");
    Serial.println(humidity);
    
    //
    // Gộp dữ liệu nhiệt độ và độ ẩm
    String nd_da = "a" + String(temperature) + "b" + String(humidity);
  
    // Gửi dữ liệu qua LoRa
    LoRa.beginPacket();             
    LoRa.print(nd_da);       
    LoRa.endPacket();            

  Serial.println("Data sent to gateway: " + nd_da);
    delay(1000);
  } else {
    Serial.print("Lỗi khi đọc SHT20, mã lỗi: ");
    Serial.println(result);
  }
}


////////////// NHẬN VÀ XỬ LÝ LỆNH TỪ GATEWAY //////////////////
void receiveAndParseCommand() {
  int packetSize = LoRa.parsePacket(); // Kiểm tra xem có gói tin đến không
  if (packetSize) {
    relayCommand = ""; 
    while (LoRa.available()) {
      relayCommand += (char)LoRa.read(); 
    }
    Serial.print("Command Received: ");
    Serial.println(relayCommand);

    int relay0 = relayCommand.substring(relayCommand.indexOf('c') + 1, relayCommand.indexOf('d')).toInt();
    int relay1 = relayCommand.substring(relayCommand.indexOf('d') + 1, relayCommand.indexOf('e')).toInt();
    int relay2 = relayCommand.substring(relayCommand.indexOf('e') + 1, relayCommand.indexOf('f')).toInt();
    int relay3 = relayCommand.substring(relayCommand.indexOf('f') + 1).toInt();

    uint8_t result;
    node.begin(2, modbusSerial); 

    result = node.writeSingleCoil(0, relay0 == 1 ? RELAY_ON : RELAY_OFF);
    Serial.println(relay0 == 1 ? "Relay 0: ON" : "Relay 0: OFF");
    delay(10);

    result = node.writeSingleCoil(1, relay1 == 1 ? RELAY_ON : RELAY_OFF);
    Serial.println(relay1 == 1 ? "Relay 1: ON" : "Relay 1: OFF");
    delay(10);

    result = node.writeSingleCoil(2, relay2 == 1 ? RELAY_ON : RELAY_OFF);
    Serial.println(relay2 == 1 ? "Relay 2: ON" : "Relay 2: OFF");
    delay(10);
   
    result = node.writeSingleCoil(3, relay3 == 1 ? RELAY_ON : RELAY_OFF);
    Serial.println(relay3 == 1 ? "Relay 3: ON" : "Relay 3: OFF");
    delay(10);

    if (result == node.ku8MBSuccess) {
      Serial.println("Relay controlled successfully.");
    } else {
      Serial.print("Error controlling relay, code: ");
      Serial.println(result);
    }
    
  }
}

