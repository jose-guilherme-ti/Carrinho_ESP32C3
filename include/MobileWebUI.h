#pragma once
#include <Arduino.h>

static const char MOBILE_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
   <head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
    <title>Carrinho RC</title>
    <style>
      * {
        box-sizing: border-box;
        -webkit-tap-highlight-color: transparent
      }
      body {
        margin: 0;
        background: #111;
        color: #f5f5f5;
        font-family: Arial, sans-serif;
        text-align: center;
        overscroll-behavior: none
      }
      .wrap {
        max-width: 720px;
        margin: auto;
        padding: 12px 14px 26px
      }
      h1 {
        font-size: 20px;
        margin: 4px 0;
        color: #ffffff
      }
      .status {
        font-size: 13px; 
        font-weight: bold;
        color: #b8b8b8;
        margin: 6px 0 10px
      }
      .status.connected {
        color: #42e85f
      }
      .tabs {
        display: flex;
        gap: 8px;
        margin-bottom: 14px;
        background: #1c1c1c;
        padding: 5px;
        border-radius: 12px
      }
      .tab {
        flex: 1;
        padding: 10px;
        border: 0;
        border-radius: 9px;
        font-size: 14px;
        font-weight: bold;
        color: #aaa;
        background: transparent;
        cursor: pointer
      }
      .tab.active {
        background: #2f2f2f;
        color: #fff;
        box-shadow: 0 2px 6px rgba(0,0,0,.4)
      }
      .panel { display: none }
      .panel.active { display: block }

      /* CONTROLES PILOTAGEM */
      #drivePanel { touch-action: none }
      .controls {
        display: flex;
        justify-content: center;
        align-items: center;
        gap: 34px;
        margin: 18px auto 16px;
        flex-wrap: wrap
      }
      .control {
        width: min(38vw, 240px);
        min-width: 145px
      }
      .label {
        font-size: 14px;
        font-weight: bold;
        color: #f0f0f0;
        margin-bottom: 10px
      }
      .value {
        font-size: 17px;
        font-weight: bold;
        color: #ffffff;
        margin-top: 10px
      }
      .joystick {
        position: relative;
        width: 100%;
        aspect-ratio: 1;
        border-radius: 50%;
        background: radial-gradient(circle at 50% 45%, #555 0, #363636 40%, #202020 72%, #151515 100%);
        box-shadow: inset 0 0 18px #000, 0 8px 22px rgba(0, 0, 0, .35);
        touch-action: none;
        user-select: none
      }
      .joystick:after {
        content: "";
        position: absolute;
        left: 50%;
        top: 50%;
        width: 52%;
        height: 52%;
        transform: translate(-50%, -50%);
        border-radius: 50%;
        border: 2px solid rgba(255, 255, 255, .10);
        pointer-events: none
      }
      .stick {
        position: absolute;
        left: 50%;
        top: 50%;
        width: 38%;
        aspect-ratio: 1;
        transform: translate(-50%, -50%);
        border-radius: 50%;
        background: radial-gradient(circle at 38% 30%, #8d8d8d 0, #5b5b5b 28%, #2c2c2c 72%);
        box-shadow: 0 8px 16px rgba(0, 0, 0, .55), inset 0 0 12px rgba(255, 255, 255, .18);
        pointer-events: none
      }
      .stick.active {
        background: radial-gradient(circle at 38% 30%, #7dff9a 0, #20b84c 32%, #075e22 75%)
      }
      .btn {
        border: 0;
        border-radius: 14px;
        padding: 15px 14px;
        font-size: 16px;
        font-weight: bold;
        color: white;
        background: #333;
        user-select: none;
        width: 100%;
        margin-top: 10px;
        cursor: pointer
      }
      #rev {
        background: #3a3a3a;
        border: 2px solid #666;
      }
      #rev.active {
        background: #20b84c;
        border: 2px solid #1ea857;
      }
      .stop { background: #8b2525 }

      /* PAINEL CONFIGURACAO GYRO V5 */
      .card {
        background: #1b1b1b;
        border: 1px solid #2e2e2e;
        border-radius: 14px;
        padding: 14px;
        margin-bottom: 12px;
        text-align: left
      }
      .card-title {
        font-size: 13px;
        text-transform: uppercase;
        letter-spacing: 0.5px;
        color: #9e9e9e;
        margin-bottom: 10px;
        font-weight: bold
      }
      .preset-row {
        display: flex;
        gap: 10px
      }
      .preset-btn {
        flex: 1;
        padding: 14px 10px;
        border-radius: 12px;
        border: 2px solid #3a3a3a;
        background: #252525;
        color: #fff;
        font-weight: bold;
        font-size: 15px;
        cursor: pointer;
        text-align: center
      }
      .preset-btn small {
        display: block;
        font-weight: normal;
        font-size: 11px;
        color: #aaa;
        margin-top: 3px
      }
      .preset-btn.selected {
        border-color: #20b84c;
        background: #14381f
      }
      .slider-group { margin-bottom: 14px }
      .slider-header {
        display: flex;
        justify-content: space-between;
        font-size: 14px;
        font-weight: bold;
        margin-bottom: 6px
      }
      .slider-val { color: #42e85f }
      input[type=range] {
        width: 100%;
        accent-color: #20b84c;
        height: 6px;
        background: #333;
        border-radius: 5px
      }
      .action-row {
        display: flex;
        gap: 10px;
        margin-top: 6px
      }
      .action-btn {
        flex: 1;
        padding: 13px 10px;
        border-radius: 12px;
        border: 0;
        font-size: 14px;
        font-weight: bold;
        color: #fff;
        background: #2e4a7d;
        cursor: pointer
      }
      .action-btn.warn { background: #7a4b16 }
      .action-btn.save { background: #1e8e42; width: 100%; margin-top: 4px; font-size: 15px }
      .toast {
        font-size: 13px;
        color: #42e85f;
        text-align: center;
        min-height: 18px;
        margin-top: 8px;
        font-weight: bold
      }
      @media(max-width:430px) {
        .controls { gap: 18px; margin-top: 12px }
        .control { width: 42vw; min-width: 0 }
      }
    </style>
  </head>
  <body>
    <div class="wrap">
      <h1>🚗 CARRINHO RC</h1>
      <div id="status" class="status">● PRONTO</div>

      <div class="tabs">
        <button id="tabDrive" class="tab active" onclick="switchTab('drive')">🎮 PILOTAR</button>
        <button id="tabConfig" class="tab" onclick="switchTab('config')">⚙️ GYRO V5 / CONFIG</button>
      </div>

      <!-- ABA 1: CONTROLE -->
      <div id="drivePanel" class="panel active">
        <div class="controls">
          <div class="control">
            <div class="label">DIREÇÃO</div>
            <div id="steerPad" class="joystick">
              <div id="steerStick" class="stick"></div>
            </div>
            <div id="steerVal" class="value">CENTRO • 90°</div>
          </div>
          <div class="control">
            <div class="label">ACELERADOR / FREIO</div>
            <div id="throttlePad" class="joystick">
              <div id="throttleStick" class="stick"></div>
            </div>
            <div id="throttleVal" class="value">NEUTRO • 0%</div>
          </div>
        </div>
        <button id="rev" class="btn reverse">RÉ: DESLIGADA</button>
        <button id="stop" class="btn stop">🛑 PARAR / LIBERAR CONTROLE</button>
      </div>

      <!-- ABA 2: CONFIGURAÇÕES DASMIKRO V5 -->
      <div id="configPanel" class="panel">
        <div class="card">
          <div class="card-title">1. Perfil Rápido por Escala (Salva na NVS)</div>
          <div class="preset-row">
            <button id="btn43" class="preset-btn" onclick="setScale(43)">
              ESCALA 1/43
              <small>Retorno 20.0 • Int 0.03 • ±35°</small>
            </button>
            <button id="btn24" class="preset-btn" onclick="setScale(24)">
              ESCALA 1/24
              <small>Retorno 14.0 • Int 0.10 • ±40°</small>
            </button>
          </div>
        </div>

        <div class="card">
          <div class="card-title">2. Ajuste Fino DasMikro V5</div>

          <div class="slider-group">
            <div class="slider-header">
              <span>Ganho do Gyro (Gain)</span>
              <span id="lblGain" class="slider-val">60%</span>
            </div>
            <input id="rngGain" type="range" min="0" max="100" value="60" oninput="updateLabels()">
          </div>

          <div class="slider-group">
            <div class="slider-header">
              <span>Velocidade Retorno (Return Rate)</span>
              <span id="lblRet" class="slider-val">20.0</span>
            </div>
            <input id="rngRet" type="range" min="4" max="30" step="0.5" value="20" oninput="updateLabels()">
          </div>

          <div class="slider-group">
            <div class="slider-header">
              <span>Sustentação Curva (I-Gain)</span>
              <span id="lblIg" class="slider-val">0.03</span>
            </div>
            <input id="rngIg" type="range" min="0" max="0.30" step="0.01" value="0.03" oninput="updateLabels()">
          </div>

          <div class="slider-group">
            <div class="slider-header">
              <span>Limite Correção (EPA Gyro)</span>
              <span id="lblEpa" class="slider-val">35°</span>
            </div>
            <input id="rngEpa" type="range" min="10" max="55" step="1" value="35" oninput="updateLabels()">
          </div>

          <button class="action-btn save" onclick="applyCustom()">✔️ APLICAR AJUSTE FINO</button>
        </div>

        <div class="card">
          <div class="card-title">3. Sensores e Diagnóstico</div>
          <div class="action-row">
            <button class="action-btn warn" onclick="calibrateGyro()">🎯 CALIBRAR GYRO (c)</button>
            <button id="btnLog" class="action-btn" onclick="toggleLog()">📟 LOG SERIAL: ON (d)</button>
          </div>
          <div id="toast" class="toast"></div>
        </div>
      </div>
    </div>

    <script>
      let s = 90, a = 0, f = 0, r = 0;
      let drivingMobile = false;

      const steerPad = document.querySelector('#steerPad'),
            throttlePad = document.querySelector('#throttlePad');
      const steerStick = document.querySelector('#steerStick'),
            throttleStick = document.querySelector('#throttleStick');
      const steerVal = document.querySelector('#steerVal'),
            throttleVal = document.querySelector('#throttleVal');
      const rev = document.querySelector('#rev'),
            stopBtn = document.querySelector('#stop'),
            status = document.querySelector('#status');

      function switchTab(tab) {
        document.getElementById('tabDrive').classList.toggle('active', tab === 'drive');
        document.getElementById('tabConfig').classList.toggle('active', tab === 'config');
        document.getElementById('drivePanel').classList.toggle('active', tab === 'drive');
        document.getElementById('configPanel').classList.toggle('active', tab === 'config');
        if (tab === 'config') {
          if (drivingMobile) {
            drivingMobile = false;
            fetch('/stop', { method: 'POST' }).catch(()=>{});
          }
          loadConfig();
        }
      }

      function showToast(msg) {
        const t = document.getElementById('toast');
        t.textContent = msg;
        setTimeout(() => { if (t.textContent === msg) t.textContent = ''; }, 3000);
      }

      function updateLabels() {
        document.getElementById('lblGain').textContent = document.getElementById('rngGain').value + '%';
        document.getElementById('lblRet').textContent = parseFloat(document.getElementById('rngRet').value).toFixed(1);
        document.getElementById('lblIg').textContent = parseFloat(document.getElementById('rngIg').value).toFixed(2);
        document.getElementById('lblEpa').textContent = document.getElementById('rngEpa').value + '°';
      }

      function loadConfig() {
        fetch('/config', { cache: 'no-store' })
          .then(res => res.json())
          .then(cfg => {
            document.getElementById('btn43').classList.toggle('selected', cfg.scale === 43);
            document.getElementById('btn24').classList.toggle('selected', cfg.scale === 24);
            document.getElementById('rngGain').value = cfg.gain;
            document.getElementById('rngRet').value = cfg.ret;
            document.getElementById('rngIg').value = cfg.ig;
            document.getElementById('rngEpa').value = cfg.epa;
            document.getElementById('btnLog').textContent = '📟 LOG SERIAL: ' + (cfg.log ? 'ON (d)' : 'OFF (d)');
            updateLabels();
          }).catch(() => {});
      }

      function setScale(sc) {
        fetch(`/set_config?scale=${sc}`, { cache: 'no-store' })
          .then(() => {
            loadConfig();
            showToast(`Perfil 1/${sc} ativado e salvo!`);
          });
      }

      function applyCustom() {
        const g = document.getElementById('rngGain').value;
        const ret = document.getElementById('rngRet').value;
        const ig = document.getElementById('rngIg').value;
        const epa = document.getElementById('rngEpa').value;
        fetch(`/set_config?gain=${g}&ret=${ret}&ig=${ig}&epa=${epa}`, { cache: 'no-store' })
          .then(() => {
            document.getElementById('btn43').classList.remove('selected');
            document.getElementById('btn24').classList.remove('selected');
            showToast('Ajuste fino aplicado ao Gyro!');
          });
      }

      function calibrateGyro() {
        showToast('Calibrando... mantenha o carrinho parado!');
        fetch('/set_config?cal=1', { cache: 'no-store' })
          .then(() => showToast('MPU6050 recalibrado com sucesso!'));
      }

      function toggleLog() {
        fetch('/set_config?toggle_log=1', { cache: 'no-store' })
          .then(() => {
            loadConfig();
            showToast('Status do log Serial alternado!');
          });
      }

      function ui() {
        if (s > 90) {
          steerVal.textContent = 'DIREITA • ' + s + '°';
          steerStick.classList.add('active');
        } else if (s < 90) {
          steerVal.textContent = 'ESQUERDA • ' + s + '°';
          steerStick.classList.add('active');
        } else {
          steerVal.textContent = 'CENTRO • 90°';
          steerStick.classList.remove('active');
        }

        if (a > 0) {
          throttleVal.textContent = 'ACELERANDO • ' + a + '%';
          throttleStick.classList.add('active');
        } else if (f > 0) {
          throttleVal.textContent = 'FREIO • ' + f + '%';
          throttleStick.classList.remove('active');
        } else {
          throttleVal.textContent = 'NEUTRO • 0%';
          throttleStick.classList.remove('active');
        }

        rev.textContent = 'RÉ: ' + (r ? 'LIGADA' : 'DESLIGADA');
        rev.classList.toggle('active', r);
      }

      function moveStick(stick, x, y) {
        stick.style.left = (50 + x) + '%';
        stick.style.top = (50 + y) + '%';
      }

      function resetSteer() { s = 90; moveStick(steerStick, 0, 0); ui(); send(); }
      function resetThrottle() { a = 0; f = 0; moveStick(throttleStick, 0, 0); ui(); send(); }

      function setupSteering() {
        let active = false;
        function update(e) {
          if (!active) return;
          drivingMobile = true;
          const rect = steerPad.getBoundingClientRect();
          let x = (e.clientX - (rect.left + rect.width / 2)) / (rect.width / 2);
          x = Math.max(-1, Math.min(1, x));
          moveStick(steerStick, x * 30, 0);
          s = Math.round(90 + x * 90);
          ui();
        }
        steerPad.addEventListener('pointerdown', e => { active = true; steerPad.setPointerCapture(e.pointerId); update(e); });
        steerPad.addEventListener('pointermove', update);
        steerPad.addEventListener('pointerup', () => { active = false; resetSteer(); });
        steerPad.addEventListener('pointercancel', () => { active = false; resetSteer(); });
      }

      function setupThrottle() {
        let active = false;
        function update(e) {
          if (!active) return;
          drivingMobile = true;
          const rect = throttlePad.getBoundingClientRect();
          let y = (e.clientY - (rect.top + rect.height / 2)) / (rect.height / 2);
          y = Math.max(-1, Math.min(1, y));
          moveStick(throttleStick, 0, y * 30);
          if (y < 0) { a = Math.round(-y * 100); f = 0; }
          else { f = Math.round(y * 100); a = 0; }
          ui();
        }
        throttlePad.addEventListener('pointerdown', e => { active = true; throttlePad.setPointerCapture(e.pointerId); update(e); });
        throttlePad.addEventListener('pointermove', update);
        throttlePad.addEventListener('pointerup', () => { active = false; resetThrottle(); });
        throttlePad.addEventListener('pointercancel', () => { active = false; resetThrottle(); });
      }

      function send() {
        if (!drivingMobile) return;
        fetch(`/command?s=${s}&a=${a}&f=${f}&r=${r}`, { cache: 'no-store' })
          .then(() => {
            status.textContent = '● CONECTADO - MODO CELULAR';
            status.classList.add('connected');
          }).catch(() => {
            status.textContent = '● SEM CONEXÃO';
            status.classList.remove('connected');
          });
      }

      setInterval(send, 80);

      rev.onclick = () => { drivingMobile = true; r = r ? 0 : 1; ui(); send(); };
      stopBtn.onclick = () => {
        drivingMobile = false;
        s = 90; a = 0; f = 0; r = 0;
        moveStick(steerStick, 0, 0);
        moveStick(throttleStick, 0, 0);
        ui();
        status.textContent = '● LIBERADO (UDP/CONTROLE ATIVO)';
        status.classList.remove('connected');
        fetch('/stop', { method: 'POST', cache: 'no-store' }).catch(() => {});
      };

      window.addEventListener('pagehide', () => navigator.sendBeacon('/stop'));
      setupSteering();
      setupThrottle();
      ui();
      loadConfig();
    </script>
  </body>
</html>
)rawliteral";
