// ==========================================
// DOTA 2 COURIER DELIVERY - FRONTEND CLIENT
// Struktur Data: Queue (Pemesanan) & Weighted Graph (Dijkstra Route)
// ==========================================

const API_BASE = (typeof window !== 'undefined' && window.location.origin && window.location.origin.startsWith('http'))
    ? `${window.location.origin}/api`
    : 'http://localhost:8080/api';
const LOCAL_BACKUP_KEY = 'dota2_courier_save_v1';

// Posisi node di atas minimap 900x900 (web/Image).
// dx/dy = offset label dari titik, anchor = rata teks label.
const NODE_LAYOUT = {
    1:  { x: 62,  y: 812, dx: 26,  dy: 26,  anchor: 'start'  },  // Radiant Fountain
    2:  { x: 205, y: 655, dx: 0,   dy: 30,  anchor: 'middle' },  // Radiant Mid T3
    3:  { x: 318, y: 560, dx: 0,   dy: 30,  anchor: 'middle' },  // Radiant Mid T2
    4:  { x: 392, y: 515, dx: -18, dy: -16, anchor: 'end'    },  // Radiant Mid T1
    5:  { x: 480, y: 492, dx: 0,   dy: 36,  anchor: 'middle' },  // River Mid
    6:  { x: 196, y: 352, dx: 20,  dy: -16, anchor: 'start'  },  // Top Lane & Secret Shop
    7:  { x: 600, y: 790, dx: 0,   dy: 32,  anchor: 'middle' },  // Bot Lane (Safelane)
    8:  { x: 668, y: 552, dx: 0,   dy: 32,  anchor: 'middle' },  // Roshan Pit
    9:  { x: 585, y: 452, dx: 0,   dy: -24, anchor: 'middle' },  // Dire Mid T1
    10: { x: 832, y: 88,  dx: 0,   dy: 34,  anchor: 'middle' }   // Dire Fountain
};

function applyNodeLayout(state) {
    state.nodes.forEach(n => {
        const L = NODE_LAYOUT[n.id];
        if (L) { n.x = L.x; n.y = L.y; }
    });
}

