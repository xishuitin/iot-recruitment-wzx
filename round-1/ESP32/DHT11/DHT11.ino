#include <WiFi.h>
#include <WebServer.h>

const char* apSSID = "ESP32_STM32";
const char* apPwd = "12345678";
WebServer server(80);

String singleLedState = "OFF";
String flowLedState = "OFF";

String tempStr = "--";
String humiStr = "--";
String recvBuf = "";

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

void setup() {
  Serial.begin(115200);
  Serial2.begin(115200, SERIAL_8N1, 16, 17); // RX=16 TX=17

  WiFi.softAP(apSSID, apPwd);
  IPAddress ip = WiFi.softAPIP();
  Serial.print("AP IP: ");
  Serial.println(ip);

  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.on("/single_on", singleOn);
  server.on("/single_off", singleOff);
  server.on("/flow_on", flowOn);
  server.on("/flow_off", flowOff);
  server.begin();
  Serial.println("Web服务启动");
}

void loop() {
  server.handleClient();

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
          humiStr = data.substring(hPos+3);
        }
      }
      recvBuf = "";
    }else{
      recvBuf += c;
    }
  }
}
