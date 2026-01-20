#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_DRV2605.h>

// ------------------ DRV2605 ------------------
Adafruit_DRV2605 drv;

#define SDA_PIN 21
#define SCL_PIN 22

// ------------------ WiFi ------------------
const char* SSID = "iPhone";
const char* PASS = "esp32test";

// ------------------ Web Server ------------------
WebServer server(80);

// ------------------ Metronome state ------------------
volatile bool running = true;
volatile int vpm = 60;           // vibrations per minute
volatile uint8_t effect = 47;    // DRV2605 internal effect (47 = strong click)

unsigned long lastPulseMs = 0;

// Convert VPM to interval milliseconds
unsigned long intervalMsFromVPM(int _vpm) {
  if (_vpm < 1) _vpm = 1;
  if (_vpm > 600) _vpm = 600; // safety cap
  return (unsigned long)(60000UL / (unsigned long)_vpm);
}

// ------------------ Web UI (served from flash) ------------------
const char INDEX_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8" />
  <meta name="viewport" content="width=device-width,initial-scale=1" />
  <title>Haptic Controller</title>
  <style>
    :root{
      --bg: #0b1020;
      --card: rgba(255,255,255,0.06);
      --border: rgba(255,255,255,0.12);
      --text: rgba(255,255,255,0.92);
      --muted: rgba(255,255,255,0.68);
      --shadow: 0 20px 50px rgba(0,0,0,0.35);
      --radius: 18px;
      --focus: 0 0 0 3px rgba(255,255,255,0.14);
    }

    *{box-sizing:border-box}
    body{
      margin:0;
      min-height:100vh;
      display:grid;
      place-items:center;
      background: radial-gradient(900px 600px at 20% 10%, rgba(107,141,255,0.18), transparent 60%),
                  radial-gradient(900px 600px at 80% 70%, rgba(255,107,218,0.14), transparent 60%),
                  var(--bg);
      color:var(--text);
      font: 16px/1.4 system-ui, -apple-system, Segoe UI, Roboto, Arial, sans-serif;
      padding:24px;
    }

    .wrap{
      width:min(560px, 100%);
      text-align:center;
    }

    .title{
      font-size: 28px;
      letter-spacing: -0.02em;
      margin: 0 0 6px;
    }
    .subtitle{
      margin:0 0 18px;
      color:var(--muted);
      font-size:14px;
    }

    .card{
      background: var(--card);
      border: 1px solid var(--border);
      border-radius: var(--radius);
      padding: 18px;
      box-shadow: var(--shadow);
      backdrop-filter: blur(10px);
      -webkit-backdrop-filter: blur(10px);
      text-align:left;
    }

    .row{
      display:grid;
      gap:10px;
      margin-top:12px;
    }

    .two{
      display:grid;
      grid-template-columns: 1fr auto;
      gap:10px;
      align-items:center;
    }

    label{
      font-size:13px;
      color:var(--muted);
      display:flex;
      justify-content:space-between;
      gap:10px;
      align-items:baseline;
    }

    .value{
      color:var(--text);
      font-weight:600;
      font-size:13px;
      opacity:.92;
    }

    select, button, input[type="range"]{
      width:100%;
      border-radius: 14px;
      border: 1px solid var(--border);
      background: rgba(255,255,255,0.08);
      color: var(--text);
      padding: 12px 12px;
      font-size: 15px;
      outline:none;
    }

    select:focus, button:focus, input[type="range"]:focus{
      box-shadow: var(--focus);
    }

    /* Make range look cleaner (still lightweight) */
    input[type="range"]{
      padding: 12px 10px;
      height: 44px;
      -webkit-appearance: none;
      appearance: none;
    }
    input[type="range"]::-webkit-slider-runnable-track{
      height: 6px;
      border-radius: 999px;
      background: rgba(255,255,255,0.20);
      border: 1px solid rgba(255,255,255,0.12);
    }
    input[type="range"]::-webkit-slider-thumb{
      -webkit-appearance: none;
      appearance: none;
      width: 18px;
      height: 18px;
      margin-top: -7px;
      border-radius: 999px;
      background: rgba(255,255,255,0.90);
      border: 1px solid rgba(0,0,0,0.15);
    }
    input[type="range"]::-moz-range-track{
      height: 6px;
      border-radius: 999px;
      background: rgba(255,255,255,0.20);
      border: 1px solid rgba(255,255,255,0.12);
    }
    input[type="range"]::-moz-range-thumb{
      width: 18px;
      height: 18px;
      border-radius: 999px;
      background: rgba(255,255,255,0.90);
      border: 1px solid rgba(0,0,0,0.15);
    }

    button{
      cursor:pointer;
      border: 1px solid rgba(255,255,255,0.18);
      background: linear-gradient(180deg, rgba(255,255,255,0.14), rgba(255,255,255,0.08));
      font-weight: 700;
      transition: transform 120ms ease, opacity 120ms ease;
    }
    button:active{ transform: translateY(1px); }

    .btnRow{
      display:grid;
      grid-template-columns: 1fr 1fr;
      gap:10px;
      margin-top: 12px;
    }

    .secondary{
      font-weight: 650;
      background: rgba(255,255,255,0.06);
    }

    .hint{
      margin-top:10px;
      font-size:13px;
      color:var(--muted);
      text-align:center;
    }

    .toast{
      margin-top:12px;
      font-size: 13px;
      color: var(--muted);
      text-align:center;
      min-height: 18px;
    }
  </style>
