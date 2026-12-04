#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoWebsockets.h>
using namespace websockets;


#include "driver/pcnt.h"

const gpio_num_t   INPUT_PIN  = GPIO_NUM_4;
const pcnt_unit_t  UNIT       = PCNT_UNIT_0;
const int16_t      COUNT_LIMIT = 20000;     // counter wraps here;
const uint32_t     GATE_MS    = 100;        // measurement window

volatile int32_t overflowCount = 0;

static void IRAM_ATTR onOverflow(void *arg) {
  overflowCount++;
}


void setupCounter() {
  pcnt_config_t cfg = {};
  cfg.pulse_gpio_num = INPUT_PIN;
  cfg.ctrl_gpio_num  = PCNT_PIN_NOT_USED;
  cfg.channel        = PCNT_CHANNEL_0;
  cfg.unit           = UNIT;
  cfg.pos_mode       = PCNT_COUNT_INC;   // count rising edges
  cfg.neg_mode       = PCNT_COUNT_DIS;   // ignore falling edges5a
  cfg.lctrl_mode     = PCNT_MODE_KEEP;
  cfg.hctrl_mode     = PCNT_MODE_KEEP;
  cfg.counter_h_lim  = COUNT_LIMIT;
  cfg.counter_l_lim  = 0;
  pcnt_unit_config(&cfg);

  pcnt_set_filter_value(UNIT, 100);    // ignore glitches of certain size
  pcnt_filter_enable(UNIT);

  pcnt_event_enable(UNIT, PCNT_EVT_H_LIM);
  pcnt_isr_service_install(0);
  pcnt_isr_handler_add(UNIT, onOverflow, nullptr);

  pcnt_counter_pause(UNIT);
  pcnt_counter_clear(UNIT);
}

// void setup() {
//   Serial.begin(9600);
//   setupCounter();
// }

// void loop() {
//   overflowCount = 0;
//   pcnt_counter_clear(UNIT);

//   uint32_t t0 = micros();
//   pcnt_counter_resume(UNIT);
//   delay(GATE_MS);
//   pcnt_counter_pause(UNIT);
//   uint32_t elapsed = micros() - t0;

//   int16_t count = 0;
//   pcnt_get_counter_value(UNIT, &count);

//   uint64_t pulses = (uint64_t)overflowCount * COUNT_LIMIT + count;
//   uint32_t freqHz = (uint32_t)(pulses * 1000000ULL / elapsed);

//   Serial.println(freqHz);
// }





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
    <script type="module" crossorigin>(function(){let e=document.createElement(`link`).relList;if(e&&e.supports&&e.supports(`modulepreload`))return;for(let e of document.querySelectorAll(`link[rel="modulepreload"]`))n(e);new MutationObserver(e=>{for(let t of e)if(t.type===`childList`)for(let e of t.addedNodes)e.tagName===`LINK`&&e.rel===`modulepreload`&&n(e)}).observe(document,{childList:!0,subtree:!0});function t(e){let t={};return e.integrity&&(t.integrity=e.integrity),e.referrerPolicy&&(t.referrerPolicy=e.referrerPolicy),t.credentials=e.crossOrigin===`use-credentials`?`include`:e.crossOrigin===`anonymous`?`omit`:`same-origin`,t}function n(e){if(e.ep)return;e.ep=!0;let n=t(e);fetch(e.href,n)}})();var e=document.querySelector(`body`),t=document.getElementById(`canvas`),n=t.getContext(`2d`),r=0,i=0,a=-1,o=-1,s=0;function c(e){return(2**(1/12))**(e-49)*440}function l(e,n,r,i=18){let a=n,o=r,c=n,l=r,u=0,d=!1,f=.12;function p(t,n){let r=performance.now()/1e3,a=i*(1+Math.sin(r*2.4)*.06);e.save();let o=e.createRadialGradient(t,n,a*.25,t,n,a*2.2);o.addColorStop(0,`rgba(100, 210, 255, 0.35)`),o.addColorStop(1,`rgba(60, 120, 255, 0)`),e.fillStyle=o,e.beginPath(),e.arc(t,n,a*2.2,0,Math.PI*2),e.fill();let s=e.createRadialGradient(t-a*.35,n-a*.4,a*.08,t,n,a);s.addColorStop(0,`#f4ffff`),s.addColorStop(.22,`#9cecff`),s.addColorStop(.65,`#398ee8`),s.addColorStop(1,`#172c9b`),e.fillStyle=s,e.beginPath(),e.arc(t,n,a,0,Math.PI*2),e.fill();let c=e.createRadialGradient(t-a*.35,n-a*.42,0,t-a*.35,n-a*.42,a*.55);c.addColorStop(0,`rgba(255, 255, 255, 0.9)`),c.addColorStop(1,`rgba(255, 255, 255, 0)`),e.globalAlpha=.75,e.fillStyle=c,e.beginPath(),e.ellipse(t-a*.25,n-a*.32,a*.34,a*.18,-Math.PI/4,0,Math.PI*2),e.fill(),e.restore()}function m(){d||(a+=(c-a)*f,o+=(l-o)*f,e.clearRect(0,0,t.width,t.height),p(a,o),e.fillText(s.toString(),0,0),u=requestAnimationFrame(m))}return u=requestAnimationFrame(m),{moveTo(e,t){c=e,l=t},stop(){d=!0,cancelAnimationFrame(u)}}}function u(e){let n=(e-a)/(o-a);return t.width*n**2}function d(){window.removeEventListener(`keydown`,d),window.removeEventListener(`click`,d),window.removeEventListener(`touchstart`,d);let f=new window.AudioContext,p=f.createOscillator(),m=f.createGain(),h=l(n,120,80,16);p.type=`sine`,p.detune.value=100,p.connect(m),m.connect(f.destination),p.start(0),e.onmousemove=a=>{i=Math.round(a.y),m.gain.value=(e.clientHeight-i)/e.clientHeight*1.5,n.clearRect(0,0,t.width,t.height),h.moveTo(r,i)},new WebSocket(`ws://192.168.4.1:81`).addEventListener(`message`,e=>{s=parseInt(e.data),a==-1&&s>1e5&&(a=s),s>1e5&&(o=Math.max(o,s),a=Math.min(a,s)),r=u(s),console.log(r),p.frequency.value=c(20+Math.floor(r/120)),n.clearRect(0,0,t.width,t.height),h.moveTo(r,i)})}window.addEventListener(`keydown`,d),window.addEventListener(`touchstart`,d),window.addEventListener(`click`,d),t.width=window.innerWidth,t.height=window.innerHeight;</script>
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

  setupCounter();
}

void loop() {
  server.handleClient();
  if (wserver.poll()) {
      client = wserver.accept();
  }
  if(client.available()) {
    allClients.push_back(client);
  }
  Serial.print(".");
  overflowCount = 0;
  pcnt_counter_clear(UNIT);

  uint32_t t0 = micros();
  pcnt_counter_resume(UNIT);
  delay(GATE_MS);
  pcnt_counter_pause(UNIT);
  uint32_t elapsed = micros() - t0;

  int16_t count = 0;
  pcnt_get_counter_value(UNIT, &count);

  uint64_t pulses = (uint64_t)overflowCount * COUNT_LIMIT + count;
  uint32_t freqHz = (uint32_t)(pulses * 1000000ULL / elapsed);
  for(auto& client : allClients) {
    client.send(String(freqHz));
  }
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