function escapeHtml(value) {
    return String(value ?? '')
        .replace(/&/g, '&amp;')
        .replace(/</g, '&lt;')
        .replace(/>/g, '&gt;')
        .replace(/"/g, '&quot;')
        .replace(/'/g, '&#39;');
}

function svgDataUri(bg1, bg2, accent, innerMarkup, viewBox = '0 0 64 48') {
    const svg = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="${viewBox}">` +
        `<defs><linearGradient id="g" x1="0" y1="0" x2="1" y2="1">` +
        `<stop offset="0%" stop-color="${bg1}"/><stop offset="100%" stop-color="${bg2}"/>` +
        `</linearGradient></defs>` +
        `<rect width="100%" height="100%" fill="url(#g)"/>` +
        `<circle cx="50%" cy="48%" r="36%" fill="${accent}" opacity="0.16"/>` +
        innerMarkup +
        `</svg>`;
    return `data:image/svg+xml;utf8,${encodeURIComponent(svg)}`;
}

// Ikon Item DOTA 2 (SVG inline agar selalu tajam meski tanpa koneksi CDN)
const ITEM_ART = {
    'Bottle': svgDataUri('#0d2638', '#06111c', '#38bdf8',
        `<rect x="26" y="7" width="12" height="5" rx="2" fill="#d97706"/>` +
        `<path d="M27 12h10l4 7v17a4 4 0 0 1-4 4H27a4 4 0 0 1-4-4V19z" fill="#0284c7" stroke="#bae6fd" stroke-width="2"/>` +
        `<path d="M25 25h14v11a2 2 0 0 1-2 2H27a2 2 0 0 1-2-2z" fill="#38bdf8" opacity="0.8"/>`),
    'Healing Salve': svgDataUri('#0c291c', '#06140e', '#34d399',
        `<rect x="27" y="8" width="10" height="5" rx="1.5" fill="#92400e"/>` +
        `<path d="M25 14h14l3 7v15a4 4 0 0 1-4 4H26a4 4 0 0 1-4-4V21z" fill="#059669" stroke="#a7f3d0" stroke-width="2"/>` +
        `<path d="M32 21v12M26 27h12" stroke="#ecfdf5" stroke-width="3" stroke-linecap="round"/>`),
    'Observer Ward': svgDataUri('#2b2410', '#120e05', '#fbbf24',
        `<path d="M32 14v24" stroke="#d97706" stroke-width="3" stroke-linecap="round"/>` +
        `<ellipse cx="32" cy="18" rx="14" ry="8" fill="#fef3c7" stroke="#f59e0b" stroke-width="2"/>` +
        `<circle cx="32" cy="18" r="4.5" fill="#b45309"/><circle cx="32" cy="18" r="2" fill="#090d16"/>`),
    'Power Treads': svgDataUri('#2e1318', '#14080a', '#fb7185',
        `<path d="M20 12h12v14l11 4v8H18V12z" fill="#be123c" stroke="#fda4af" stroke-width="2" stroke-linejoin="round"/>` +
        `<rect x="18" y="34" width="25" height="4" rx="1" fill="#f59e0b"/>`),
    'Blink Dagger': svgDataUri('#0f2736', '#07121b', '#22d3ee',
        `<path d="M46 10L28 28l-4-4 18-18z" fill="#67e8f9" stroke="#ecfeff" stroke-width="1.5"/>` +
        `<path d="M21 23l8 8-3 3-8-8z" fill="#f59e0b"/>` +
        `<path d="M16 36l6-6 3 3-6 6z" fill="#38bdf8"/>`),
    'Black King Bar': svgDataUri('#2e200b', '#140d04', '#f59e0b',
        `<rect x="30" y="12" width="4" height="28" rx="1.5" fill="#fde68a"/>` +
        `<path d="M18 14h28l-3 12H21z" fill="#d97706" stroke="#fef3c7" stroke-width="2" stroke-linejoin="round"/>`),
    'Aghanim Scepter': svgDataUri('#172245', '#0a0e1f', '#60a5fa',
        `<path d="M20 38L40 16" stroke="#c084fc" stroke-width="3.5" stroke-linecap="round"/>` +
        `<circle cx="42" cy="14" r="6" fill="#38bdf8" stroke="#e0f2fe" stroke-width="2"/>` +
        `<circle cx="42" cy="14" r="2.2" fill="#fff"/>`),
    'Divine Rapier': svgDataUri('#362409', '#140c02', '#fde047',
        `<path d="M46 9L22 33l-3-3L43 6z" fill="#fef08a" stroke="#fff" stroke-width="1.4"/>` +
        `<path d="M17 29l7 7M14 38l5-5" stroke="#f59e0b" stroke-width="3" stroke-linecap="round"/>`)
};

// Potret Hero Tim Radiant (SVG inline)
const HERO_CONFIG = {
    1: {
        markerColor: '#ef4444',
        rolePill: 'bg-amber-500/15 text-amber-300 border-amber-500/30',
        portrait: svgDataUri('#3b0a0a', '#09090b', '#ef4444',
            `<path d="M16 40c2-11 8-16 16-16s14 5 16 16" fill="#18181b" stroke="#ef4444" stroke-width="2"/>` +
            `<circle cx="32" cy="18" r="9" fill="#09090b" stroke="#f87171" stroke-width="2"/>` +
            `<path d="M27 17l4 2M37 17l-4 2" stroke="#fca5a5" stroke-width="2.2" stroke-linecap="round"/>`, '0 0 64 48')
    },
    2: {
        markerColor: '#a855f7',
        rolePill: 'bg-purple-500/15 text-purple-300 border-purple-500/30',
        portrait: svgDataUri('#2e1065', '#09090b', '#a855f7',
            `<path d="M16 40c2-10 8-15 16-15s14 5 16 15" fill="#1e1b4b" stroke="#c084fc" stroke-width="2"/>` +
            `<circle cx="32" cy="18" r="8.5" fill="#4c1d95" stroke="#e9d5ff" stroke-width="2"/>` +
            `<path d="M21 15l7 3M43 15l-7 3" stroke="#e879f9" stroke-width="2.4" stroke-linecap="round"/>`, '0 0 64 48')
    },
    3: {
        markerColor: '#f43f5e',
        rolePill: 'bg-red-500/15 text-red-300 border-red-500/30',
        portrait: svgDataUri('#4c0519', '#09090b', '#fb7185',
            `<path d="M16 40c2-11 8-15 16-15s14 4 16 15" fill="#7f1d1d" stroke="#fda4af" stroke-width="2"/>` +
            `<circle cx="32" cy="18" r="8.5" fill="#991b1b" stroke="#fecdd3" stroke-width="2"/>` +
            `<path d="M27 16h10" stroke="#18181b" stroke-width="3" stroke-linecap="round"/>`, '0 0 64 48')
    },
    4: {
        markerColor: '#10b981',
        rolePill: 'bg-teal-500/15 text-teal-300 border-teal-500/30',
        portrait: svgDataUri('#064e3b', '#09090b', '#34d399',
            `<path d="M17 40c2-10 7-15 15-15s13 5 15 15" fill="#065f46" stroke="#6ee7b7" stroke-width="2"/>` +
            `<path d="M22 18c2-7 18-7 20 0-3 6-17 6-20 0z" fill="#10b981" stroke="#d1fae5" stroke-width="2"/>` +
            `<circle cx="28" cy="18" r="1.8" fill="#064e3b"/><circle cx="36" cy="18" r="1.8" fill="#064e3b"/>`, '0 0 64 48')
    },
    5: {
        markerColor: '#38bdf8',
        rolePill: 'bg-sky-500/15 text-sky-300 border-sky-500/30',
        portrait: svgDataUri('#0c4a6e', '#09090b', '#38bdf8',
            `<path d="M16 40c2-10 8-15 16-15s14 5 16 15" fill="#0369a1" stroke="#bae6fd" stroke-width="2"/>` +
            `<circle cx="32" cy="18" r="8.5" fill="#e0f2fe" stroke="#7dd3fc" stroke-width="2"/>` +
            `<path d="M25 13c4-4 10-4 14 0" stroke="#38bdf8" stroke-width="2.5" stroke-linecap="round"/>`, '0 0 64 48')
    }
};

let gameState = null;
let soundEnabled = true;
let isAnimating = false;
let selectedHeroId = 1;
let toastTimer = null;
let highlightTimer = null;
let lastHeroRenderKey = '';
let lastQueueRenderKey = '';
let lastHistoryRenderKey = '';
let runtimeMode = 'detecting'; // 'cpp' | 'wasm' | 'error'
let wasmModule = null;
let runtimeInitPromise = null;
let runtimeTidbConfigured = false;

function updateRuntimeBadge(text, tone = 'slate') {
    const badge = document.getElementById('runtime-mode-badge');
    if (!badge) return;
    const tones = {
        emerald: 'ml-1.5 text-[10px] px-1.5 py-0.5 rounded bg-emerald-500/15 border border-emerald-500/35 text-emerald-300 font-mono',
        amber: 'ml-1.5 text-[10px] px-1.5 py-0.5 rounded bg-amber-500/15 border border-amber-500/35 text-amber-300 font-mono',
        sky: 'ml-1.5 text-[10px] px-1.5 py-0.5 rounded bg-sky-500/15 border border-sky-500/35 text-sky-300 font-mono',
        slate: 'ml-1.5 text-[10px] px-1.5 py-0.5 rounded bg-white/5 border border-white/10 text-slate-400 font-mono'
    };
    badge.className = tones[tone] || tones.slate;
    badge.textContent = text;
}

function loadScript(src) {
    return new Promise((resolve, reject) => {
        if (typeof window.createDotaWasm === 'function') {
            resolve();
            return;
        }
        const s = document.createElement('script');
        s.src = src;
        s.async = true;
        s.onload = () => resolve();
        s.onerror = () => reject(new Error(`Gagal memuat script ${src}`));
        document.head.appendChild(s);
    });
}

function wasmJson(fnName, argTypes = [], args = []) {
    if (!wasmModule) throw new Error('WASM engine belum dimuat');
    const raw = wasmModule.ccall(fnName, 'string', argTypes, args);
    return JSON.parse(raw);
}

function hydrateWasmFromState(savedState) {
    if (!wasmModule || !savedState) return;
    wasmModule.ccall('wasm_reset_state', null, [], []);
    const courier = savedState.courier || {};
    wasmModule.ccall(
        'wasm_set_match_meta',
        null,
        ['number', 'number', 'number', 'number', 'number', 'number'],
        [
            Number(savedState.matchTimeSec ?? 180),
            Number(savedState.totalDeliveries ?? 0),
            Number(savedState.nextOrderId ?? 501),
            Number(courier.currentNodeId ?? 1),
            Number(courier.state ?? 0),
            Number(courier.speed ?? 380)
        ]
    );
    const heroes = Array.isArray(savedState.heroes) ? savedState.heroes : [];
    for (const h of heroes) {
        wasmModule.ccall(
            'wasm_set_hero_state',
            null,
            ['number', 'number', 'number', 'number'],
            [Number(h.id), Number(h.gold), Number(h.itemsReceived), Number(h.locationNodeId)]
        );
    }
    const queue = Array.isArray(savedState.queue) ? savedState.queue : [];
    for (const q of queue) {
        wasmModule.ccall(
            'wasm_append_saved_order',
            null,
            ['number', 'number', 'string', 'string', 'number', 'number', 'number', 'string'],
            [
                Number(q.orderId),
                Number(q.heroId),
                String(q.heroName || ''),
                String(q.itemName || ''),
                Number(q.itemCost ?? 0),
                q.isPriority ? 1 : 0,
                Number(q.targetNodeId ?? 1),
                String(q.timestamp || '')
            ]
        );
    }
    const history = Array.isArray(savedState.history) ? savedState.history : [];
    for (const item of history) {
        wasmModule.ccall(
            'wasm_append_saved_history',
            null,
            ['number', 'string', 'string', 'number', 'string', 'string', 'number'],
            [
                Number(item.orderId),
                String(item.heroName || ''),
                String(item.itemName || ''),
                Number(item.itemCost ?? 0),
                String(item.deliveredAt || ''),
                String(item.route || ''),
                Number(item.totalDistance ?? 0)
            ]
        );
    }
}

async function initRuntime() {
    if (runtimeInitPromise) return runtimeInitPromise;
    runtimeInitPromise = (async () => {
        try {
            const res = await fetch(`${API_BASE}/health`, { cache: 'no-store' });
            if (res.ok) {
                const health = await res.json();
                if (health && health.runtime === 'cpp-sqlite') {
                    runtimeMode = 'cpp';
                    updateRuntimeBadge('C++ Native + SQLite', 'emerald');
                    return;
                }
                if (health && health.runtime === 'vercel-tidb') {
                    runtimeTidbConfigured = Boolean(health.tidbConfigured);
                }
            }
        } catch (err) {
            console.warn('Health check fallback ke C++ WASM:', err);
        }

        try {
            await loadScript('wasm/dota_engine.js');
            wasmModule = await window.createDotaWasm({
                locateFile: (file) => `wasm/${file}`
            });
            runtimeMode = 'wasm';
            updateRuntimeBadge(
                runtimeTidbConfigured ? 'C++ WASM + TiDB Cloud' : 'C++ WASM (Local Save)',
                runtimeTidbConfigured ? 'sky' : 'amber'
            );
        } catch (wasmErr) {
            console.error('Gagal inisialisasi WASM:', wasmErr);
            runtimeMode = 'error';
            updateRuntimeBadge('Engine Tidak Tersedia', 'slate');
            showToast('Gagal memuat engine C++ WASM. Pastikan wasm/dota_engine.js & .wasm tersedia.');
        }
    })();
    return runtimeInitPromise;
}

// Web Audio API Synthesizer (Zero External Audio File)
let audioCtx = null;
function getAudioContext() {
    if (!audioCtx) {
        audioCtx = new (window.AudioContext || window.webkitAudioContext)();
    }
    return audioCtx;
}

function playTone(freq, duration, type = 'sine', gainVal = 0.15) {
    if (!soundEnabled) return;
    try {
        const ctx = getAudioContext();
        const osc = ctx.createOscillator();
        const gain = ctx.createGain();
        osc.type = type;
        osc.frequency.setValueAtTime(freq, ctx.currentTime);
        gain.gain.setValueAtTime(gainVal, ctx.currentTime);
        gain.gain.exponentialRampToValueAtTime(0.0001, ctx.currentTime + duration);
        osc.connect(gain);
        gain.connect(ctx.destination);
        osc.start();
        osc.stop(ctx.currentTime + duration);
    } catch (e) {
        console.warn('Audio play error', e);
    }
}

function playBattleHorn() {
    const tones = [261.6, 329.6, 392.0, 523.3];
    tones.forEach((freq, idx) => {
        setTimeout(() => playTone(freq, 0.35, 'sawtooth', 0.2), idx * 160);
    });
}

function playGoldSound() {
    playTone(1200, 0.08, 'triangle', 0.2);
    setTimeout(() => playTone(1600, 0.15, 'triangle', 0.2), 60);
}

function playDeliveryChime() {
    const tones = [659.3, 880.0, 1318.5];
    tones.forEach((freq, idx) => {
        setTimeout(() => playTone(freq, 0.25, 'sine', 0.2), idx * 120);
    });
}

function playStepTick() {
    playTone(750, 0.05, 'sine', 0.08);
}

// Toast Notification
function showToast(message) {
    const toast = document.getElementById('toast');
    if (!toast) return;
    if (toastTimer) {
        clearTimeout(toastTimer);
    }
    toast.textContent = message;
    toast.classList.add('show');
    toastTimer = setTimeout(() => {
        toast.classList.remove('show');
        toastTimer = null;
    }, 3800);
}

function setCourierStatusBadge(stateCode) {
    const courierStateMap = {
        0: 'Idle di Base (Fountain)',
        1: 'Sedang Terbang (Mengantar Item)',
        2: 'Kembali ke Fountain',
        3: 'Standby di Lokasi'
    };

    const statusEl = document.getElementById('courier-status');
    const pingEl = document.getElementById('courier-status-ping');
    const dotEl = document.getElementById('courier-status-dot');
    if (statusEl) {
        statusEl.textContent = courierStateMap[stateCode] || 'Standby';
        statusEl.className = 'font-bold text-sm ' + (
            stateCode === 1 ? 'text-amber-400' :
            stateCode === 2 ? 'text-sky-400' :
            stateCode === 3 ? 'text-cyan-400' :
            'text-emerald-400'
        );
    }

    const colorClass =
        stateCode === 1 ? 'bg-amber-400' :
        stateCode === 2 ? 'bg-sky-400' :
        stateCode === 3 ? 'bg-cyan-400' :
        'bg-emerald-400';

    if (pingEl) {
        pingEl.className = `animate-ping absolute inline-flex h-full w-full rounded-full opacity-75 ${colorClass}`;
    }
    if (dotEl) {
        dotEl.className = `relative inline-flex rounded-full h-2.5 w-2.5 ${colorClass}`;
    }
}

function setActionButtonsDisabled(disabled) {
    const deliverBtn = document.getElementById('btn-deliver-next');
    const returnBtn = document.getElementById('btn-return-base');
    if (deliverBtn) deliverBtn.disabled = disabled;
    if (returnBtn) returnBtn.disabled = disabled;
}

// Render Item Shop Grid & Sinkronisasi ke #item-select + #item-summary
function renderItemShopGrid() {
    const grid = document.getElementById('item-grid');
    const select = document.getElementById('item-select');
    const summary = document.getElementById('item-summary');
    if (!grid || !select) return;

    const options = Array.from(select.options);
    if (options.length === 0) return;

    function updateSummary() {
        const opt = select.options[select.selectedIndex];
        if (!opt || !summary) return;
        const [itemName, costStr, prioStr] = opt.value.split('|');
        const cost = Number(costStr);
        const isPrio = prioStr === 'true';
        const priceLabel = cost === 0 ? 'Gratis' : `${cost}g`;
        summary.innerHTML = `
            <span class="text-slate-200 font-semibold">${escapeHtml(opt.textContent)}</span>
            <span class="mx-1.5 text-slate-600">&middot;</span>
            <span class="text-amber-400 font-mono font-bold">${priceLabel}</span>
            ${isPrio ? '<span class="ml-2 text-[10px] font-bold px-1.5 py-0.5 rounded bg-red-500/20 text-red-300 border border-red-500/30 uppercase tracking-wider">Prioritas Darurat</span>' : ''}
        `;
    }

    grid.innerHTML = '';
    options.forEach(opt => {
        const [itemName, costStr, prioStr] = opt.value.split('|');
        const cost = Number(costStr);
        const isPrio = prioStr === 'true';
        const artSrc = ITEM_ART[itemName] || ITEM_ART['Bottle'];
        const isSelected = select.value === opt.value;

        const tile = document.createElement('button');
        tile.type = 'button';
        tile.className = `item-tile text-left${isSelected ? ' selected' : ''}`;
        tile.title = `${opt.textContent} (${cost === 0 ? 'Gratis' : cost + 'g'})`;
        tile.innerHTML = `
            ${isPrio ? '<span class="prio-dot" title="Prioritas Darurat"></span>' : ''}
            <div class="item-art-wrap">
                <img src="${artSrc}" alt="${escapeHtml(opt.textContent)}">
                <span class="item-name">${escapeHtml(opt.textContent)}</span>
            </div>
            <div class="price">
                <svg class="ic w-3 h-3 text-amber-400"><use href="#i-coin"/></svg>
                <span>${cost === 0 ? 'Gratis' : cost + 'g'}</span>
            </div>
        `;
        tile.onclick = () => {
            select.value = opt.value;
            grid.querySelectorAll('.item-tile.selected').forEach(el => el.classList.remove('selected'));
            tile.classList.add('selected');
            updateSummary();
            playTone(980, 0.06, 'sine', 0.1);
        };
        grid.appendChild(tile);
    });

    updateSummary();
}

// Initialize & Fetch State from C++ Backend (Native Server or WASM)
async function fetchState() {
    try {
        await initRuntime();
        if (runtimeMode === 'cpp') {
            const res = await fetch(`${API_BASE}/state`);
            if (!res.ok) return;
            gameState = await res.json();
        } else if (runtimeMode === 'wasm') {
            gameState = wasmJson('wasm_get_state_json');
        } else {
            return;
        }
        applyNodeLayout(gameState);
        renderUI();
    } catch (err) {
        console.error('Failed to fetch game state:', err);
    }
}

// Render Dashboard UI
function renderUI() {
    if (!gameState) return;

    // 1. Header Stats
    document.getElementById('match-timer').textContent = gameState.matchTime;
    document.getElementById('total-deliveries').textContent = gameState.totalDeliveries;

    if (!isAnimating) {
        setCourierStatusBadge(gameState.courier.state);
    }

    // 2. Render Hero Selection Cards
    renderHeroCards(gameState.heroes);

    // 3. Render Target Location Dropdown (Bisa dipilih kemana kurir mengantar)
    const locSelect = document.getElementById('target-location-select');
    if (locSelect && locSelect.children.length === 0) {
        gameState.nodes.forEach(n => {
            const opt = document.createElement('option');
            opt.value = n.id;
            opt.textContent = `[Titik ${n.id}] ${n.name} (${n.zone})`;
            locSelect.appendChild(opt);
        });
        locSelect.onchange = () => {
            highlightSelectedTargetNode(locSelect.value);
        };
        syncTargetLocationWithHero();
    }

    // 4. Render Inspector Dropdowns (Dijkstra & BFS)
    const inspStart = document.getElementById('inspector-start-select');
    const inspTarget = document.getElementById('inspector-target-select');
    if (inspStart && inspStart.children.length === 0) {
        gameState.nodes.forEach(n => {
            const o1 = document.createElement('option');
            o1.value = n.id;
            o1.textContent = `${n.id}. ${n.name}`;
            inspStart.appendChild(o1);

            const o2 = document.createElement('option');
            o2.value = n.id;
            o2.textContent = `${n.id}. ${n.name}`;
            inspTarget.appendChild(o2);
        });
        inspStart.value = '1';  // Default to Radiant Fountain
        inspTarget.value = '5'; // Default to River Mid
    }

    // 5. Render Queue (Linear FIFO Data Structure)
    renderQueueList(gameState.queue);

    // 6. Render History Table with Total Distance
    renderHistoryTable(gameState.history);

    // 7. Render SVG Map with Weighted Graph Corridors
    renderSvgMap();
}

// Render Hero Selection Cards Grid
function renderHeroCards(heroes) {
    const grid = document.getElementById('hero-cards-grid');
    if (!grid) return;

    const heroSelect = document.getElementById('hero-select');
    if (heroSelect && heroSelect.children.length === 0) {
        heroes.forEach(h => {
            const opt = document.createElement('option');
            opt.value = h.id;
            opt.textContent = `${h.name} (${h.role}) - ${h.gold}g`;
            heroSelect.appendChild(opt);
        });
    }

    const renderKey = `${selectedHeroId}|${JSON.stringify(heroes)}`;
    if (renderKey === lastHeroRenderKey) return;
    lastHeroRenderKey = renderKey;

    const prevScrollTop = grid.scrollTop;
    grid.innerHTML = '';
    heroes.forEach(hero => {
        const conf = HERO_CONFIG[hero.id] || HERO_CONFIG[1];
        const isSelected = (hero.id === selectedHeroId);
        const locNode = gameState.nodes.find(n => n.id === hero.locationNodeId);
        const locName = locNode ? locNode.name : `Titik #${hero.locationNodeId}`;

        const card = document.createElement('div');
        card.className = `hero-card p-2 flex items-center justify-between gap-3 ${isSelected ? 'selected' : ''}`;
        card.setAttribute('data-hero-id', hero.id);

        card.innerHTML = `
            <div class="flex items-center gap-3 min-w-0">
                <img src="${conf.portrait}" alt="${escapeHtml(hero.name)}" class="w-11 h-9 hero-portrait shrink-0">
                <div class="flex flex-col min-w-0">
                    <div class="flex items-center gap-2">
                        <span class="font-heading font-bold text-sm text-slate-100 truncate">${escapeHtml(hero.name)}</span>
                        <span class="text-[10px] font-bold px-1.5 py-0.5 rounded-full border ${conf.rolePill} tracking-wider shrink-0">${escapeHtml(hero.role)}</span>
                    </div>
                    <div class="flex items-center gap-2 text-xs text-slate-400 mt-0.5">
                        <span class="inline-flex items-center gap-1 text-amber-400 font-bold font-mono">
                            <svg class="ic w-3.5 h-3.5"><use href="#i-coin"/></svg> ${hero.gold}g
                        </span>
                        <span>&bull;</span>
                        <span class="inline-flex items-center gap-1 truncate text-[11px] text-slate-300">
                            <svg class="ic w-3 h-3 text-slate-400"><use href="#i-pin"/></svg> ${escapeHtml(locName)}
                        </span>
                    </div>
                </div>
            </div>

            <div class="flex flex-col items-end gap-1 shrink-0">
                <span class="hero-select-badge inline-flex items-center gap-1 text-[10px] font-bold px-2 py-0.5 rounded-full bg-amber-500 text-slate-950 uppercase tracking-wider font-heading">
                    <svg class="ic w-3 h-3"><use href="#i-check"/></svg> Aktif
                </span>
                <span class="inline-flex items-center gap-1 text-[10px] text-slate-400 font-mono">
                    <svg class="ic w-3 h-3"><use href="#i-box"/></svg> ${hero.itemsReceived}
                </span>
            </div>
        `;

        card.onclick = () => {
            selectHero(hero.id);
        };

        grid.appendChild(card);
    });
    grid.scrollTop = prevScrollTop;
}

