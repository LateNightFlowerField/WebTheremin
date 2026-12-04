import './style.css'

const body = document.querySelector("body") as HTMLBodyElement;
const canvas = document.getElementById('canvas') as HTMLCanvasElement;
const ctx = canvas.getContext('2d') as CanvasRenderingContext2D;
let x = 0;
let y = 0;
let min = -1;
let max = -1;
let wsValue = 0;
// Convert note number to frequency
function freq(n: number) {
    return Math.pow(Math.pow(2, 1 / 12), n - 49) * 440;
}
// Convert frequency to note number
function note(freq: number) { 
    return 12 * Math.log2(freq / 440) + 49;
}


type AnimatedOrb = {
  moveTo: (x: number, y: number) => void;
  stop: () => void;
};

function createAnimatedOrb(
  ctx: CanvasRenderingContext2D,
  x: number,
  y: number,
  radius = 18
): AnimatedOrb {
  let currentX = x;
  let currentY = y;
  let targetX = x;
  let targetY = y;
  let frameId = 0;
  let stopped = false;

  // Higher values move toward the target more quickly.
  const easing = 0.12;

  function drawOrb(cx: number, cy: number): void {
    const t = performance.now() / 1000;
    const pulse = 1 + Math.sin(t * 2.4) * 0.06;
    const r = radius * pulse;

    ctx.save();

    // Outer glow
    const glow = ctx.createRadialGradient(cx, cy, r * 0.25, cx, cy, r * 2.2);
    glow.addColorStop(0, "rgba(100, 210, 255, 0.35)");
    glow.addColorStop(1, "rgba(60, 120, 255, 0)");

    ctx.fillStyle = glow;
    ctx.beginPath();
    ctx.arc(cx, cy, r * 2.2, 0, Math.PI * 2);
    ctx.fill();

    // Orb body
    const orb = ctx.createRadialGradient(
      cx - r * 0.35,
      cy - r * 0.4,
      r * 0.08,
      cx,
      cy,
      r
    );
    orb.addColorStop(0, "#f4ffff");
    orb.addColorStop(0.22, "#9cecff");
    orb.addColorStop(0.65, "#398ee8");
    orb.addColorStop(1, "#172c9b");

    ctx.fillStyle = orb;
    ctx.beginPath();
    ctx.arc(cx, cy, r, 0, Math.PI * 2);
    ctx.fill();

    // Glossy highlight
    const highlight = ctx.createRadialGradient(
      cx - r * 0.35,
      cy - r * 0.42,
      0,
      cx - r * 0.35,
      cy - r * 0.42,
      r * 0.55
    );
    highlight.addColorStop(0, "rgba(255, 255, 255, 0.9)");
    highlight.addColorStop(1, "rgba(255, 255, 255, 0)");

    ctx.globalAlpha = 0.75;
    ctx.fillStyle = highlight;
    ctx.beginPath();
    ctx.ellipse(
      cx - r * 0.25,
      cy - r * 0.32,
      r * 0.34,
      r * 0.18,
      -Math.PI / 4,
      0,
      Math.PI * 2
    );
    ctx.fill();

    ctx.restore();
  }

  function animate(): void {
    if (stopped) return;

    currentX += (targetX - currentX) * easing;
    currentY += (targetY - currentY) * easing;
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    drawOrb(currentX, currentY);
    ctx.fillText(wsValue.toString(),0,0)
    frameId = requestAnimationFrame(animate);
  }

  frameId = requestAnimationFrame(animate);

  return {
    moveTo(newX: number, newY: number): void {
      targetX = newX;
      targetY = newY;
    },

    stop(): void {
      stopped = true;
      cancelAnimationFrame(frameId);
    },
  };
}

function mapRange(value: number): number {

  const t = (value - min) / (max - min);
  return canvas.width * t ** 2;
}


function init() {
    window.removeEventListener("keydown", init);
    window.removeEventListener("click", init);
    window.removeEventListener("touchstart", init);
    const audioCtx = new window.AudioContext();
    const oscillator = audioCtx.createOscillator();
    const gain = audioCtx.createGain();
    const orb = createAnimatedOrb(ctx, 120, 80, 16);
    oscillator.type = "sine";
    oscillator.detune.value = 100;
    oscillator.connect(gain);
    gain.connect(audioCtx.destination);
    oscillator.start(0);
    body.onmousemove = (e) => {
        // oscillator.frequency.value = freq(Math.floor((note(freq(20)+e.x))));
        // oscillator.frequency.value = freq(20) + e.x;
        y = Math.round(e.y);
        gain.gain.value = ((body.clientHeight - y) / body.clientHeight)*1.5;
        ctx.clearRect(0, 0, canvas.width, canvas.height);
        orb.moveTo(x,y);
    };
    const socket = new WebSocket("ws://192.168.4.1:81");

    // Connection opened
    socket.addEventListener("message", (event) => {
        wsValue = parseInt(event.data);
        if (min == -1 && wsValue > 100000) {
            min = wsValue;
        }
        if (wsValue > 100000) {
            max = Math.max(max,wsValue);
            min = Math.min(min,wsValue);
        }
        x = mapRange(wsValue);
        console.log(x);
        oscillator.frequency.value = freq(20+Math.floor(x/120));
        ctx.clearRect(0, 0, canvas.width, canvas.height);
        // ctx.fillRect((x/(4096/canvas.width))-5,y-5,10,10);
        orb.moveTo(x,y);
    });
}
window.addEventListener("keydown", init);
window.addEventListener("touchstart", init);
window.addEventListener("click", init);

canvas.width = window.innerWidth;
canvas.height = window.innerHeight;