let s = 90, a = 0, f = 0, r = 0;
let drivingMobile = false;

// Estado simulado para permitir teste local offline no navegador (file://)
const isLocalPreview = window.location.protocol === 'file:';
let mockCfg = {
  scale: 43,
  gain: 60,
  ret: 20.0,
  ig: 0.03,
  epa: 35,
  log: true
};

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
      if (!isLocalPreview) {
        fetch('/stop', { method: 'POST' }).catch(() => {});
      }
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

function applyCfgToUI(cfg) {
  document.getElementById('btn43').classList.toggle('selected', cfg.scale === 43);
  document.getElementById('btn24').classList.toggle('selected', cfg.scale === 24);
  document.getElementById('rngGain').value = cfg.gain;
  document.getElementById('rngRet').value = cfg.ret;
  document.getElementById('rngIg').value = cfg.ig;
  document.getElementById('rngEpa').value = cfg.epa;
  document.getElementById('btnLog').textContent = '📟 LOG SERIAL: ' + (cfg.log ? 'ON (d)' : 'OFF (d)');
  updateLabels();
}

function loadConfig() {
  if (isLocalPreview) {
    applyCfgToUI(mockCfg);
    return;
  }
  fetch('/config', { cache: 'no-store' })
    .then(res => res.json())
    .then(cfg => applyCfgToUI(cfg))
    .catch(() => applyCfgToUI(mockCfg));
}

function setScale(sc) {
  if (isLocalPreview) {
    if (sc === 24) {
      mockCfg = { ...mockCfg, scale: 24, gain: 70, ret: 14.0, ig: 0.10, epa: 40 };
    } else {
      mockCfg = { ...mockCfg, scale: 43, gain: 60, ret: 20.0, ig: 0.03, epa: 35 };
    }
    applyCfgToUI(mockCfg);
    showToast(`[SIMULADO] Perfil 1/${sc} ativado!`);
    return;
  }
  fetch(`/set_config?scale=${sc}`, { cache: 'no-store' })
    .then(() => {
      loadConfig();
      showToast(`Perfil 1/${sc} ativado e salvo!`);
    });
}

function applyCustom() {
  const g = parseInt(document.getElementById('rngGain').value, 10);
  const ret = parseFloat(document.getElementById('rngRet').value);
  const ig = parseFloat(document.getElementById('rngIg').value);
  const epa = parseInt(document.getElementById('rngEpa').value, 10);

  if (isLocalPreview) {
    mockCfg = { ...mockCfg, scale: 0, gain: g, ret: ret, ig: ig, epa: epa };
    applyCfgToUI(mockCfg);
    showToast('[SIMULADO] Ajuste fino aplicado!');
    return;
  }
  fetch(`/set_config?gain=${g}&ret=${ret}&ig=${ig}&epa=${epa}`, { cache: 'no-store' })
    .then(() => {
      document.getElementById('btn43').classList.remove('selected');
      document.getElementById('btn24').classList.remove('selected');
      showToast('Ajuste fino aplicado ao Gyro!');
    });
}

function calibrateGyro() {
  showToast('Calibrando... mantenha o carrinho parado!');
  if (isLocalPreview) {
    setTimeout(() => showToast('[SIMULADO] MPU6050 recalibrado com sucesso!'), 800);
    return;
  }
  fetch('/set_config?cal=1', { cache: 'no-store' })
    .then(() => showToast('MPU6050 recalibrado com sucesso!'));
}

function toggleLog() {
  if (isLocalPreview) {
    mockCfg.log = !mockCfg.log;
    applyCfgToUI(mockCfg);
    showToast('[SIMULADO] Status do log Serial alternado!');
    return;
  }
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
  steerPad.addEventListener('pointerdown', e => { active = true; 
    steerPad.setPointerCapture(e.pointerId); 
    update(e);
  });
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
  if (isLocalPreview) {
    status.textContent = `● SIMULADO: S=${s}° A=${a}% F=${f}% R=${r}`;
    status.classList.add('connected');
    return;
  }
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

rev.onclick = () => { drivingMobile = true; 
                      r = r ? 0 : 1;
                      ui();
                      send();
                     };
stopBtn.onclick = () => {
  drivingMobile = false;
  s = 90; a = 0; f = 0; r = 0;
  moveStick(steerStick, 0, 0);
  moveStick(throttleStick, 0, 0);
  ui();
  status.textContent = isLocalPreview ? '● MODO TESTE LOCAL (UI)' : '● LIBERADO (UDP/CONTROLE ATIVO)';
  
  status.classList.remove('connected');
  if (!isLocalPreview) {
    fetch('/stop', { method: 'POST', cache: 'no-store' }).catch(() => {});
  }
};

window.addEventListener('pagehide', () => {
  if (!isLocalPreview) navigator.sendBeacon('/stop');
});

setupSteering();
setupThrottle();
ui();
loadConfig();