// Select a Hero
function selectHero(heroId) {
    selectedHeroId = heroId;
    const heroSelect = document.getElementById('hero-select');
    if (heroSelect) heroSelect.value = heroId;

    if (gameState && gameState.heroes) {
        renderHeroCards(gameState.heroes);
    }

    syncTargetLocationWithHero();
    playTone(880, 0.08, 'sine', 0.12);
}

// Sync target location dropdown with selected hero's location
function syncTargetLocationWithHero() {
    if (!gameState) return;
    const hero = gameState.heroes.find(h => h.id === selectedHeroId);
    if (hero) {
        const locSelect = document.getElementById('target-location-select');
        if (locSelect) {
            locSelect.value = hero.locationNodeId;
            highlightSelectedTargetNode(hero.locationNodeId);
        }
    }
}

function highlightSelectedTargetNode(nodeId) {
    document.querySelectorAll('.map-node-circle.selected-target').forEach(el => el.classList.remove('selected-target'));
    const circle = document.getElementById(`node-circle-${nodeId}`);
    if (circle) {
        circle.classList.add('selected-target');
    }
}

// Render Linear Queue List (FIFO)
function renderQueueList(queue) {
    const container = document.getElementById('queue-container');
    const countEl = document.getElementById('queue-count');
    countEl.textContent = queue.length;

    const renderKey = JSON.stringify(queue);
    if (renderKey === lastQueueRenderKey) return;
    lastQueueRenderKey = renderKey;

    if (!queue || queue.length === 0) {
        container.innerHTML = '<div class="text-center py-6 text-slate-500 text-xs italic">Antrean kurir kosong. Pilih hero &amp; item di atas untuk memesan.</div>';
        return;
    }

    const prevScrollTop = container.scrollTop;
    container.innerHTML = '';
    queue.forEach(item => {
        const itemEl = document.createElement('div');
        const isPrio = item.isPriority;
        const artKey = item.itemName === "Aghanim's Scepter" ? 'Aghanim Scepter' : item.itemName;
        const artSrc = ITEM_ART[artKey] || ITEM_ART['Bottle'];
        itemEl.className = `p-2.5 rounded-xl border flex items-center justify-between gap-3 transition-all ${
            isPrio
                ? 'bg-red-950/20 border-red-500/40 shadow-sm shadow-red-500/10'
                : 'bg-slate-900/60 border-slate-800 hover:border-slate-700'
        }`;

        itemEl.innerHTML = `
            <div class="flex items-center gap-2.5 min-w-0">
                <img src="${artSrc}" alt="${escapeHtml(item.itemName)}" class="w-10 h-8 item-ico">
                <div class="flex flex-col gap-0.5 min-w-0">
                    <div class="flex items-center gap-2">
                        <span class="font-bold text-sm text-slate-100 truncate">
                            #${item.orderId} ${escapeHtml(item.itemName)} &rarr; ${escapeHtml(item.heroName)}
                        </span>
                        ${isPrio ? '<span class="text-[9px] font-bold px-1.5 py-0.5 rounded bg-red-500/20 text-red-400 border border-red-500/30 uppercase tracking-widest shrink-0">Darurat</span>' : ''}
                    </div>
                    <div class="text-xs text-slate-400 flex items-center gap-1.5 flex-wrap">
                        <span class="inline-flex items-center gap-1">
                            <svg class="ic w-3 h-3 text-amber-400"><use href="#i-pin"/></svg>
                            <strong class="text-amber-300 font-semibold">${escapeHtml(item.targetNodeName || 'Titik #' + item.targetNodeId)}</strong>
                        </span>
                        <span>&bull;</span>
                        <span class="text-amber-400 font-mono">${item.itemCost === 0 ? 'Gratis' : item.itemCost + 'g'}</span>
                        <span>&bull;</span>
                        <span class="text-[11px] font-mono text-slate-500">${escapeHtml(item.timestamp)}</span>
                    </div>
                </div>
            </div>
            <button onclick="cancelOrder(${Number(item.orderId)})" class="shrink-0 px-2.5 py-1.5 rounded-lg text-xs font-bold text-red-400 bg-red-500/10 hover:bg-red-500 hover:text-white border border-red-500/30 transition-all active:scale-95 inline-flex items-center gap-1" title="Batalkan Pesanan">
                <svg class="ic w-3.5 h-3.5"><use href="#i-x"/></svg> Batal
            </button>
        `;
        container.appendChild(itemEl);
    });
    container.scrollTop = prevScrollTop;
}

