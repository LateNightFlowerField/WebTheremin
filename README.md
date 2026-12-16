# Web Theremin

A digital theremin played using a pitch antenna and a volume antenna. Users connect to the ESP32 via Wi-Fi and then navigate to a website which produces the audio.

## Hardware
- [ ] ESP32 Makerboard
- [ ] Breadboard Circut
- [ ] Pitch Antenna

## Software
- [ ] Wi-Fi AP
- [ ] Web Page Server
- [ ] JS Theremin (Using Web Audio API)
- [ ] HTML Page
- [ ] Antenna Read + Transmit code

## How-To

- In `site/theremin` folder run `npm run build` to compile site
- Copy `index.html` from `/dist` into `main.cpp`
- Flash maker board code using PlatfromIO from [project](arduino/WebTheremin)
- Connect maker board to power
- Connect bread board circuit to bread board via jumper wires
- Clip onto antenna with alligator clip
- Connect to "WebTheremin" network
- Navigate to [http://192.168.4.1](http://192.168.4.1)
- Play the theremin!
