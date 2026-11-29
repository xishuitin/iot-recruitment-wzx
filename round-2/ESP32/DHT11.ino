#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

const char* apSSID = "ESP32_STM32";
const char* apPwd = "12345678";
const char* staSSID = "溪水停的iPhone";
const char* staPwd = "wzx081122";
const char* thingSpeakAPIKey = "LW8WCGT8Y1CW1EF6";
const char* thingSpeakServer = "https://api.thingspeak.com/update";
volatile int latestTemp = 0;
volatile int latestHumi = 0;
volatile bool hasValidData = false;
WebServer server(80);

String singleLedState = "OFF";
String flowLedState = "OFF";

String tempStr = "--";
String humiStr = "--";
String recvBuf = "";
bool wifiConnectedPrinted = false;
unsigned long lastReconnectTime = 0;

void handleRoot() {
  String html = R"HTML(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<title>LED控制</title>
<style>
button{font-size:20px;padding:12px 24px;margin:8px;cursor:pointer;}
</style>
</head>
<body style="text-align:center;">
<h3>单灯控制：)HTML" + singleLedState + R"HTML(</h3>
<a href="/single_on"><button>打开单灯</button></a>
<a href="/single_off"><button>关闭单灯</button></a>

<h3>流水灯控制：)HTML" + flowLedState + R"HTML(</h3>
<a href="/flow_on"><button>开启流水灯</button></a>
<a href="/flow_off"><button>停止流水灯</button></a>
<h3>温湿度</h3>
<p>温度：<span id="temp">--</span> ℃</p >
<p>湿度：<span id="humi">--</span> %</p >

<script>
function updateData() {
  fetch('/data')
    .then(response => response.json())
    .then(data => {
      document.getElementById('temp').innerText = data.temp;
      document.getElementById('humi').innerText = data.humi;
    })
    .catch(error => console.log('数据获取失败:', error));
}

updateData();
setInterval(updateData, 2000);
</script>
</body>
</html>
)HTML";
  server.send(200, "text/html", html);
}

void handleData() {
  String json = "{\"temp\":\"" + tempStr +
                "\",\"humi\":\"" + humiStr + "\"}";

  server.send(200, "application/json", json);
}

void singleOn(){
  singleLedState = "ON";
  Serial2.print("CMD:LED_ON\n");
  server.sendHeader("Location","/");
  server.send(302,"text/plain","");
}
void singleOff(){
  singleLedState = "OFF";
  Serial2.print("CMD:LED_OFF\n");
  server.sendHeader("Location","/");
  server.send(302,"text/plain","");
}

void flowOn(){
  flowLedState = "ON";
  Serial2.print("CMD:FLOW_ON\n");
  server.sendHeader("Location","/");
  server.send(302,"text/plain","");
}
void flowOff(){
  flowLedState = "OFF";
  Serial2.print("CMD:FLOW_OFF\n");
  server.sendHeader("Location","/");
  server.send(302,"text/plain","");
}
// ThingSpeak 独立上传任务
void thingSpeakTask(void *pvParameters)
{
  WiFiClientSecure client;
  client.setInsecure();  // 测试阶段跳过证书验证

  HTTPClient http;

  unsigned long lastUploadTime = millis();

  while (true)
  {
    if (millis() - lastUploadTime >= 30000)
    {
      lastUploadTime = millis();

      if (WiFi.status() == WL_CONNECTED && hasValidData)
      {
        int temperature = latestTemp;
        int humidity = latestHumi;

        String url = String(thingSpeakServer) +
                     "?api_key=" + thingSpeakAPIKey +
                     "&field1=" + String(temperature) +
                     "&field2=" + String(humidity);

        Serial.println();
        Serial.println("正在上传 ThingSpeak...");

        http.setConnectTimeout(5000);
        http.setTimeout(5000);

        if (http.begin(client, url))
        {
          int httpCode = http.GET();

          if (httpCode > 0)
          {
            String response = http.getString();

            Serial.print("HTTP状态码：");
            Serial.println(httpCode);

            Serial.print("ThingSpeak返回：");
            Serial.println(response);

            if (httpCode == HTTP_CODE_OK && response.toInt() > 0)
            {
              Serial.println("ThingSpeak上传成功！");
            }
            else
            {
              Serial.println("ThingSpeak上传失败，请检查API Key和数据。");
            }
          }
          else
          {
            Serial.print("HTTP请求失败：");
            Serial.println(http.errorToString(httpCode));
          }

          http.end();
        }
      }
      else
      {
        Serial.println("尚未联网或还没有有效温湿度数据，暂不上传。");
      }
    }

    vTaskDelay(pdMS_TO_TICKS(500));
  }
}
void setup() {
  Serial.begin(115200);
  Serial2.begin(115200, SERIAL_8N1, 16, 17); // RX=16 TX=17

  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(apSSID, apPwd);
  IPAddress ip = WiFi.softAPIP();
  Serial.print("AP IP: ");
  Serial.println(ip);

  WiFi.begin(staSSID,staPwd);
  WiFi.setAutoReconnect(true);
  Serial.println("正在连接WiFi...");

  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.on("/single_on", singleOn);
  server.on("/single_off", singleOff);
  server.on("/flow_on", flowOn);
  server.on("/flow_off", flowOff);
  server.begin();
  Serial.println("Web服务启动");
  // 创建 ThingSpeak 上传任务
xTaskCreate(
  thingSpeakTask,
  "ThingSpeakTask",
  8192,
  NULL,
  1,
  NULL
);

Serial.println("ThingSpeak上传任务已启动");
}

void loop() {
  server.handleClient();
  // 检查手机热点连接状态
if (WiFi.status() == WL_CONNECTED) {
  if (!wifiConnectedPrinted) {
    Serial.println("手机热点连接成功！");
    Serial.print("ESP32联网IP: ");
    Serial.println(WiFi.localIP());

    wifiConnectedPrinted = true;
  }
} else {
  wifiConnectedPrinted = false;

  // 每隔10秒尝试重新连接，不使用 delay()
  if (millis() - lastReconnectTime >= 10000) {
    lastReconnectTime = millis();
    Serial.println("Wi-Fi断开，正在尝试重连...");
    WiFi.begin(staSSID, staPwd);
  }
}

  while(Serial2.available()){
    char c = Serial2.read();
    if(c == '\r') continue; // 直接跳过\r，不加入缓存！
    if(c == '\n'){
      if(recvBuf.startsWith("DATA:")){
        String data = recvBuf.substring(5);
        int tPos = data.indexOf("T:");
        int hPos = data.indexOf(",H:");
        if(tPos != -1 && hPos != -1){

  tempStr = data.substring(tPos+2, hPos);

  int hEnd = data.indexOf(',', hPos + 3);
  if (hEnd == -1) {
    hEnd = data.length();
  }

  humiStr = data.substring(hPos + 3, hEnd);

  // 更新最新温湿度，供 ThingSpeak 上传任务使用
  if (tempStr.length() > 0 && humiStr.length() > 0)
  {
    latestTemp = tempStr.toInt();
    latestHumi = humiStr.toInt();
    hasValidData = true;
  }
}
      }
      recvBuf = "";
    }else{
      recvBuf += c;
    }
  }
}
