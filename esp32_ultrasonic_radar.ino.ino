#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

// Wi-Fi Settings (ESP32 creates its own Access Point) 
const char* ssid = "ESP32-Radar";
const char* password = ""; // Open network for quick connection (or set min. 8 chars)

WebServer server(80);
Servo radarServo;

//  Hardware Pins 
const int servoPin = 13; // D13
const int trigPin  = 5;  // D5
const int echoPin  = 18; // D18 (via 3x 1kΩ voltage divider)

//  Scanning Variables 
int currentAngle = 0;
int stepSize = 2;             // Scanning speed / resolution (degrees per step)
int currentDistance = -1;
bool sweepingUp = true;
bool scanningActive = true;

unsigned long lastStepTime = 0;
const unsigned long scanInterval = 40; // ms between steps

//  Distance Measurement Function (cm) 
int measureDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // 25ms timeout (~4m max) to avoid blocking the web server
  long duration = pulseIn(echoPin, HIGH, 25000);
  if (duration == 0) return -1;

  int cm = duration * 0.034 / 2;
  if (cm > 200) return -1; // Ignore readings beyond 200 cm
  return cm;
}

//  Web Interface (HTML + CSS + JS Canvas Radar) 
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP32 Ultrasonic Radar</title>
  <style>
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body {
      background-color: #050a07;
      color: #00ff66;
      font-family: 'Courier New', monospace;
      display: flex;
      flex-direction: column;
      align-items: center;
      justify-content: center;
      min-height: 100vh;
      padding: 15px;
    }
    h1 {
      font-size: 1.4rem;
      margin-bottom: 10px;
      text-shadow: 0 0 10px rgba(0, 255, 102, 0.7);
      letter-spacing: 2px;
    }
    canvas {
      background: radial-gradient(circle at 50% 100%, #061c10 0%, #030a06 70%);
      border: 1px solid #00ff6644;
      border-radius: 12px;
      max-width: 100%;
      box-shadow: 0 0 25px rgba(0, 255, 102, 0.15);
    }
    .info {
      display: flex;
      gap: 25px;
      margin-top: 15px;
      font-size: 1.1rem;
      background: #07140c;
      padding: 10px 20px;
      border: 1px solid #00ff6644;
      border-radius: 8px;
    }
    .controls {
      margin-top: 12px;
      display: flex;
      gap: 10px;
      align-items: center;
    }
    button {
      background: #0b2415;
      color: #00ff66;
      border: 1px solid #00ff66;
      padding: 8px 18px;
      border-radius: 6px;
      cursor: pointer;
      font-family: inherit;
      font-size: 0.95rem;
      transition: 0.2s;
    }
    button:hover { background: #00ff66; color: #050a07; }
    select {
      background: #0b2415;
      color: #00ff66;
      border: 1px solid #00ff66;
      padding: 8px;
      border-radius: 6px;
      font-family: inherit;
    }
  </style>
</head>
<body>
  <h1>ESP32 ULTRASONIC RADAR</h1>
  <canvas id="radar" width="760" height="420"></canvas>

  <div class="info">
    <div>Angle: <span id="angle">--</span>&deg;</div>
    <div>Distance: <span id="dist">--</span> cm</div>
  </div>

  <div class="controls">
    <button id="toggleBtn" onclick="toggleScan()">STOP</button>
    <label for="rangeSel">Range:</label>
    <select id="rangeSel" onchange="maxDist = parseInt(this.value)">
      <option value="50">50 cm</option>
      <option value="100" selected>100 cm</option>
      <option value="150">150 cm</option>
      <option value="200">200 cm</option>
    </select>
  </div>

  <script>
    const canvas = document.getElementById('radar');
    const ctx = canvas.getContext('2d');
    const cx = canvas.width / 2;
    const cy = canvas.height - 20;
    const R = 360;

    let maxDist = 100; // cm
    let currentAngle = 90;
    let currentDist = -1;
    let trail = []; // Stores detected objects (angle, distance, alpha)

    function drawRadarBase() {
      ctx.fillStyle = 'rgba(5, 10, 7, 0.25)';
      ctx.fillRect(0, 0, canvas.width, canvas.height);

      ctx.strokeStyle = 'rgba(0, 255, 102, 0.28)';
      ctx.lineWidth = 1;

      // Concentric range arcs (25%, 50%, 75%, 100%)
      for (let i = 1; i <= 4; i++) {
        ctx.beginPath();
        ctx.arc(cx, cy, (R / 4) * i, Math.PI, 0, false);
        ctx.stroke();

        ctx.fillStyle = 'rgba(0, 255, 102, 0.7)';
        ctx.font = '12px Courier New';
        ctx.fillText(Math.round((maxDist / 4) * i) + 'cm', cx + (R / 4) * i - 36, cy - 6);
      }

      // Angle grid lines (0, 30, 60, 90, 120, 150, 180)
      for (let a = 0; a <= 180; a += 30) {
        const rad = a * Math.PI / 180;
        const x = cx - Math.cos(rad) * R;
        const y = cy - Math.sin(rad) * R;
        ctx.beginPath();
        ctx.moveTo(cx, cy);
        ctx.lineTo(x, y);
        ctx.stroke();

        const tx = cx - Math.cos(rad) * (R + 20) - 10;
        const ty = cy - Math.sin(rad) * (R + 16) + 5;
        ctx.fillText(a + '°', tx, ty);
      }
    }

    function drawSweep() {
      const rad = currentAngle * Math.PI / 180;
      const x = cx - Math.cos(rad) * R;
      const y = cy - Math.sin(rad) * R;

      // Main green sweep line
      ctx.strokeStyle = '#00ff66';
      ctx.lineWidth = 2.5;
      ctx.beginPath();
      ctx.moveTo(cx, cy);
      ctx.lineTo(x, y);
      ctx.stroke();

      // Draw detected object markers with fade-out trail
      for (let i = trail.length - 1; i >= 0; i--) {
        const p = trail[i];
        p.alpha -= 0.015;
        if (p.alpha <= 0) {
          trail.splice(i, 1);
          continue;
        }
        const pr = p.angle * Math.PI / 180;
        const pxDist = (p.dist / maxDist) * R;
        if (pxDist <= R) {
          const px = cx - Math.cos(pr) * pxDist;
          const py = cy - Math.sin(pr) * pxDist;

          ctx.fillStyle = `rgba(255, 50, 50, ${p.alpha})`;
          ctx.beginPath();
          ctx.arc(px, py, 6, 0, 2 * Math.PI);
          ctx.fill();
        }
      }
    }

    async function fetchData() {
      try {
        const res = await fetch('/data');
        const json = await res.json();
        currentAngle = json.angle;
        currentDist = json.dist;

        document.getElementById('angle').innerText = currentAngle;
        document.getElementById('dist').innerText = (currentDist > 0) ? currentDist : 'Out of range';

        if (currentDist > 0 && currentDist <= maxDist) {
          trail.push({ angle: currentAngle, dist: currentDist, alpha: 1.0 });
        }
      } catch (e) {}

      drawRadarBase();
      drawSweep();
    }

    async function toggleScan() {
      const res = await fetch('/toggle');
      const state = await res.text();
      document.getElementById('toggleBtn').innerText = (state === 'ON') ? 'STOP' : 'START';
    }

    setInterval(fetchData, 60);
  </script>
</body>
</html>
)rawliteral";

// --- Web Server Routes ---
void handleRoot() {
  server.send(200, "text/html", index_html);
}

void handleData() {
  String json = "{\"angle\":" + String(currentAngle) + ",\"dist\":" + String(currentDistance) + "}";
  server.send(200, "application/json", json);
}

void handleToggle() {
  scanningActive = !scanningActive;
  server.send(200, "text/plain", scanningActive ? "ON" : "OFF");
}

void setup() {
  Serial.begin(115200);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  radarServo.setPeriodHertz(50);
  radarServo.attach(servoPin, 500, 2400);
  radarServo.write(90);

  // Start Wi-Fi Access Point
  WiFi.softAP(ssid, password);
  Serial.println("\nWi-Fi Access Point started!");
  Serial.print("Network name: ");
  Serial.println(ssid);
  Serial.print("Open in browser: http://");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.on("/toggle", handleToggle);
  server.begin();
}

void loop() {
  server.handleClient();

  if (scanningActive && (millis() - lastStepTime >= scanInterval)) {
    lastStepTime = millis();

    radarServo.write(currentAngle);
    currentDistance = measureDistance();

    if (sweepingUp) {
      currentAngle += stepSize;
      if (currentAngle >= 180) {
        currentAngle = 180;
        sweepingUp = false;
      }
    } else {
      currentAngle -= stepSize;
      if (currentAngle <= 0) {
        currentAngle = 0;
        sweepingUp = true;
      }
    }
  }
}