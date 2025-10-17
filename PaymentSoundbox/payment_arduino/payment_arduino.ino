#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <WiFiManager.h>
#include <DFRobotDFPlayerMini.h>
#include <Preferences.h>  // ไลบรารีเก็บค่าถาวร

// กำหนดค่าต่างๆ
const char* mqtt_server = "203.159.93.65";
const char* mqtt_user = "devcm";
const char* mqtt_password = "Qwerty@1234";

WiFiClient espClient;
PubSubClient client(espClient);
DFRobotDFPlayerMini myDFPlayer;
Preferences preferences;  // ประกาศออบเจกต์ preferences

unsigned long previousMillis = 0;  // เก็บเวลาล่าสุดที่อัปเดต
const long interval = 10000;

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, 16, 17);  // ใช้ Serial2 สำหรับ DFPlayer Mini

  preferences.begin("my_app", false);  // เปิดใช้งาน Preferences
  int rebootCount = preferences.getInt("reboot", 0);  // อ่านค่าจำนวนการรีเซ็ต

  Serial.print("Boot Count: ");
  Serial.println(rebootCount);

  preferences.putInt("reboot", rebootCount + 1);  // เพิ่มจำนวนการรีเซ็ต

  // เช็คสถานะว่าเคยรีเซ็ตแล้วหรือยัง
  if (rebootCount == 0) {  // ถ้าเพิ่งเปิดเครื่องครั้งแรก
    preferences.putInt("reboot", 1);  // บันทึกว่าผ่านการรีเซ็ตครั้งแรก
    preferences.end();  // บันทึกค่าให้เสร็จสมบูรณ์
    Serial.println(F("รีเซ็ต ESP32 หนึ่งครั้งเพื่อให้ SD Card ทำงาน"));
    delay(1000);  // หน่วงเวลาสั้นๆ
    ESP.restart();  // รีเซ็ต ESP32
  }

  setup_wifi();
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);

  // ตั้งค่า DFPlayer Mini
  if (!myDFPlayer.begin(Serial2)) {
    Serial.println(F("DFPlayer Mini ไม่สามารถเริ่มต้นได้!"));
    Serial.println(F("1. ตรวจสอบการเชื่อมต่ออีกครั้ง"));
    Serial.println(F("2. ตรวจสอบการใส่การ์ด SD"));
    delay(2000);  // รอ 2 วินาที
    ESP.restart();  // รีเซ็ต ESP32
  }

  Serial.println(F("DFPlayer Mini พร้อมใช้งาน"));
  myDFPlayer.volume(30);  // ตั้งค่าระดับเสียง (0-30)

  myDFPlayer.play(19);  // ไฟล์ 19: "เชื่อมต่อ DFPlayer สำเร็จ"
  delay(1000);  // รอ 1 วินาที

  // เช็คว่าเคยรีเซ็ตแล้วหรือยัง หลังจากที่เชื่อมต่อกับ DFPlayer สำเร็จ
  if (rebootCount == 1) {
    // ไม่ให้ทำการรีเซ็ตอีกหลังจากนี้
    Serial.println(F("DFPlayer สำเร็จ! ไม่ต้องรีเซ็ตอีกแล้ว"));
    preferences.putInt("reboot", 0);  // รีเซ็ตสถานะการรีสตาร์ท
    preferences.end();  // บันทึกค่าให้เสร็จสมบูรณ์
  } else {
    // ถ้ายังไม่ได้รีเซ็ต หรือมีปัญหากับการตั้งค่าภายใน
    Serial.println(F("DFPlayer สำเร็จ! รีสตาร์ท ESP32"));
    preferences.putInt("reboot", 1);  // รีเซ็ตสถานะการรีสตาร์ทหลังจากเสร็จ
    preferences.end();  // บันทึกค่าให้เสร็จสมบูรณ์
    ESP.restart();  // รีเซ็ต ESP32
  }
}


void setup_wifi() {
  WiFi.mode(WIFI_STA);
  WiFiManager wm;
  bool res = wm.autoConnect("Paymentsoundbox", "P@ssw0rd");

  if (!res) {
    Serial.println("การเชื่อมต่อ WiFi ล้มเหลว");
  } else {
    Serial.println("เชื่อมต่อ WiFi สำเร็จ");
    Serial.println(F("เชื่อม wifi สำเร็จ! รีสตาร์ท ESP32"));
    preferences.putInt("reboot", 1);  // รีเซ็ตสถานะการรีสตาร์ทหลังจากเสร็จ
    preferences.end();  // บันทึกค่าให้เสร็จสมบูรณ์
    ESP.restart();  // รีเซ็ต ESP32
  }
}

void callback(char* topic, byte* payload, unsigned int length) {
  payload[length] = '\0';  // ป้องกันข้อมูลเสียหาย

  String topic_str = topic;
  String payload_str = (char*)payload;

  Serial.println("topic_str = " + topic_str);
  Serial.println("payload_str = " + payload_str);

  if (topic_str == "/response") {
    // แปลง JSON แรก
    DynamicJsonDocument doc(1024);
    DeserializationError error = deserializeJson(doc, payload_str);
    if (error) {
      Serial.print(F("deserializeJson() ล้มเหลว: "));
      Serial.println(error.f_str());
      return;
    }

    // ดึง JSON ซ้อน
    String message_str = doc["message"];  // ดึงข้อความที่เป็น JSON string
    Serial.println("message_str = " + message_str);

    // แปลง JSON ซ้อนอีกรอบ
    DynamicJsonDocument doc2(256);
    DeserializationError error2 = deserializeJson(doc2, message_str);
    if (error2) {
      Serial.print(F("deserializeJson() ล้มเหลว (ภายใน): "));
      Serial.println(error2.f_str());
      return;
    }

    String price = doc2["price"];  // ดึงค่า price
    Serial.println("price = " + price);

    // แปลงราคาเป็นตัวเลขและเล่นไฟล์เสียง
    float priceValue = price.toFloat();
    int priceInt = (int)priceValue;

    // เรียกใช้ฟังก์ชัน playNumberSound เพื่อเล่นไฟล์เสียงตามราคา
    playNumberSound(priceInt);
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("กำลังเชื่อมต่อ MQTT...");
    if (client.connect("ESP32Client", mqtt_user, mqtt_password)) {
      Serial.println("เชื่อมต่อ MQTT สำเร็จ");
      client.subscribe("/response");
    } else {
      Serial.print("เชื่อมต่อ MQTT ล้มเหลว, rc=");
      Serial.print(client.state());
      Serial.println(" ลองอีกครั้งใน 5 วินาที");
      delay(5000);
    }
  }
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }

  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
  }

  client.loop();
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