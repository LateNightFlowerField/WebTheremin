#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoWebsockets.h>
using namespace websockets;

WebServer server(80);
WebsocketsServer wserver;
WebsocketsClient client;
std::vector<WebsocketsClient> allClients;

IPAddress local_IP(192,168,4,1);
IPAddress gateway(0,0,0,1);
IPAddress subnet(255,255,255,240);

// Store pages in PROGMEM (flash) instead of eating RAM
const char index_html[] PROGMEM = R"rawliteral(
<!doctype html>
<html lang="en">
  <head>
    <meta charset="UTF-8" />
    <link rel="icon" type="image/svg+xml" href="./favicon.svg" />
    <meta name="viewport" content="width=device-width, initial-scale=1.0" />
    <title>WebTheremin</title>
    <script type="module" crossorigin>(function(){let e=document.createElement(`link`).relList;if(e&&e.supports&&e.supports(`modulepreload`))return;for(let e of document.querySelectorAll(`link[rel="modulepreload"]`))n(e);new MutationObserver(e=>{for(let t of e)if(t.type===`childList`)for(let e of t.addedNodes)e.tagName===`LINK`&&e.rel===`modulepreload`&&n(e)}).observe(document,{childList:!0,subtree:!0});function t(e){let t={};return e.integrity&&(t.integrity=e.integrity),e.referrerPolicy&&(t.referrerPolicy=e.referrerPolicy),t.credentials=e.crossOrigin===`use-credentials`?`include`:e.crossOrigin===`anonymous`?`omit`:`same-origin`,t}function n(e){if(e.ep)return;e.ep=!0;let n=t(e);fetch(e.href,n)}})();var e=document.querySelector(`body`),t=document.getElementById(`canvas`),n=t.getContext(`2d`),r=0,i=0;function a(e){return(2**(1/12))**(e-49)*440}function o(e,n,r,i=18){let a=n,o=r,s=n,c=r,l=0,u=!1,d=.12;function f(t,n){let r=performance.now()/1e3,a=i*(1+Math.sin(r*2.4)*.06);e.save();let o=e.createRadialGradient(t,n,a*.25,t,n,a*2.2);o.addColorStop(0,`rgba(100, 210, 255, 0.35)`),o.addColorStop(1,`rgba(60, 120, 255, 0)`),e.fillStyle=o,e.beginPath(),e.arc(t,n,a*2.2,0,Math.PI*2),e.fill();let s=e.createRadialGradient(t-a*.35,n-a*.4,a*.08,t,n,a);s.addColorStop(0,`#f4ffff`),s.addColorStop(.22,`#9cecff`),s.addColorStop(.65,`#398ee8`),s.addColorStop(1,`#172c9b`),e.fillStyle=s,e.beginPath(),e.arc(t,n,a,0,Math.PI*2),e.fill();let c=e.createRadialGradient(t-a*.35,n-a*.42,0,t-a*.35,n-a*.42,a*.55);c.addColorStop(0,`rgba(255, 255, 255, 0.9)`),c.addColorStop(1,`rgba(255, 255, 255, 0)`),e.globalAlpha=.75,e.fillStyle=c,e.beginPath(),e.ellipse(t-a*.25,n-a*.32,a*.34,a*.18,-Math.PI/4,0,Math.PI*2),e.fill(),e.restore()}function p(){u||(a+=(s-a)*d,o+=(c-o)*d,e.clearRect(0,0,t.width,t.height),f(a,o),l=requestAnimationFrame(p))}return l=requestAnimationFrame(p),{moveTo(e,t){s=e,c=t},stop(){u=!0,cancelAnimationFrame(l)}}}function s(){if(!e)return;let s=new window.AudioContext,c=s.createOscillator(),l=s.createGain(),u=o(n,120,80,16);c.type=`sine`,c.detune.value=100,c.connect(l),l.connect(s.destination),c.start(0),e.onmousemove=a=>{i=a.y,l.gain.value=(e.clientHeight-i)/e.clientHeight,n.clearRect(0,0,t.width,t.height),u.moveTo(r/(4096/t.width),i)},new WebSocket(`ws://192.168.4.1:81`).addEventListener(`message`,e=>{r=parseInt(e.data),c.frequency.value=a(30+Math.floor(r/150)),n.clearRect(0,0,t.width,t.height),u.moveTo(r/(4096/t.width),i)})}window.addEventListener(`keydown`,s),window.addEventListener(`click`,s),t.width=window.innerWidth,t.height=window.innerHeight;</script>
    <style rel="stylesheet" crossorigin>*{margin:0;padding:0}body,html{height:100%;overflow:hidden}#canvas{width:100%;height:100%;display:block;position:absolute;top:0;left:0}
