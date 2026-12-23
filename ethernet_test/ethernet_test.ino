#include <LwIP.h>
#include <STM32Ethernet.h>

EthernetServer server(80);

static uint8_t mac[] = { 0x02, 0x00, 0x00, 0x12, 0x34, 0x56 };

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nSTM32F407 + LAN8720A: iniciando Ethernet...");

  if (Ethernet.begin(mac, 8000) == 0) {
    Serial.println("DHCP no respondio, usando IP fija 192.168.1.177");
    IPAddress ip(192, 168, 1, 177);
    IPAddress gw(192, 168, 1, 1);
    IPAddress dns(192, 168, 1, 1);
    IPAddress mask(255, 255, 255, 0);
    Ethernet.begin(mac, ip, dns, gw, mask);
  }

  server.begin();

  Serial.print("Link: ");
  Serial.println(Ethernet.linkStatus() == LinkON ? "ON" : "OFF");
  Serial.print("IP: ");
  Serial.println(Ethernet.localIP());
}

void loop() {
  EthernetClient client = server.available();
  if (client) {
    bool currentLineIsBlank = true;
    while (client.connected()) {
      if (client.available()) {
        char c = client.read();
        if (c == '\n' && currentLineIsBlank) {
          client.println("HTTP/1.1 200 OK");
          client.println("Content-Type: text/html");
          client.println("Connection: close");
          client.println();
          client.println("<!DOCTYPE html><html><body><h1>STM32F407 + LAN8720A</h1><p>Ethernet funcionando!</p></body></html>");
          break;
        }
        if (c == '\n') {
          currentLineIsBlank = true;
        } else if (c != '\r') {
          currentLineIsBlank = false;
        }
      }
    }
    delay(1);
    client.stop();
  }
}
