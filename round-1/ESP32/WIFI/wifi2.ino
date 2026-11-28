#include <WiFi.h>
#include <WebServer.h>

const char* apSSID = "ESP32_STM32";
const char* apPwd = "12345678";

WebServer server(80);
String ledState = "OFF";

void setup() {
  Serial.begin(115200);
  Serial2.begin(115200, SERIAL_8N1, 16, 17);

  WiFi.softAP(apSSID, apPwd);
  IPAddress ip = WiFi.softAPIP();
  Serial.print("网页地址： http://");
  Serial.println(ip);

  server.on("/", [](){
    String html = "<html><meta charset='utf-8'><body style='text-align:center;'>";
    html += "<p>LED状态：" + ledState + "</p>";
    html += "<a href='/on'><button style='padding:10px 20px;font-size:20px'>开灯</button></a> ";
    html += "<a href='/off'><button style='padding:10px 20px;font-size:20px'>关灯</button></a>";
    html += "</body></html>";
    server.send(200, "text/html", html);
  });

  server.on("/on", [](){
    ledState = "ON";
    Serial2.print("LED_ON\n");
    server.sendHeader("Location","/");
    server.send(302,"text/plain","");
  });

  server.on("/off", [](){
    ledState = "OFF";
    Serial2.print("LED_OFF\n");
    server.sendHeader("Location","/");
    server.send(302,"text/plain","");
  });

  server.begin();
  Serial.println("Web服务器启动");
}

void loop() {
  server.handleClient();
}
