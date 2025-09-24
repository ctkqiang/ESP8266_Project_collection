#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

/**
* @作者: ctkqiang <johnmelodymel@qq.com>
* @版本: 1.2
* @功能:
*:......ESP8266 设置为 Wi-Fi 热点（SoftAP）模式，启动 HTTP 服务器
*:......提供网页显示所有连接设备信息，包括 IP、MAC、设备名及连接时间
*:......网页每 5 秒自动刷新，实时查看连接情况
* 硬件配置:
*:......CPU 频率: 80MHz
*:......晶振频率: 26MHz
*:......Flash 模式: DOUT
*:......Flash 频率: 40MHz
*:......Flash 大小: ~1MB
*:......串口波特率: 115200
* 编程器:
*:......ArduinoISP | ESP8266 通用
* 文档参考:
*:......https://arduino-esp8266.readthedocs.io/en/latest/esp8266wifi/readme.html
*/

#define MAX_CLIENTS 20          // 最大客户端数量
#define PORT 80                 // HTTP 服务端口
#define SSID "AP_SCANNER"       // Wi-Fi 热点名称
#define PASSWORD "1300177"      // Wi-Fi 热点密码
#define BAUD_RATE 115200        // 串口波特率

ESP8266WebServer server(PORT);   // 初始化 Web 服务器

struct ClientDevice {
  String mac;                    // MAC 地址
  IPAddress ip;                  // IP 地址
  String name;                   // 设备名
  unsigned long connectedAt;     // 连接时间(秒)
};

ClientDevice clients[MAX_CLIENTS]; // 客户端数组
int clientCount = 0;               // 当前客户端数量

// 更新客户端列表
void updateClients() {
  struct station_info* stat_info;
  clientCount = 0;

  stat_info = wifi_softap_get_station_info();  // 获取连接客户端链表
  while (stat_info != NULL && clientCount < MAX_CLIENTS) {
    uint8_t* macAddr = stat_info->bssid;

    clients[clientCount].mac = String(macAddr[0], HEX) + ":" +
                               String(macAddr[1], HEX) + ":" +
                               String(macAddr[2], HEX) + ":" +
                               String(macAddr[3], HEX) + ":" +
                               String(macAddr[4], HEX) + ":" +
                               String(macAddr[5], HEX);

    clients[clientCount].ip = IPAddress(stat_info->ip); // 客户端 IP
    clients[clientCount].name = "Unknown";               // 主机名不可用时为 Unknown
    clients[clientCount].connectedAt = millis() / 1000; // 转换为秒

    clientCount++;
    stat_info = STAILQ_NEXT(stat_info, next);           // 遍历链表
  }

  wifi_softap_free_station_info(); // 释放内存
}

// 处理网页根路径
void handleRoot() {
  String html = "<!DOCTYPE html><html><head><title>ESP8266 Devices</title>";
  html += "<meta http-equiv='refresh' content='5'>"; // 页面每5秒刷新
  html += "<style>body{font-family:sans-serif;} table{border-collapse: collapse;width:100%;} th,td{border:1px solid #ccc;padding:8px;} th{background:#eee;}</style>";
  html += "</head><body>";
  html += "<h1>Connected Devices</h1>";
  html += "<p>ESP Local IP: " + WiFi.softAPIP().toString() + "</p>";
  html += "<table><tr><th>IP</th><th>MAC</th><th>Name</th><th>Connected(s)</th></tr>";

  unsigned long now = millis() / 1000;

  for (int i = 0; i < clientCount; i++) {
    html += "<tr>";
    html += "<td>" + clients[i].ip.toString() + "</td>";
    html += "<td>" + clients[i].mac + "</td>";
    html += "<td>" + clients[i].name + "</td>";
    html += "<td>" + String(now - clients[i].connectedAt) + "</td>";
    html += "</tr>";
  }

  html += "</table></body></html>";

  server.send(200, "text/html", html); // 返回网页
}

void setup() {
  Serial.begin(BAUD_RATE);          // 初始化串口
  
  WiFi.disconnect(true); 
  WiFi.softAPdisconnect(true);
  
  delay(3); 
  
  WiFi.softAP(SSID, PASSWORD);      // 启动 Wi-Fi 热点
  
  Serial.print("AP started. IP: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);       // 设置根路径处理函数

  server.onNotFound([]() {
    server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString(), true);
    server.send(302, "text/plain", "");
  });


  server.begin();                   // 启动 HTTP 服务
}

void loop() {
  updateClients();                  // 更新连接客户端列表
  server.handleClient();            // 处理客户端请求
}
