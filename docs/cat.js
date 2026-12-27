const cat = document.querySelector(".cat");
const canvas = cat.querySelector("canvas");
const poster = cat.querySelector("img");
const download = document.querySelector(".download");
const reduceMotion = matchMedia("(prefers-reduced-motion: reduce)");
const context = canvas.getContext("2d");
const sheet = new Image();

const fps = 24;
const waveFrames = 76;
const nodFrames = 24;
const columns = 10;
const frameSize = canvas.width;
let waveStart = 0;
let nodStart = null;
let previousFrame = -1;
let animationRequest = 0;

function drawFrame(frame) {
  if (frame === previousFrame) return;

  const x = (frame % columns) * frameSize;
  const y = Math.floor(frame / columns) * frameSize;
  context.clearRect(0, 0, frameSize, frameSize);
  context.drawImage(sheet, x, y, frameSize, frameSize, 0, 0, frameSize, frameSize);
  previousFrame = frame;
}

function tick(now) {
  if (nodStart !== null) {
    const frame = Math.floor((now - nodStart) * fps / 1000);
    if (frame < nodFrames) {
      drawFrame(waveFrames + Math.max(0, frame));
      animationRequest = requestAnimationFrame(tick);
      return;
    }
    nodStart = null;
    waveStart = now;
  }

  const waveFrame = Math.floor((now - waveStart) * fps / 1000) % waveFrames;
  drawFrame(waveFrame);
  animationRequest = requestAnimationFrame(tick);
}

function syncMotion() {
  cancelAnimationFrame(animationRequest);
  nodStart = null;
  const animate = context && sheet.complete && sheet.naturalWidth && !reduceMotion.matches;
  canvas.hidden = !animate;
  poster.hidden = Boolean(animate);
  if (animate) {
    drawFrame(0);
    waveStart = performance.now();
    animationRequest = requestAnimationFrame(tick);
  }
}

function sayYes() {
  if (canvas.hidden || nodStart !== null) return;
  nodStart = performance.now();
}

download.addEventListener("pointerenter", sayYes);
download.addEventListener("focus", () => {
  if (download.matches(":focus-visible")) sayYes();
});
reduceMotion.addEventListener("change", syncMotion);
sheet.addEventListener("load", syncMotion);
sheet.src = "assets/cat-frames.png";