// Render History Table with Total Distance
function renderHistoryTable(history) {
    const tbody = document.getElementById('history-tbody');
    const histCountEl = document.getElementById('history-count');
    if (histCountEl) histCountEl.textContent = history ? history.length : 0;
    const renderKey = JSON.stringify(history);
    if (renderKey === lastHistoryRenderKey) return;
    lastHistoryRenderKey = renderKey;

    if (!history || history.length === 0) {
        tbody.innerHTML = '<tr><td colspan="6" class="py-4 text-center text-slate-500 text-xs italic">Belum ada riwayat pengiriman selesai.</td></tr>';
        return;
    }

    tbody.innerHTML = '';
    history.forEach(h => {
        const tr = document.createElement('tr');
        tr.className = 'hover:bg-slate-800/40 transition-colors';
        const dist = h.totalDistance ? `${h.totalDistance}m` : '-';
        tr.innerHTML = `
            <td class="py-2 font-mono text-slate-400">#${h.orderId}</td>
            <td class="py-2 font-mono text-slate-400 text-[11px]">${escapeHtml(h.deliveredAt)}</td>
            <td class="py-2 font-bold text-slate-200">${escapeHtml(h.heroName)}</td>
            <td class="py-2 text-amber-300 font-semibold">${escapeHtml(h.itemName)}</td>
            <td class="py-2 text-amber-400 font-mono font-bold text-xs">${dist}</td>
            <td class="py-2 text-slate-400 font-mono text-[11px]">${escapeHtml(h.route)}</td>
        `;
        tbody.appendChild(tr);
    });
}

