#include <ArduinoJson.h>
#include <WiFiManager.h>
#include <DFRobotDFPlayerMini.h>
#include <Preferences.h>
#include <WiFiUdp.h>

// ประกาศออบเจกต์
WiFiUDP udp;
DFRobotDFPlayerMini myDFPlayer;
Preferences preferences;

unsigned long previousMillis = 0;
const long interval = 10000;

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, 16, 17);

  preferences.begin("my_app", false);
  int rebootCount = preferences.getInt("reboot", 0);

  Serial.print("Boot Count: ");
  Serial.println(rebootCount);

  // 🔄 รีเซ็ตเพียง 1 ครั้งแรกเท่านั้น
  if (rebootCount == 0) {
    Serial.println(F("รีเซ็ต ESP32 หนึ่งครั้งเพื่อให้ SD Card ทำงาน"));
    
    // บันทึกค่าก่อนรีเซ็ต
    preferences.putInt("reboot", 1);
    preferences.end();  // ✅ สำคัญ: ต้อง end() ก่อนรีเซ็ต
    
    delay(2000);
    ESP.restart();
  }

  // หลังจากรีเซ็ตรอบแรกแล้ว จะมาทำงานที่นี่
  preferences.putInt("reboot", 2); // ตั้งค่าเป็น 2 แสดงว่าผ่านการรีเซ็ตแล้ว
  preferences.end();  // ✅ บันทึกค่าถาวร

  setup_wifi();
  
  // เริ่มต้น UDP Server
  udp.begin(8888);
  Serial.println("UDP Server started on port 8888");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // ตั้งค่า DFPlayer Mini
  if (!myDFPlayer.begin(Serial2)) {
    Serial.println(F("DFPlayer Mini ไม่สามารถเริ่มต้นได้!"));
    Serial.println(F("1. ตรวจสอบการเชื่อมต่ออีกครั้ง"));
    Serial.println(F("2. ตรวจสอบการใส่การ์ด SD"));
    delay(2000);
    ESP.restart();
  }

  Serial.println(F("DFPlayer Mini พร้อมใช้งาน"));
  myDFPlayer.volume(5);

  myDFPlayer.play(19);  // ไฟล์ 19: "เชื่อมต่อ DFPlayer สำเร็จ"
  delay(1000);

  Serial.println(F("ระบบพร้อมใช้งาน!"));
}

void setup_wifi() {
  WiFi.mode(WIFI_STA);
  WiFiManager wm;
  
  // ตั้งค่า WiFiManager
  wm.setConfigPortalTimeout(180); // 3 นาที
  wm.setConnectTimeout(30); // 30 วินาทีสำหรับเชื่อมต่อ
  
  bool res = wm.autoConnect("Paymentsoundbox", "P@ssw0rd");

  if (!res) {
    Serial.println("การเชื่อมต่อ WiFi ล้มเหลว");
    Serial.println("เปิดโหมด AP สำหรับการตั้งค่า...");
    // ❌ ไม่รีเซ็ตเมื่อเชื่อมต่อ WiFi ล้มเหลว
  } else {
    Serial.println("เชื่อมต่อ WiFi สำเร็จ");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
    // ❌ ไม่รีเซ็ตเมื่อเชื่อมต่อ WiFi สำเร็จ
  }
}

void loop() {
  // ตรวจสอบ UDP data
  checkUDP();
  
  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    // ทำอย่างอื่นตามต้องการ (ถ้ามี)
  }
}

void checkUDP() {
  int packetSize = udp.parsePacket();
  if (packetSize) {
    char incomingPacket[256];
    int len = udp.read(incomingPacket, 255);
    if (len > 0) {
      incomingPacket[len] = 0;
    }
    
    Serial.printf("Received %d bytes from %s, port %d\n", 
                  packetSize, 
                  udp.remoteIP().toString().c_str(), 
                  udp.remotePort());
    Serial.printf("UDP packet contents: %s\n", incomingPacket);
    
    processUDPMessage(incomingPacket);
  }
}

