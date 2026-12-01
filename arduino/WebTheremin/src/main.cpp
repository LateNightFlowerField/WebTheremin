#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoWebsockets.h>
using namespace websockets;

WebServer server(80);
WebsocketsServer wserver;
WebsocketsClient client;
std::vector<WebsocketsClient> allClients;

// Store pages in PROGMEM (flash) instead of eating RAM
const char index_html[] PROGMEM = R"rawliteral(
<!doctype html>
<html lang="en">
  <head>
    <meta charset="UTF-8" />
    <link rel="icon" type="image/svg+xml" href="./favicon.svg" />
    <meta name="viewport" content="width=device-width, initial-scale=1.0" />
    <title>WebTheremin</title>
    <script type="module" crossorigin>(function(){let e=document.createElement(`link`).relList;if(e&&e.supports&&e.supports(`modulepreload`))return;for(let e of document.querySelectorAll(`link[rel="modulepreload"]`))n(e);new MutationObserver(e=>{for(let t of e)if(t.type===`childList`)for(let e of t.addedNodes)e.tagName===`LINK`&&e.rel===`modulepreload`&&n(e)}).observe(document,{childList:!0,subtree:!0});function t(e){let t={};return e.integrity&&(t.integrity=e.integrity),e.referrerPolicy&&(t.referrerPolicy=e.referrerPolicy),t.credentials=e.crossOrigin===`use-credentials`?`include`:e.crossOrigin===`anonymous`?`omit`:`same-origin`,t}function n(e){if(e.ep)return;e.ep=!0;let n=t(e);fetch(e.href,n)}})();var e=document.querySelector(`body`);function t(e){return(2**(1/12))**(e-49)*440}function n(){if(!e)return;let n=new window.AudioContext,r=n.createOscillator(),i=n.createGain();r.type=`sine`,r.detune.value=100,r.connect(i),i.connect(n.destination),r.start(0),e.onmousemove=t=>{i.gain.value=(e.clientHeight-t.y)/e.clientHeight};for(let n=20;n<88;n++){let r=document.createElement(`div`),i=document.createElement(`p`);i.innerText=Math.round(t(n)).toString(),i.style=`margin-top: ${n*10}px`,r.appendChild(i),r.style=`position: absolute; margin-left: ${t(n)-t(20)}px; width: 100%; height: 100%;background-color:rgb(${(n+8)/12*255%255},0,0);`,e.appendChild(r)}new WebSocket(`ws://192.168.4.1:81`).addEventListener(`message`,e=>{r.frequency.value=t(20)+parseInt(e.data)})}window.addEventListener(`keydown`,n),window.addEventListener(`click`,n);</script>
    <style rel="stylesheet" crossorigin>html,body{margin:0}html{height:100%}body{height:100%;display:flex}
/*$vite$:1*/</style>
  </head>
  <body>
    <div id="app"></div>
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
  Serial.println("Start loop");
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
  Serial.println(".");
  delay(2); // small yield to prevent watchdog resets
}