// Render SVG Map Graph (Nodes, Edges, Weights, Markers)
function renderSvgMap() {
    if (!gameState) return;

    // 1. Edges (Flight Corridors)
    const edgesGroup = document.getElementById('map-edges');
    const weightsGroup = document.getElementById('map-edge-weights');

    if (edgesGroup && edgesGroup.children.length === 0) {
        gameState.edges.forEach(e => {
            const n1 = gameState.nodes.find(n => n.id === e.from);
            const n2 = gameState.nodes.find(n => n.id === e.to);
            if (n1 && n2) {
                const u = Math.min(e.from, e.to);
                const v = Math.max(e.from, e.to);

                const line = document.createElementNS('http://www.w3.org/2000/svg', 'line');
                line.setAttribute('x1', n1.x);
                line.setAttribute('y1', n1.y);
                line.setAttribute('x2', n2.x);
                line.setAttribute('y2', n2.y);
                line.setAttribute('class', 'map-edge');
                line.setAttribute('id', `edge-${u}-${v}`);
                edgesGroup.appendChild(line);

                if (weightsGroup) {
                    const midX = (n1.x + n2.x) / 2;
                    const midY = (n1.y + n2.y) / 2;

                    const gWeight = document.createElementNS('http://www.w3.org/2000/svg', 'g');
                    gWeight.setAttribute('class', 'edge-weight-group');
                    gWeight.setAttribute('id', `weight-${u}-${v}`);
                    gWeight.style.cursor = 'pointer';

                    const rect = document.createElementNS('http://www.w3.org/2000/svg', 'rect');
                    rect.setAttribute('x', midX - 22);
                    rect.setAttribute('y', midY - 10);
                    rect.setAttribute('width', 44);
                    rect.setAttribute('height', 20);
                    rect.setAttribute('class', 'edge-weight-rect');

                    const text = document.createElementNS('http://www.w3.org/2000/svg', 'text');
                    text.setAttribute('x', midX);
                    text.setAttribute('y', midY);
                    text.setAttribute('class', 'edge-weight-text');
                    text.textContent = `${e.distance}m`;

                    gWeight.appendChild(rect);
                    gWeight.appendChild(text);

                    gWeight.onclick = () => {
                        document.getElementById('inspector-start-select').value = e.from;
                        document.getElementById('inspector-target-select').value = e.to;
                        runDijkstraInspection();
                    };

                    weightsGroup.appendChild(gWeight);
                }
            }
        });
    }

    // 2. Nodes (Vertices)
    const nodesGroup = document.getElementById('map-nodes');
    if (nodesGroup && nodesGroup.children.length === 0) {
        gameState.nodes.forEach(n => {
            const g = document.createElementNS('http://www.w3.org/2000/svg', 'g');

            const circle = document.createElementNS('http://www.w3.org/2000/svg', 'circle');
            circle.setAttribute('cx', n.x);
            circle.setAttribute('cy', n.y);
            circle.setAttribute('r', 13);
            circle.setAttribute('class', 'map-node-circle');
            circle.setAttribute('id', `node-circle-${n.id}`);

            let fill = '#7f8c8d';
            if (n.zone === 'Base') fill = (n.id === 1) ? '#3fb87f' : '#e5484d';
            else if (n.zone === 'Tower') fill = '#f59e0b';
            else if (n.zone === 'River') fill = '#0ea5e9';
            else if (n.zone === 'SecretShop') fill = '#8b5cf6';
            else if (n.zone === 'Roshan') fill = '#ec4899';
            circle.setAttribute('fill', fill);
            circle.setAttribute('stroke', '#ffffff');
            circle.setAttribute('stroke-width', '2.5');

            circle.onclick = () => {
                const locSelect = document.getElementById('target-location-select');
                if (locSelect) {
                    locSelect.value = n.id;
                }
                highlightSelectedTargetNode(n.id);
                document.getElementById('inspector-target-select').value = n.id;
                runDijkstraInspection();
                showToast(`Tujuan pengiriman dipilih: [${n.name}]`);
            };

            const label = document.createElementNS('http://www.w3.org/2000/svg', 'text');
            const L = NODE_LAYOUT[n.id] || { dx: 0, dy: 26, anchor: 'middle' };
            label.setAttribute('x', n.x + L.dx);
            label.setAttribute('y', n.y + L.dy);
            label.setAttribute('text-anchor', L.anchor);
            label.setAttribute('class', 'map-node-label');
            label.textContent = n.name;

            g.appendChild(circle);
            g.appendChild(label);
            nodesGroup.appendChild(g);
        });
    }

    // 3. Heroes Markers
    const heroesLayer = document.getElementById('heroes-layer');
    if (heroesLayer) {
        heroesLayer.innerHTML = '';
        const seenAtNode = {};
        gameState.heroes.forEach(h => {
            const node = gameState.nodes.find(n => n.id === h.locationNodeId);
            if (node) {
                const slot = seenAtNode[node.id] || 0;
                seenAtNode[node.id] = slot + 1;
                const lift = slot * 26;
                const conf = HERO_CONFIG[h.id] || { markerColor: '#06b6d4' };

                const g = document.createElementNS('http://www.w3.org/2000/svg', 'g');

                const circle = document.createElementNS('http://www.w3.org/2000/svg', 'circle');
                circle.setAttribute('cx', node.x);
                circle.setAttribute('cy', node.y - 22 - lift);
                circle.setAttribute('r', 8);
                circle.setAttribute('fill', conf.markerColor);
                circle.setAttribute('class', 'hero-marker-circle');

                const text = document.createElementNS('http://www.w3.org/2000/svg', 'text');
                text.setAttribute('x', node.x);
                text.setAttribute('y', node.y - 34 - lift);
                text.setAttribute('text-anchor', 'middle');
                text.setAttribute('class', 'hero-marker-label');
                text.textContent = `[${h.name}]`;

                g.appendChild(circle);
                g.appendChild(text);
                heroesLayer.appendChild(g);
            }
        });
    }

    // 4. Courier Position (#courier-g via CSS transform)
    if (!isAnimating) {
        const cNode = gameState.nodes.find(n => n.id === gameState.courier.currentNodeId);
        const courierG = document.getElementById('courier-g');
        if (cNode && courierG) {
            courierG.style.transform = `translate(${cNode.x}px, ${cNode.y}px)`;
        }
    }
}