void processUDPMessage(String message) {
  DynamicJsonDocument doc(256);
  DeserializationError error = deserializeJson(doc, message);
  
  if (error) {
    Serial.print(F("deserializeJson() ล้มเหลว: "));
    Serial.println(error.f_str());
    return;
  }

  String price = doc["price"];
  if (price != "" && price != "0") {
    Serial.println("price = " + price);

    // แปลงราคาเป็นตัวเลขและเล่นไฟล์เสียง
    float priceValue = price.toFloat();
    int priceInt = (int)priceValue;

    // เรียกใช้ฟังก์ชัน playNumberSound เพื่อเล่นไฟล์เสียงตามราคา
    playNumberSound(priceInt);
  }
}

void playNumberSound(int number) {
  if (number < 1 || number > 9999) {  // จำกัดช่วงตัวเลขที่รองรับ (1-9999)
    Serial.println("ตัวเลขไม่รองรับ");
    return;
  }

  int thousands = number / 1000;  // แยกหลักพัน
  int hundreds = (number % 1000) / 100;  // แยกหลักร้อย
  int tens = (number % 100) / 10;  // แยกหลักสิบ
  int units = number % 10;  // แยกหลักหน่วย

  // แสดงค่าหลักพัน หลักร้อย หลักสิบ และหลักหน่วยสำหรับการดีบัก
  Serial.print("หลักพัน: ");
  Serial.println(thousands);
  Serial.print("หลักร้อย: ");
  Serial.println(hundreds);
  Serial.print("หลักสิบ: ");
  Serial.println(tens);
  Serial.print("หลักหน่วย: ");
  Serial.println(units);

  // เล่นเสียงหลักพัน (ถ้ามี)
  if (thousands > 0) {
    Serial.print("เล่นเสียงหลักพัน: ");
    Serial.println(thousands);
    myDFPlayer.play(thousands);  // เล่นเสียงหลักพัน (1-9)
    delay(1200);  // รอ 1 วินาที
    myDFPlayer.play(14);  // เล่นเสียง "พัน" (ไฟล์ 14)
    delay(700);  // รอ 1 วินาที
  }

  // เล่นเสียงหลักร้อย (ถ้ามี)
  if (hundreds > 0) {
    Serial.print("เล่นเสียงหลักร้อย: ");
    Serial.println(hundreds);
    myDFPlayer.play(hundreds);  // เล่นเสียงหลักร้อย (1-9)
    delay(1110);  // รอ 1 วินาที
    myDFPlayer.play(13);  // เล่นเสียง "ร้อย" (ไฟล์ 13)
    delay(700);  // รอ 1 วินาที
  }

  // เล่นเสียงหลักสิบ (ถ้ามี)
  if (tens > 0) {
    if (tens == 1) {  // กรณี 10-19
      Serial.println("เล่นเสียง: สิบ");
      myDFPlayer.play(10);  // เล่นเสียง "สิบ"
      delay(1000);  // รอ 1 วินาที
    } else if (tens == 2) {  // กรณี 20-29
      Serial.println("เล่นเสียง: ยี่สิบ");
      myDFPlayer.play(12);  // เล่นเสียง "ยี่"
      delay(1200);  // รอ 1.2 วินาที
      myDFPlayer.play(10);  // เล่นเสียง "สิบ"
      delay(600);  // รอ 1 วินาที
    } else {  // กรณี 30-99
      Serial.print("เล่นเสียงหลักสิบ: ");
      Serial.println(tens);
      myDFPlayer.play(tens);  // เล่นเสียงหลักสิบ (3, 4, ..., 9)
      delay(1110);  // รอ 1.1 วินาที
      myDFPlayer.play(10);  // เล่นเสียง "สิบ"
      delay(600);  // รอ 0.7 วินาที
    }
  }

  // เล่นเสียงหลักหน่วย
  if (units > 0) {
    if ((thousands > 0 || hundreds > 0 || tens > 0) && units == 1) {  // ถ้ามีหลักอื่นและหลักหน่วยเป็น 1
      Serial.println("เล่นเสียง: เอ็ด");
      myDFPlayer.play(11);  // เล่นเสียง "เอ็ด"
    } else {
      Serial.print("เล่นเสียงหลักหน่วย: ");
      Serial.println(units);
      myDFPlayer.play(units);  // เล่นเสียงหลักหน่วย (1-9)
    }
    delay(1000);  // รอ 0.7 วินาที
  }

  // เล่นเสียง "บาท"
  Serial.println("เล่นเสียง: บาท");
  myDFPlayer.play(15);  // เล่นเสียง "บาท"
  delay(700);  // รอ 1 วินาที
}