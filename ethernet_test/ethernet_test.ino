#include <LwIP.h>
#include <STM32Ethernet.h>

EthernetServer server(80);

static uint8_t mac[] = { 0x02, 0x00, 0x00, 0x12, 0x34, 0x56 };

static uint32_t requests = 0;
static uint8_t ledBrightness = 0;
static char uidStr[25];
static uint16_t flashKb = 0;
static uint16_t deviceId = 0;

static const char HTML_PAGE[] = R"HTML(<!DOCTYPE html>
<html lang="es"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>STM32F407 + LAN8720A</title>
<style>
:root{--bg:#0b1020;--card:#131a2e;--line:#243152;--txt:#e7edf9;--mut:#8a9bbd;--ok:#33e39b;--bad:#ff5d6c;--acc:#5cc8ff;--acc2:#7b7cff}
*{box-sizing:border-box}body{margin:0;font-family:ui-sans-serif,system-ui,"Segoe UI",Roboto,Arial,sans-serif;background:radial-gradient(1200px 600px at 20% -10%,#1b2a55 0,transparent 60%),radial-gradient(900px 500px at 110% 10%,#2a1b55 0,transparent 55%),var(--bg);color:var(--txt);min-height:100vh}
.wrap{max-width:1050px;margin:0 auto;padding:28px 18px 50px}
header{display:flex;flex-wrap:wrap;align-items:center;gap:14px;justify-content:space-between;margin-bottom:22px}
h1{font-size:clamp(22px,3vw,32px);margin:0;letter-spacing:.2px}
h1 span{color:var(--acc)}
.sub{color:var(--mut);font-size:14px;margin-top:4px}
.pill{display:inline-flex;align-items:center;gap:8px;background:var(--card);border:1px solid var(--line);padding:8px 12px;border-radius:999px;font-size:13px;color:var(--mut)}
.dot{width:9px;height:9px;border-radius:50%;background:#555}
.dot.on{background:var(--ok);box-shadow:0 0 12px var(--ok)}
.dot.off{background:var(--bad);box-shadow:0 0 12px var(--bad)}
.grid{display:grid;grid-template-columns:repeat(12,1fr);gap:14px}
.card{background:linear-gradient(180deg,rgba(255,255,255,.035),transparent 40%),var(--card);border:1px solid var(--line);border-radius:16px;padding:16px 18px;min-height:118px}
.card h2{font-size:12px;letter-spacing:1.4px;text-transform:uppercase;color:var(--mut);margin:0 0 10px;font-weight:600}
.big{font-size:clamp(24px,3vw,34px);font-weight:700}
.mono{font-family:ui-monospace,SFMono-Regular,Menlo,Consolas,monospace}
.small{font-size:12px;color:var(--mut);margin-top:6px}
.c4{grid-column:span 4}.c6{grid-column:span 6}
@media(max-width:760px){.c4,.c6{grid-column:span 12}}
canvas{width:100%;height:58px;display:block;margin-top:8px}
.row{display:flex;align-items:center;gap:12px;flex-wrap:wrap}
input[type=range]{flex:1;min-width:140px;accent-color:var(--acc)}
button{background:#1c2747;color:var(--txt);border:1px solid var(--line);padding:8px 12px;border-radius:10px;font-size:13px;cursor:pointer}
button:hover{border-color:var(--acc);color:var(--acc)}
footer{color:var(--mut);font-size:12px;margin-top:22px;text-align:center}
</style></head><body><div class="wrap">
<header><div><h1>STM32F407 <span>+</span> LAN8720A</h1><div class="sub">Panel de control en tiempo real · LwIP + STM32duino</div></div>
<div class="pill"><span id="dot" class="dot"></span><span id="linkTxt">Comprobando enlace…</span></div></header>
<div class="grid">
<div class="card c4"><h2>Red</h2><div class="big mono" id="ip">—</div><div class="small mono" id="mac">—</div><div class="small">Latencia web: <span id="lat" class="mono">—</span> ms</div></div>
<div class="card c4"><h2>Temperatura del chip</h2><div class="big"><span id="temp">—</span><span style="font-size:16px;color:var(--mut)"> °C</span></div><canvas id="chart" width="300" height="58"></canvas></div>
<div class="card c4"><h2>Alimentación</h2><div class="big"><span id="vdda">—</span><span style="font-size:16px;color:var(--mut)"> V</span></div><div class="small">VDDA estimada con VREFINT</div><div class="small">Uptime: <span id="up" class="mono">—</span></div></div>
<div class="card c6"><h2>LED D2 (PA6)</h2><div class="row"><input id="br" type="range" min="0" max="100" value="0"><span id="brTxt" class="mono" style="width:44px;text-align:right">0%</span></div><div class="row" style="margin-top:12px"><button data-b="0">Apagar</button><button data-b="25">25%</button><button data-b="50">50%</button><button data-b="100">Máximo</button></div><div class="small">PWM por TIM3 · D3 (PA7) está ocupado por CRS_DV</div></div>
<div class="card c6"><h2>MCU</h2><div class="small mono" id="uid">UID: —</div><div class="small mono" id="chip">—</div><div class="small">Peticiones HTTP: <span id="req" class="mono">0</span></div></div>
</div>
<footer>Servido por un STM32F407VET6 con LAN8720A por RMII · <span id="host" class="mono"></span></footer>
</div>
<script>
const $=id=>document.getElementById(id);const hist=new Array(60).fill(null);
function fmtUp(ms){const s=Math.floor(ms/1000),h=Math.floor(s/3600),m=Math.floor(s%3600/60),x=s%60;return (h?String(h).padStart(2,'0')+':':'')+String(m).padStart(2,'0')+':'+String(x).padStart(2,'0')}
function draw(){const c=$('chart'),ctx=c.getContext('2d'),w=c.width,h=c.height;ctx.clearRect(0,0,w,h);const pts=hist.filter(v=>v!==null);if(pts.length<2)return;const min=Math.min(...pts)-2,max=Math.max(...pts)+2,span=Math.max(1,max-min);ctx.beginPath();hist.forEach((v,i)=>{if(v===null)return;const x=i/(hist.length-1)*w,y=h-((v-min)/span)*(h-8)-4;i===0?ctx.moveTo(x,y):ctx.lineTo(x,y)});ctx.strokeStyle='#5cc8ff';ctx.lineWidth=2;ctx.stroke();ctx.lineTo(w,h);ctx.lineTo(0,h);ctx.closePath();const g=ctx.createLinearGradient(0,0,0,h);g.addColorStop(0,'rgba(92,200,255,.35)');g.addColorStop(1,'rgba(92,200,255,0)');ctx.fillStyle=g;ctx.fill()}
let busy=false;
async function refresh(){if(busy)return;busy=true;const t0=performance.now();try{const r=await fetch('/api/status',{cache:'no-store'});const d=await r.json();
$('lat').textContent=(performance.now()-t0).toFixed(1);$('ip').textContent=d.ip;$('mac').textContent=d.mac;
$('dot').className='dot '+(d.link?'on':'off');$('linkTxt').textContent=d.link?'Enlace activo':'Sin enlace';
$('temp').textContent=d.temp_c.toFixed(1);$('vdda').textContent=d.vdda_v.toFixed(2);$('up').textContent=fmtUp(d.uptime_ms);$('req').textContent=d.requests;
$('uid').textContent='UID: '+d.uid;$('chip').textContent='Device ID 0x'+d.device_id+' · Flash '+d.flash_kb+' KB · STM32F407VE';
if(!sliderActive){$('br').value=d.led_brightness;$('brTxt').textContent=d.led_brightness+'%'}
hist.push(d.temp_c);hist.shift();draw();
}catch(e){$('linkTxt').textContent='Sin conexión con la placa';$('dot').className='dot off'}busy=false}
let sliderActive=false,sliderTimer=0;const slider=$('br');
slider.addEventListener('input',()=>{sliderActive=true;$('brTxt').textContent=slider.value+'%';clearTimeout(sliderTimer);sliderTimer=setTimeout(()=>{sendLed(slider.value);sliderActive=false},120)});
async function sendLed(v){try{await fetch('/api/led?b='+encodeURIComponent(v),{cache:'no-store'})}catch(e){}refresh()}
document.querySelectorAll('button[data-b]').forEach(b=>b.addEventListener('click',()=>{slider.value=b.dataset.b;$('brTxt').textContent=b.dataset.b+'%';sendLed(b.dataset.b)}));
$('host').textContent=location.host;refresh();setInterval(refresh,1000);
</script></body></html>
)HTML";

static float readVddaAndTemp(float &vdda)
{
  uint32_t vrefSum = 0;
  uint32_t tempSum = 0;

  for (int i = 0; i < 8; i++) {
    vrefSum += analogRead(AVREF);
    tempSum += analogRead(ATEMP);
  }

  float rawVref = (float)vrefSum / 8.0f;
  float rawTemp = (float)tempSum / 8.0f;
  if (rawVref <= 0.0f) {
    rawVref = 1.0f;
  }

  uint16_t calVref = *(const uint16_t *)0x1FFF7A2AU;
  uint16_t calT1 = *(const uint16_t *)0x1FFF7A2CU;
  uint16_t calT2 = *(const uint16_t *)0x1FFF7A2EU;
  if (calVref == 0 || calVref == 0xFFFF) {
    calVref = 1520;
  }

  vdda = 3.3f * (float)calVref / rawVref;

  if (calT1 != 0xFFFF && calT2 != 0xFFFF && calT2 > calT1) {
    float rawCorr = rawTemp * (float)calVref / rawVref;
    return 30.0f + (rawCorr - (float)calT1) * 80.0f / (float)(calT2 - calT1);
  }

  float vsense = rawTemp * vdda / 4095.0f;
  return (0.76f - vsense) / 0.0025f + 25.0f;
}

static void setLedBrightness(int b)
{
  if (b < 0) {
    b = 0;
  } else if (b > 100) {
    b = 100;
  }
  ledBrightness = (uint8_t)b;
  analogWrite(LED_D2, (255 * (100 - b)) / 100);
}

static void formatFixed(char *out, size_t outSize, float value, int decimals)
{
  int32_t scale = 1;
  for (int i = 0; i < decimals; i++) {
    scale *= 10;
  }
  int32_t scaled = (int32_t)(value * (float)scale + (value >= 0.0f ? 0.5f : -0.5f));
  bool neg = scaled < 0;
  if (neg) {
    scaled = -scaled;
  }
  int32_t whole = scaled / scale;
  int32_t frac = scaled % scale;
  snprintf(out, outSize, "%s%ld.%0*ld", neg ? "-" : "", (long)whole, decimals, (long)frac);
}

static void sendCommonHeaders(EthernetClient &client, const char *status, const char *contentType)
{
  client.print("HTTP/1.1 ");
  client.println(status);
  client.print("Content-Type: ");
  client.println(contentType);
  client.println("Cache-Control: no-store");
  client.println("Connection: close");
  client.println();
}

static void sendStatusJson(EthernetClient &client)
{
  float vdda = 0.0f;
  float tempC = readVddaAndTemp(vdda);
  IPAddress ip = Ethernet.localIP();
  char json[512];
  char tempStr[16];
  char vddaStr[16];

  formatFixed(tempStr, sizeof(tempStr), tempC, 1);
  formatFixed(vddaStr, sizeof(vddaStr), vdda, 2);

  snprintf(json, sizeof(json),
           "{\"ip\":\"%u.%u.%u.%u\",\"mac\":\"%02X:%02X:%02X:%02X:%02X:%02X\","
           "\"link\":%s,\"uptime_ms\":%lu,\"temp_c\":%s,\"vdda_v\":%s,"
           "\"led_brightness\":%u,\"requests\":%lu,\"uid\":\"%s\","
           "\"flash_kb\":%u,\"device_id\":\"%03X\"}",
           ip[0], ip[1], ip[2], ip[3],
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5],
           (Ethernet.linkStatus() == LinkON) ? "true" : "false",
           (unsigned long)millis(), tempStr, vddaStr, ledBrightness,
           (unsigned long)requests, uidStr, flashKb, deviceId);

  sendCommonHeaders(client, "200 OK", "application/json");
  client.print(json);
}

static void handleLedApi(EthernetClient &client, const char *query)
{
  int b = ledBrightness;
  if (query != NULL) {
    const char *p = strstr(query, "b=");
    if (p != NULL) {
      b = atoi(p + 2);
    } else if (strstr(query, "on=1") != NULL) {
      b = 100;
    } else if (strstr(query, "on=0") != NULL) {
      b = 0;
    }
  }
  setLedBrightness(b);

  char json[64];
  snprintf(json, sizeof(json), "{\"ok\":true,\"brightness\":%u}", ledBrightness);
  sendCommonHeaders(client, "200 OK", "application/json");
  client.print(json);
}

static void handleClient(EthernetClient &client)
{
  char line[192];
  size_t len = 0;
  bool gotLine = false;
  unsigned long start = millis();

  while (client.connected() && (millis() - start) < 1500) {
    if (client.available()) {
      char c = client.read();
      if (c == '\n') {
        line[len] = '\0';
        gotLine = true;
        break;
      }
      if (c != '\r' && len < sizeof(line) - 1) {
        line[len++] = c;
      }
    }
  }

  if (gotLine) {
    char method[8] = { 0 };
    char path[128] = { 0 };
    if (sscanf(line, "%7s %127s", method, path) == 2 && strcmp(method, "GET") == 0) {
      char headerLine[8];
      size_t hlen = 0;
      unsigned long hstart = millis();
      while (client.connected() && (millis() - hstart) < 500) {
        if (client.available()) {
          char c = client.read();
          if (c == '\n') {
            headerLine[hlen] = '\0';
            if (hlen == 0 || (hlen == 1 && headerLine[0] == '\r')) {
              break;
            }
            hlen = 0;
          } else if (c != '\r' && hlen < sizeof(headerLine) - 1) {
            headerLine[hlen++] = c;
          }
        }
      }

      char *query = strchr(path, '?');
      if (query != NULL) {
        *query++ = '\0';
      }

      requests++;

      if (strcmp(path, "/api/status") == 0) {
        sendStatusJson(client);
      } else if (strcmp(path, "/api/led") == 0) {
        handleLedApi(client, query);
      } else if (strcmp(path, "/favicon.ico") == 0) {
        client.println("HTTP/1.1 204 No Content");
        client.println("Connection: close");
        client.println();
      } else if (strcmp(path, "/") == 0 || strcmp(path, "/index.html") == 0) {
        sendCommonHeaders(client, "200 OK", "text/html; charset=utf-8");
        client.print(HTML_PAGE);
      } else {
        sendCommonHeaders(client, "404 Not Found", "application/json");
        client.print("{\"error\":\"not found\"}");
      }
    } else {
      sendCommonHeaders(client, "400 Bad Request", "application/json");
      client.print("{\"error\":\"bad request\"}");
    }
  }

  delay(1);
  client.stop();
}

void setup()
{
  Serial.begin(115200);
  delay(300);
  Serial.println("\nSTM32F407 + LAN8720A: iniciando Ethernet...");

  pinMode(LED_D2, OUTPUT);
  analogWriteResolution(8);
  analogWriteFrequency(1000);
  setLedBrightness(0);

  analogReadResolution(12);
  (void)analogRead(AVREF);
  (void)analogRead(ATEMP);

  snprintf(uidStr, sizeof(uidStr), "%08lX%08lX%08lX",
           (unsigned long)(*(const uint32_t *)0x1FFF7A10U),
           (unsigned long)(*(const uint32_t *)0x1FFF7A14U),
           (unsigned long)(*(const uint32_t *)0x1FFF7A18U));
  flashKb = *(const uint16_t *)0x1FFF7A22U;
  deviceId = (uint16_t)(*(const uint32_t *)0xE0042000U & 0xFFFU);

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
  Serial.print("UID: ");
  Serial.println(uidStr);
  Serial.print("Flash: ");
  Serial.print(flashKb);
  Serial.println(" KB");
}

void loop()
{
  EthernetClient client = server.available();
  if (client) {
    handleClient(client);
  }
}