/*$vite$:1*/</style>
  </head>
  <body>
    <div id="app"></div>
    <canvas id="canvas" width="1vw" height="1vh" style="aspect-ratio: unset;"></canvas>
  </body>
</html>
)rawliteral";

void handleRoot() {
  String html = String(index_html);
  // Show remaining memory — useful for debugging
  server.send(200, "text/html", html);
}

void setup() {
  Serial.begin(9600);
  Serial.println("Started");
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(local_IP, gateway, subnet);

  WiFi.softAP("WebTheremin", NULL);

  IPAddress IP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(IP);

  server.on("/", handleRoot);
  server.begin();

  wserver.listen(81);
  Serial.print("Is server live? ");
  Serial.println(wserver.available());

  pinMode(A0, INPUT);
}

void loop() {
  server.handleClient();
  if (wserver.poll()) {
      client = wserver.accept();
  }
  if(client.available()) {
    allClients.push_back(client);
  }
  auto x = analogRead(A0);
  for(auto& client : allClients) {
    client.send(String(x));
  }
  Serial.print(".");
  delay(2); // small yield to prevent watchdog resets
}

// #include <Arduino.h>
// #include "driver/pcnt.h"

// constexpr gpio_num_t INPUT_GPIO = GPIO_NUM_27;
// constexpr pcnt_unit_t COUNTER_UNIT = PCNT_UNIT_0;
// constexpr uint32_t SAMPLE_INTERVAL_MS = 100;

// void setup() {
//   Serial.begin(9600);

//   pcnt_config_t config = {};
//   config.pulse_gpio_num = INPUT_GPIO;
//   config.ctrl_gpio_num = PCNT_PIN_NOT_USED;
//   config.unit = COUNTER_UNIT;
//   config.channel = PCNT_CHANNEL_0;
//   config.pos_mode = PCNT_COUNT_INC;  // Count rising edges
//   config.neg_mode = PCNT_COUNT_DIS;  // Ignore falling edges
//   config.lctrl_mode = PCNT_MODE_KEEP;
//   config.hctrl_mode = PCNT_MODE_KEEP;
//   config.counter_h_lim = 30000;
//   config.counter_l_lim = 0;

//   if (pcnt_unit_config(&config) != ESP_OK) {
//     Serial.println("PCNT setup failed");
//     while (true) delay(1000);
//   }

//   // No glitch filter: useful for clean signals at 100 kHz.
//   pcnt_set_filter_value(COUNTER_UNIT, 0);
//   pcnt_filter_disable(COUNTER_UNIT);

//   pcnt_counter_clear(COUNTER_UNIT);
//   pcnt_counter_resume(COUNTER_UNIT);
// }

// void loop() {
//   static uint32_t lastSample = millis();
//   uint32_t now = millis();

//   if (now - lastSample >= SAMPLE_INTERVAL_MS) {
//     uint32_t elapsedMs = now - lastSample;
//     lastSample = now;

//     int16_t count = 0;
//     pcnt_get_counter_value(COUNTER_UNIT, &count);
//     pcnt_counter_clear(COUNTER_UNIT);

//     float frequencyHz = count * 1000.0f / elapsedMs;
//     Serial.printf("%.1f Hz\n", frequencyHz);
//     Serial.println(analogRead(A7));
//   }
// }
