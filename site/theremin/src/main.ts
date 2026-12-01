import './style.css'

const body = document.querySelector("body");
// Convert note number to frequency
function freq(n: number) {
    return Math.pow(Math.pow(2, 1 / 12), n - 49) * 440;
}
// Convert frequency to note number
function note(freq: number) { 
    return 12 * Math.log2(freq / 440) + 49;
}
function init() {
    if (!body)
        return;
    const audioCtx = new window.AudioContext();
    const oscillator = audioCtx.createOscillator();
    const gain = audioCtx.createGain();
    oscillator.type = "sine";
    oscillator.detune.value = 100;
    oscillator.connect(gain);
    gain.connect(audioCtx.destination);
    oscillator.start(0);
    body.onmousemove = (e) => {
        // oscillator.frequency.value = freq(Math.floor((note(freq(20)+e.x))));
        // oscillator.frequency.value = freq(20) + e.x;
        gain.gain.value = (body.clientHeight - e.y) / body.clientHeight;
    };
    // Draw note boundaries 
    for (let n = 20; n < 88; n++) {
        let div = document.createElement('div');
        let label = document.createElement('p');
        label.innerText = Math.round(freq(n)).toString();
        label.style = `margin-top: ${n * 10}px`;
        div.appendChild(label);
        div.style = `position: absolute; margin-left: ${freq(n) - freq(20)}px; width: 100%; height: 100%;background-color:rgb(${((n + 8) / 12 * 255) % 255},0,0);`;
        body.appendChild(div);
    }
    // Create WebSocket connection.
    const socket = new WebSocket("ws://192.168.4.1:81");

    // Connection opened
    socket.addEventListener("message", (event) => {
        oscillator.frequency.value = freq(20) + parseInt(event.data);
    });
}
window.addEventListener("keydown", init);
window.addEventListener("click", init);