// Animate Courier flying along the optimal path
async function animateCourierPath(pathNodes, statusDuringFlight = 1) {
    if (!pathNodes || pathNodes.length <= 1) return;
    isAnimating = true;
    setActionButtonsDisabled(true);
    setCourierStatusBadge(statusDuringFlight);

    const courierG = document.getElementById('courier-g');

    try {
        clearPathHighlights();
        for (let i = 0; i < pathNodes.length - 1; i++) {
            const u = Math.min(pathNodes[i], pathNodes[i + 1]);
            const v = Math.max(pathNodes[i], pathNodes[i + 1]);
            const edgeEl = document.getElementById(`edge-${u}-${v}`);
            if (edgeEl) edgeEl.classList.add('highlighted');
            const weightEl = document.getElementById(`weight-${u}-${v}`);
            if (weightEl) weightEl.classList.add('highlighted');
        }

        for (let i = 0; i < pathNodes.length; i++) {
            const nodeId = pathNodes[i];
            const node = gameState.nodes.find(n => n.id === nodeId);
            if (node && courierG) {
                courierG.style.transform = `translate(${node.x}px, ${node.y}px)`;
                playStepTick();
                await new Promise(r => setTimeout(r, 550));
            }
        }

        highlightTimer = setTimeout(() => {
            clearPathHighlights();
            highlightTimer = null;
        }, 1200);
    } finally {
        isAnimating = false;
        setActionButtonsDisabled(false);
    }
}

function clearPathHighlights() {
    if (highlightTimer) {
        clearTimeout(highlightTimer);
        highlightTimer = null;
    }
    document.querySelectorAll('.map-edge.highlighted, .map-edge.highlighted-bfs').forEach(el => el.classList.remove('highlighted', 'highlighted-bfs'));
    document.querySelectorAll('.edge-weight-group.highlighted, .edge-weight-group.highlighted-bfs').forEach(el => el.classList.remove('highlighted', 'highlighted-bfs'));
}