</head>
<body>
  <main class="wrap">
    <h1 class="title">Metronome with haptic feedback</h1>
    <p class="subtitle">Pick an effect and set the tempo.</p>

    <section class="card" aria-label="Vibration">
      <div class="row">
        <div>
          <label for="effect">Effect</label>
          <select id="effect">
            <option value="1">Strong Buzz (short) — quick, solid vibration</option>
            <option value="7">Sharp Click — crisp “tap” feeling</option>
            <option value="10">Ramp Up — vibration increases smoothly</option>
            <option value="47" selected>Strong Click — punchy click</option>
            <option value="52">Double Click — two quick taps</option>
            <option value="60">Pulsing — rhythmic pulse</option>
            <option value="70">Transition — soft, subtle movement</option>
          </select>
        </div>

        <div>
          <label for="bpm">
            BPM
            <span class="value"><span id="bpmVal">60</span></span>
          </label>
          <input id="bpm" type="range" min="30" max="240" value="60" step="1" />
        </div>

        <div class="btnRow">
          <button id="btnStart" type="button">Start</button>
          <button id="btnStop" class="secondary" type="button" disabled>Stop</button>
        </div>
      </div>

      <div class="hint">Start plays one vibration per beat at your BPM.</div>
      <div class="toast" id="toast" role="status" aria-live="polite"></div>
    </section>
  </main>

  <script>
    const effectEl = document.getElementById('effect');
    const bpmEl = document.getElementById('bpm');
    const bpmValEl = document.getElementById('bpmVal');
    const btnStart = document.getElementById('btnStart');
    const btnStop = document.getElementById('btnStop');
    const toast = document.getElementById('toast');

    let timer = null;

    function setToast(msg){
      toast.textContent = msg;
      if (!msg) return;
      window.clearTimeout(setToast._t);
      setToast._t = window.setTimeout(() => toast.textContent = "", 1800);
    }

    function bpmToMs(bpm){
      // 60,000 ms per minute / BPM
      return Math.round(60000 / bpm);
    }

    async function triggerOnce(){
      const effect = effectEl.value;
      try {
        // Adjust endpoint to match your ESP32 route
        const res = await fetch(`/vibrate?effect=${encodeURIComponent(effect)}`, { method: 'GET' });
        if (!res.ok) throw new Error(`HTTP ${res.status}`);
      } catch (e) {
        setToast("Couldn’t reach ESP32. Check Wi-Fi / URL.");
        stop();
      }
    }

    function start(){
      if (timer) return;

      const bpm = Number(bpmEl.value);
      const ms = bpmToMs(bpm);

      btnStart.disabled = true;
      btnStop.disabled = false;

      // fire immediately, then on interval
      triggerOnce();
      timer = setInterval(triggerOnce, ms);

      setToast(`Running at ${bpm} BPM`);
    }

    function stop(){
      if (timer){
        clearInterval(timer);
        timer = null;
      }
      btnStart.disabled = false;
      btnStop.disabled = true;
      setToast("Stopped");
    }

    bpmEl.addEventListener('input', () => {
      bpmValEl.textContent = bpmEl.value;

      // if running, update interval live
      if (timer){
        clearInterval(timer);
        timer = setInterval(triggerOnce, bpmToMs(Number(bpmEl.value)));
        setToast(`Running at ${bpmEl.value} BPM`);
      }
    });

    btnStart.addEventListener('click', start);
    btnStop.addEventListener('click', stop);

    // Nice: stop if user leaves the page
    window.addEventListener('beforeunload', stop);
  </script>
</body>
</html>
)HTML";

// ------------------ Handlers ------------------
void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleState() {
  // minimal JSON (no ArduinoJson dependency)
  String json = "{";
  json += "\"running\":"; json += (running ? "true" : "false");
  json += ",\"vpm\":";     json += vpm;
  json += ",\"effect\":";  json += effect;
  json += ",\"ip\":\"";    json += WiFi.localIP().toString(); json += "\"";
  json += "}";
  server.send(200, "application/json", json);
}

void handleSet() {
  bool changed = false;

  if (server.hasArg("vpm")) {
    int newVPM = server.arg("vpm").toInt();
    if (newVPM < 1) newVPM = 1;
    if (newVPM > 600) newVPM = 600;
    vpm = newVPM;
    changed = true;
  }

  if (server.hasArg("run")) {
    int r = server.arg("run").toInt();
    running = (r != 0);
    changed = true;
  }

  if (server.hasArg("effect")) {
    int e = server.arg("effect").toInt();
    if (e < 1) e = 1;
    if (e > 123) e = 123;
    effect = (uint8_t)e;
    changed = true;
  }

  // reset timing on change so it doesn't "double-hit"
  if (changed) {
    lastPulseMs = millis();
  }

  server.send(200, "text/plain", "OK");
}

// ------------------ Setup & Loop ------------------
void setup() {
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);

  if (!drv.begin()) {
    Serial.println("DRV2605L not found!");
    while (1) {}
  }

  drv.selectLibrary(1);            // internal effects library
  drv.setMode(DRV2605_MODE_INTTRIG);

  // WiFi connect
  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID, PASS);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Connected! IP: ");
  Serial.println(WiFi.localIP());

  // Routes
  server.on("/", HTTP_GET, handleRoot);
  server.on("/state", HTTP_GET, handleState);
  server.on("/set", HTTP_POST, handleSet);

  // Nice to have: allow simple GET testing from browser too
  server.on("/set", HTTP_GET, []() {
    server.send(405, "text/plain", "Use POST /set?... (Tip: you can still test via browser, but spec is POST)");
  });

  server.begin();
  Serial.println("Web server started. Open the IP in your browser.");
}

void loop() {
  server.handleClient();

  if (!running) return;

  unsigned long now = millis();
  unsigned long interval = intervalMsFromVPM(vpm);

  if (now - lastPulseMs >= interval) {
    lastPulseMs = now;

    drv.setWaveform(0, effect); // chosen effect (47 = strong click)
    drv.setWaveform(1, 0);      // end
    drv.go();
  }
}
