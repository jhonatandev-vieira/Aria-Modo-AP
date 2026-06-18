const screens = document.querySelectorAll('.screen');

function showScreen(id) {
  screens.forEach(screen => {
    screen.classList.remove('active');
  });
  document.getElementById(id).classList.add('active');
}

/* SVG icons reutilizáveis */
const SVG_WIFI = `
  <svg xmlns="http://www.w3.org/2000/svg" width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
    <path d="M5 12.55a11 11 0 0 1 14.08 0"></path>
    <path d="M1.42 9a16 16 0 0 1 21.16 0"></path>
    <path d="M8.53 16.11a6 6 0 0 1 6.95 0"></path>
    <line x1="12" y1="20" x2="12.01" y2="20"></line>
  </svg>`;

/* START */
document.getElementById('startBtn').addEventListener('click', async () => {
  showScreen('screen2');
  loadNetworks();
});

/* BACK */
document.getElementById('backWifi').addEventListener('click', () => {
  showScreen('screen1');
});

document.getElementById('backPassword').addEventListener('click', () => {
  showScreen('screen2');
});

/* WIFI LIST */
const wifiList = document.getElementById('wifiList');
let selectedWifi = '';

async function loadNetworks() {
  wifiList.innerHTML = '<p style="color:#64748b; padding:10px 0;">Buscando redes...</p>';

  try {
    const response = await fetch('/scan');
    const networks = await response.json();

    wifiList.innerHTML = '';

    networks.forEach(network => {
      const item = document.createElement('button');
      item.className = 'wifi-item';

      item.innerHTML = `
        ${SVG_WIFI}
        <div class="wifi-info">
          <div class="wifi-name">${escapeHtml(network)}</div>
          <div class="wifi-sec">WPA/WPA2</div>
        </div>
      `;

      item.addEventListener('click', () => {
        selectedWifi = network;

        document.getElementById('selectedWifi').innerHTML = `
          <div class="selected-network">
            ${SVG_WIFI}
            ${escapeHtml(network)}
          </div>
        `;

        showScreen('screen3');
      });

      wifiList.appendChild(item);
    });
  } catch (error) {
    wifiList.innerHTML = `
      <p style="color:#64748b; padding:10px 0;">
        Erro ao buscar redes.
        <button id="retryScan" style="background:none; border:none; color:#3b82f6; cursor:pointer;">
          Tentar novamente
        </button>
      </p>
    `;

    const retryBtn = document.getElementById('retryScan');
    if (retryBtn) {
      retryBtn.addEventListener('click', loadNetworks);
    }
  }
}

/* ESCAPE HTML */
function escapeHtml(str) {
  return str.replace(/[&<>]/g, function(m) {
    if (m === '&') return '&amp;';
    if (m === '<') return '&lt;';
    if (m === '>') return '&gt;';
    return m;
  });
}

/* PASSWORD TOGGLE */
const passwordInput = document.getElementById('password');
const togglePassword = document.getElementById('togglePassword');
const iconEye      = document.getElementById('iconEye');
const iconEyeSlash = document.getElementById('iconEyeSlash');

togglePassword.addEventListener('click', () => {
  if (passwordInput.type === 'password') {
    passwordInput.type = 'text';
    iconEye.style.display      = 'none';
    iconEyeSlash.style.display = 'block';
  } else {
    passwordInput.type = 'password';
    iconEye.style.display      = 'block';
    iconEyeSlash.style.display = 'none';
  }
});

/* CONNECT */
document.getElementById('connectBtn').addEventListener('click', async () => {
  const password = passwordInput.value.trim();
  const error = document.getElementById('error');

  if (!selectedWifi) {
    alert('Selecione uma rede Wi-Fi primeiro');
    showScreen('screen2');
    return;
  }

  if (password === '') {
    error.style.display = 'block';
    return;
  }

  error.style.display = 'none';
  showScreen('screen4');

  try {
    const params = new URLSearchParams();
    params.append('ssid', selectedWifi);
    params.append('password', password);

    await fetch('/connect', {
      method: 'POST',
      headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
      body: params.toString()
    });

    setTimeout(() => {
      document.getElementById('successText').innerHTML = `
        Controlador conectado à rede
        <strong>${escapeHtml(selectedWifi)}</strong>
        com sucesso.<br><br>
        Status permanente disponível em:<br><br>
        <a href="http://aria.local/status" target="_blank" class="status-link">
          http://aria.local/status
        </a>
      `;
      showScreen('screen5');
    }, 2000);

  } catch (err) {
    console.warn('ESP trocando de rede...', err);
    setTimeout(() => {
      document.getElementById('successText').innerHTML = `
        Controlador conectado à rede
        <strong>${escapeHtml(selectedWifi)}</strong>
        com sucesso.<br><br>
        Acesse o status em:<br><br>
        <a href="http://aria.local/status" target="_blank" class="status-link">
          http://aria.local/status
        </a>
      `;
      showScreen('screen5');
    }, 2000);
  }
});

/* FINISH */
document.getElementById('finishBtn').addEventListener('click', () => {
  const finishBtn = document.getElementById('finishBtn');
  finishBtn.innerText = 'Dispositivo configurado';
  finishBtn.disabled = true;

  setTimeout(() => {
    alert('Configuração finalizada. Você pode fechar esta página.');
  }, 500);
});