// Order Item (Enqueue)
async function submitOrder() {
    const heroId = selectedHeroId;
    const itemData = document.getElementById('item-select').value.split('|');
    const itemName = itemData[0];
    const cost = itemData[1];
    const isPriority = itemData[2];
    const targetNodeId = document.getElementById('target-location-select').value || '1';

    try {
        await initRuntime();
        let data;
        if (runtimeMode === 'cpp') {
            const params = new URLSearchParams({ heroId, item: itemName, cost, priority: isPriority, targetNodeId });
            const res = await fetch(`${API_BASE}/order`, { method: 'POST', body: params });
            data = await res.json();
        } else if (runtimeMode === 'wasm') {
            const priorityFlag = (isPriority === true || isPriority === 'true' || isPriority === 1 || isPriority === '1') ? 1 : 0;
            data = wasmJson(
                'wasm_order_item',
                ['number', 'string', 'number', 'number', 'number'],
                [Number(heroId), String(itemName), Number(cost), priorityFlag, Number(targetNodeId)]
            );
        } else {
            throw new Error('Engine belum siap.');
        }

        if (data.success) {
            playGoldSound();
            showToast(data.message);
            await fetchState();
        } else {
            showToast(`Gagal: ${data.message}`);
        }
    } catch (e) {
        showToast('Error koneksi ke server.');
    }
}

// Cancel Order from Queue
window.cancelOrder = async function(orderId) {
    try {
        await initRuntime();
        let data;
        if (runtimeMode === 'cpp') {
            const params = new URLSearchParams({ orderId });
            const res = await fetch(`${API_BASE}/cancel`, { method: 'POST', body: params });
            data = await res.json();
        } else if (runtimeMode === 'wasm') {
            data = wasmJson('wasm_cancel_order', ['number'], [Number(orderId)]);
        } else {
            throw new Error('Engine belum siap.');
        }

        showToast(data.message);
        if (data.success) {
            playGoldSound();
        }
        await fetchState();
    } catch (e) {
        showToast('Error saat membatalkan pesanan.');
    }
};

// Deliver Next via DIJKSTRA
async function deliverNext() {
    if (isAnimating) return;
    try {
        await initRuntime();
        let data;
        if (runtimeMode === 'cpp') {
            const res = await fetch(`${API_BASE}/deliver`, { method: 'POST' });
            data = await res.json();
        } else if (runtimeMode === 'wasm') {
            data = wasmJson('wasm_deliver_next');
        } else {
            throw new Error('Engine belum siap.');
        }

        if (data.success) {
            showToast(data.message);
            await animateCourierPath(data.path, 1);
            playDeliveryChime();
            await fetchState();
        } else {
            showToast(data.message);
        }
    } catch (e) {
        showToast('Gagal memproses pengiriman kurir.');
    }
}

// Return to Base
async function returnToBase() {
    if (isAnimating) return;
    try {
        await initRuntime();
        let data;
        if (runtimeMode === 'cpp') {
            const res = await fetch(`${API_BASE}/return`, { method: 'POST' });
            data = await res.json();
        } else if (runtimeMode === 'wasm') {
            data = wasmJson('wasm_return_to_base');
        } else {
            throw new Error('Engine belum siap.');
        }
        showToast(data.message);
        if (data.path && data.path.length > 1) {
            await animateCourierPath(data.path, 2);
        }
        await fetchState();
    } catch (e) {
        showToast('Gagal memulangkan kurir.');
    }
}

// Run Dijkstra Route Inspection (Weighted Shortest Path)
async function runDijkstraInspection() {
    if (!gameState) return;
    const start = document.getElementById('inspector-start-select').value;
    const target = document.getElementById('inspector-target-select').value;

    try {
        await initRuntime();
        let data;
        if (runtimeMode === 'cpp') {
            const res = await fetch(`${API_BASE}/dijkstra?start=${start}&target=${target}`);
            data = await res.json();
        } else if (runtimeMode === 'wasm') {
            data = wasmJson('wasm_dijkstra', ['number', 'number'], [Number(start), Number(target)]);
        } else {
            return;
        }

        const resultEl = document.getElementById('inspector-result-text');
        if (data.found) {
            const pathNames = data.path.map(id => {
                const n = gameState.nodes.find(node => node.id === id);
                return n ? `[${escapeHtml(n.name)}]` : escapeHtml(id);
            }).join(' &rarr; ');

            resultEl.innerHTML = `
                <div class="space-y-1.5">
                    <div class="flex items-center gap-2 flex-wrap">
                        <span class="px-2 py-0.5 rounded bg-amber-500/20 text-amber-300 font-bold uppercase tracking-wider text-[10px] border border-amber-500/40">Dijkstra Shortest Path</span>
                        <span class="text-amber-400 font-bold font-mono">Total Bobot Jarak: ${data.totalDistance} meter</span>
                        <span>&bull;</span>
                        <span class="text-emerald-400 font-bold font-mono">Waktu Terbang: ${data.flightTimeSec} detik</span>
                    </div>
                    <div class="text-slate-100 font-bold">Rute Optimal: ${pathNames}</div>
                    <div class="text-slate-400 text-[11px]">Urutan Relaksasi Dijkstra: [${data.visited.map(escapeHtml).join(', ')}]</div>
                </div>
            `;

            clearPathHighlights();
            for (let i = 0; i < data.path.length - 1; i++) {
                const u = Math.min(data.path[i], data.path[i + 1]);
                const v = Math.max(data.path[i], data.path[i + 1]);
                const edgeEl = document.getElementById(`edge-${u}-${v}`);
                if (edgeEl) edgeEl.classList.add('highlighted');
                const weightEl = document.getElementById(`weight-${u}-${v}`);
                if (weightEl) weightEl.classList.add('highlighted');
            }
            playTone(950, 0.1, 'sine', 0.15);
        } else {
            resultEl.innerHTML = `<span class="text-red-400 font-bold">Tidak ditemukan jalur penghubung antara titik #${escapeHtml(start)} dan #${escapeHtml(target)}!</span>`;
        }
    } catch (e) {
        console.error(e);
    }
}

// Run BFS Route Inspection (Hop-based unweighted comparison)
async function runBfsInspection() {
    if (!gameState) return;
    const start = document.getElementById('inspector-start-select').value;
    const target = document.getElementById('inspector-target-select').value;

    try {
        await initRuntime();
        let data;
        if (runtimeMode === 'cpp') {
            const res = await fetch(`${API_BASE}/bfs?start=${start}&target=${target}`);
            data = await res.json();
        } else if (runtimeMode === 'wasm') {
            data = wasmJson('wasm_bfs', ['number', 'number'], [Number(start), Number(target)]);
        } else {
            return;
        }

        const resultEl = document.getElementById('inspector-result-text');
        if (data.found) {
            const pathNames = data.path.map(id => {
                const n = gameState.nodes.find(node => node.id === id);
                return n ? `[${escapeHtml(n.name)}]` : escapeHtml(id);
            }).join(' &rarr; ');

            resultEl.innerHTML = `
                <div class="space-y-1.5">
                    <div class="flex items-center gap-2 flex-wrap">
                        <span class="px-2 py-0.5 rounded bg-sky-500/20 text-sky-300 font-bold uppercase tracking-wider text-[10px] border border-sky-500/40">BFS Unweighted Hops</span>
                        <span class="text-sky-300 font-bold font-mono">Jumlah Hop: ${data.path.length - 1} lompatan (${data.path.length} titik)</span>
                    </div>
                    <div class="text-slate-100 font-bold">Rute BFS: ${pathNames}</div>
                    <div class="text-slate-400 text-[11px]">Urutan Eksplorasi BFS: [${data.visited.map(escapeHtml).join(', ')}]</div>
                </div>
            `;

            clearPathHighlights();
            for (let i = 0; i < data.path.length - 1; i++) {
                const u = Math.min(data.path[i], data.path[i + 1]);
                const v = Math.max(data.path[i], data.path[i + 1]);
                const edgeEl = document.getElementById(`edge-${u}-${v}`);
                if (edgeEl) edgeEl.classList.add('highlighted-bfs');
                const weightEl = document.getElementById(`weight-${u}-${v}`);
                if (weightEl) weightEl.classList.add('highlighted-bfs');
            }
            playTone(700, 0.1, 'triangle', 0.12);
        } else {
            resultEl.innerHTML = `<span class="text-red-400 font-bold">Tidak ditemukan jalur penghubung!</span>`;
        }
    } catch (e) {
        console.error(e);
    }
}

// Save & Load Database (SQLite Lokal atau TiDB Cloud + localStorage)
async function saveDatabase() {
    try {
        await initRuntime();
        if (runtimeMode === 'cpp') {
            const res = await fetch(`${API_BASE}/save`, { method: 'POST' });
            const data = await res.json();
            if (data.success) {
                showToast('Pertandingan berhasil disimpan ke SQLite (dota_save.db)!');
                playGoldSound();
            } else {
                showToast('Gagal menyimpan data ke database.');
            }
            return;
        }

        if (runtimeMode !== 'wasm') {
            showToast('Engine belum siap untuk menyimpan data.');
            return;
        }

        const currentState = wasmJson('wasm_get_state_json');
        const backupPayload = {
            ...currentState,
            history: Array.isArray(currentState.history) ? [...currentState.history].reverse() : []
        };
        try {
            localStorage.setItem(LOCAL_BACKUP_KEY, JSON.stringify(backupPayload));
        } catch (storageErr) {
            console.warn('Backup localStorage gagal:', storageErr);
        }

        if (runtimeTidbConfigured) {
            const res = await fetch(`${API_BASE}/save`, {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify(currentState)
            });
            const data = await res.json();
            if (res.ok && data.success) {
                showToast('Pertandingan berhasil disimpan ke TiDB Cloud!');
                playGoldSound();
            } else {
                showToast(data.message || 'Gagal menyimpan ke TiDB Cloud (backup lokal tersimpan).');
            }
        } else {
            showToast('Pertandingan disimpan ke browser (localStorage).\nAtur env TiDB Cloud di Vercel untuk cloud database.');
            playGoldSound();
        }
    } catch (e) {
        showToast('Gagal menyimpan ke database.');
    }
}

async function loadDatabase() {
    try {
        await initRuntime();
        if (runtimeMode === 'cpp') {
            const res = await fetch(`${API_BASE}/load`, { method: 'POST' });
            const data = await res.json();
            if (data.success) {
                showToast('Data pertandingan berhasil dimuat dari SQLite!');
                playBattleHorn();
                await fetchState();
            } else {
                showToast('Belum ada data simpanan yang valid di database.');
            }
            return;
        }

        if (runtimeMode !== 'wasm') {
            showToast('Engine belum siap untuk memuat data.');
            return;
        }

        if (runtimeTidbConfigured) {
            const res = await fetch(`${API_BASE}/load`, { method: 'POST' });
            const data = await res.json();
            if (res.ok && data.success && data.state) {
                hydrateWasmFromState(data.state);
                showToast('Data pertandingan berhasil dimuat dari TiDB Cloud!');
                playBattleHorn();
                await fetchState();
                return;
            }
            if (res.ok && data && !data.success) {
                showToast(data.message || 'Belum ada data simpanan di TiDB Cloud.');
                return;
            }
        }

        const rawBackup = localStorage.getItem(LOCAL_BACKUP_KEY);
        if (rawBackup) {
            hydrateWasmFromState(JSON.parse(rawBackup));
            showToast('Data pertandingan dimuat dari browser (localStorage).');
            playBattleHorn();
            await fetchState();
        } else {
            showToast('Belum ada data simpanan. Hubungkan TiDB Cloud atau klik Simpan terlebih dahulu.');
        }
    } catch (e) {
        showToast('Gagal memuat database.');
    }
}

// Setup Event Listeners
document.addEventListener('DOMContentLoaded', async () => {
    renderItemShopGrid();
    await fetchState();
    if (runtimeMode === 'cpp') {
        setInterval(fetchState, 3000); // Poll native C++ server every 3 seconds
    }

    document.getElementById('btn-submit-order').onclick = submitOrder;
    document.getElementById('btn-deliver-next').onclick = deliverNext;
    document.getElementById('btn-return-base').onclick = returnToBase;
    document.getElementById('btn-run-dijkstra').onclick = runDijkstraInspection;
    document.getElementById('btn-run-bfs').onclick = runBfsInspection;
    document.getElementById('btn-save-db').onclick = saveDatabase;
    document.getElementById('btn-load-db').onclick = loadDatabase;

    document.getElementById('btn-tick-time').onclick = async () => {
        try {
            await initRuntime();
            if (runtimeMode === 'cpp') {
                await fetch(`${API_BASE}/tick`, { method: 'POST' });
            } else if (runtimeMode === 'wasm') {
                wasmJson('wasm_tick', ['number'], [30]);
            }
            await fetchState();
        } catch (e) {
            showToast('Gagal memajukan waktu.');
        }
    };

    document.getElementById('btn-toggle-sound').onclick = () => {
        soundEnabled = !soundEnabled;
        const useEl = document.getElementById('sound-icon-use');
        if (useEl) {
            useEl.setAttribute('href', soundEnabled ? '#i-sound' : '#i-mute');
        }
        if (soundEnabled) playBattleHorn();
    };

    // Tab switching: Antrean vs Riwayat
    const tabQueueBtn = document.getElementById('tab-btn-queue');
    const tabHistBtn = document.getElementById('tab-btn-history');
    const tabQueuePanel = document.getElementById('tab-panel-queue');
    const tabHistPanel = document.getElementById('tab-panel-history');
    const activeTabTag = document.getElementById('active-tab-tag');

    function switchRightTab(tab) {
        const isQueue = tab === 'queue';
        if (tabQueueBtn) {
            tabQueueBtn.classList.toggle('active', isQueue);
            tabQueueBtn.setAttribute('aria-selected', String(isQueue));
        }
        if (tabHistBtn) {
            tabHistBtn.classList.toggle('active', !isQueue);
            tabHistBtn.setAttribute('aria-selected', String(!isQueue));
        }
        if (tabQueuePanel) tabQueuePanel.classList.toggle('hidden', !isQueue);
        if (tabHistPanel) tabHistPanel.classList.toggle('hidden', isQueue);
        if (activeTabTag) {
            activeTabTag.textContent = isQueue ? 'FIFO' : 'LOG';
            activeTabTag.className = isQueue ? 'tag tag-sky' : 'tag tag-gold';
        }
    }

    if (tabQueueBtn) tabQueueBtn.onclick = () => switchRightTab('queue');
    if (tabHistBtn) tabHistBtn.onclick = () => switchRightTab('history');

    // User gesture unlock audio
    document.body.addEventListener('click', () => getAudioContext(), { once: true });
});
