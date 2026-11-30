// ==========================================
// DOTA 2 COURIER DELIVERY - FRONTEND CLIENT
// ==========================================

const API_BASE = 'http://localhost:8080/api';

let gameState = null;
let soundEnabled = true;
let isAnimating = false;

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

function playBfsTick() {
    playTone(800, 0.05, 'sine', 0.08);
}

// Toast Notification
function showToast(message) {
    const toast = document.getElementById('toast');
    toast.textContent = message;
    toast.classList.add('show');
    setTimeout(() => toast.classList.remove('show'), 3500);
}

// Initialize & Fetch State
async function fetchState() {
    try {
        const res = await fetch(`${API_BASE}/state`);
        if (!res.ok) return;
        gameState = await res.json();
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

    const courierStateMap = {
        0: 'Idle di Base (Fountain)',
        1: 'Sedang Terbang (Mengantar Item)',
        2: 'Kembali ke Fountain'
    };
    document.getElementById('courier-status').textContent = courierStateMap[gameState.courier.state] || 'Standby';

    // 2. Render Hero Select Options (if not already populated)
    const heroSelect = document.getElementById('hero-select');
    if (heroSelect.children.length === 0) {
        gameState.heroes.forEach(h => {
            const opt = document.createElement('option');
            opt.value = h.id;
            opt.textContent = `${h.name} (${h.role}) - Gold: ${h.gold}g`;
            heroSelect.appendChild(opt);
        });
        heroSelect.onchange = syncTargetLocationWithHero;
    } else {
        // Update gold values in options
        Array.from(heroSelect.options).forEach(opt => {
            const h = gameState.heroes.find(item => item.id == opt.value);
            if (h) opt.textContent = `${h.name} (${h.role}) - Gold: ${h.gold}g`;
        });
    }

    // 2b. Render Target Location Dropdown (Bisa dipilih kemana kurir mengantar)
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

    // 3. Render BFS Select Dropdowns
    const bfsStart = document.getElementById('bfs-start-select');
    const bfsTarget = document.getElementById('bfs-target-select');
    if (bfsStart.children.length === 0) {
        gameState.nodes.forEach(n => {
            const o1 = document.createElement('option');
            o1.value = n.id;
            o1.textContent = `${n.id}. ${n.name}`;
            bfsStart.appendChild(o1);

            const o2 = document.createElement('option');
            o2.value = n.id;
            o2.textContent = `${n.id}. ${n.name}`;
            bfsTarget.appendChild(o2);
        });
        bfsTarget.value = '5'; // Default to River Mid
    }

    // 4. Render Queue (Linear Data Structure)
    renderQueueList(gameState.queue);

    // 5. Render History Table
    renderHistoryTable(gameState.history);

    // 6. Render SVG Map
    renderSvgMap();
}

// Sync target location dropdown with current hero's lane position
function syncTargetLocationWithHero() {
    if (!gameState) return;
    const heroId = document.getElementById('hero-select').value;
    const hero = gameState.heroes.find(h => h.id == heroId);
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

function renderQueueList(queue) {
    const container = document.getElementById('queue-container');
    const countEl = document.getElementById('queue-count');
    countEl.textContent = queue.length;

    if (!queue || queue.length === 0) {
        container.innerHTML = '<div class="text-center py-6 text-slate-500 text-xs italic">Antrean kurir kosong. Pilih hero & item di atas untuk memesan.</div>';
        return;
    }

    container.innerHTML = '';
    queue.forEach(item => {
        const itemEl = document.createElement('div');
        const isPrio = item.isPriority;
        itemEl.className = `p-3 rounded-xl border flex items-center justify-between gap-3 transition-all ${
            isPrio 
                ? 'bg-red-950/20 border-red-500/40 shadow-sm shadow-red-500/10' 
                : 'bg-slate-900/60 border-slate-800 hover:border-slate-700'
        }`;

        itemEl.innerHTML = `
            <div class="flex flex-col gap-0.5 min-w-0">
                <div class="flex items-center gap-2">
                    <span class="font-bold text-sm text-slate-100 truncate">
                        #${item.orderId} ${item.itemName} &rarr; ${item.heroName}
                    </span>
                    ${isPrio ? '<span class="text-[9px] font-bold px-1.5 py-0.5 rounded bg-red-500/20 text-red-400 border border-red-500/30 uppercase tracking-widest">Darurat</span>' : ''}
                </div>
                <div class="text-xs text-slate-400 flex items-center gap-1.5">
                    <span>📍 Tujuan: <strong class="text-amber-300 font-semibold">${item.targetNodeName || 'Titik #' + item.targetNodeId}</strong></span>
                    <span>•</span>
                    <span class="text-amber-400 font-mono">${item.itemCost}g</span>
                    <span>•</span>
                    <span class="text-[11px] font-mono text-slate-500">${item.timestamp}</span>
                </div>
            </div>
            <button onclick="cancelOrder(${item.orderId})" class="shrink-0 px-2.5 py-1.5 rounded-lg text-xs font-bold text-red-400 bg-red-500/10 hover:bg-red-500 hover:text-white border border-red-500/30 transition-all active:scale-95 flex items-center gap-1" title="Batalkan Pesanan">
                <span>✖</span> Batal
            </button>
        `;
        container.appendChild(itemEl);
    });
}

function renderHistoryTable(history) {
    const tbody = document.getElementById('history-tbody');
    if (!history || history.length === 0) {
        tbody.innerHTML = '<tr><td colspan="5" class="py-4 text-center text-slate-500 text-xs italic">Belum ada riwayat pengiriman.</td></tr>';
        return;
    }

    tbody.innerHTML = '';
    history.forEach(h => {
        const tr = document.createElement('tr');
        tr.className = 'hover:bg-slate-800/40 transition-colors';
        tr.innerHTML = `
            <td class="py-2 font-mono text-slate-400">#${h.orderId}</td>
            <td class="py-2 font-mono text-slate-400 text-[11px]">${h.deliveredAt}</td>
            <td class="py-2 font-bold text-slate-200">${h.heroName}</td>
            <td class="py-2 text-amber-400 font-semibold">${h.itemName}</td>
            <td class="py-2 text-slate-400 font-mono text-[11px]">${h.route}</td>
        `;
        tbody.appendChild(tr);
    });
}

// Render SVG Map Graph
function renderSvgMap() {
    if (!gameState) return;

    // Edges
    const edgesGroup = document.getElementById('map-edges');
    if (edgesGroup.children.length === 0) {
        gameState.edges.forEach(e => {
            const n1 = gameState.nodes.find(n => n.id === e.from);
            const n2 = gameState.nodes.find(n => n.id === e.to);
            if (n1 && n2) {
                const line = document.createElementNS('http://www.w3.org/2000/svg', 'line');
                line.setAttribute('x1', n1.x);
                line.setAttribute('y1', n1.y);
                line.setAttribute('x2', n2.x);
                line.setAttribute('y2', n2.y);
                line.setAttribute('class', 'map-edge');
                line.setAttribute('id', `edge-${Math.min(e.from, e.to)}-${Math.max(e.from, e.to)}`);
                edgesGroup.appendChild(line);
            }
        });
    }

    // Nodes (Vertices)
    const nodesGroup = document.getElementById('map-nodes');
    if (nodesGroup.children.length === 0) {
        gameState.nodes.forEach(n => {
            const g = document.createElementNS('http://www.w3.org/2000/svg', 'g');

            const circle = document.createElementNS('http://www.w3.org/2000/svg', 'circle');
            circle.setAttribute('cx', n.x);
            circle.setAttribute('cy', n.y);
            circle.setAttribute('r', 13);
            circle.setAttribute('class', 'map-node-circle');
            circle.setAttribute('id', `node-circle-${n.id}`);

            // Color based on zone
            let fill = '#7f8c8d';
            if (n.zone === 'Base') fill = (n.id === 1) ? '#2ecc71' : '#c0392b';
            else if (n.zone === 'Tower') fill = '#f39c12';
            else if (n.zone === 'River') fill = '#3498db';
            else if (n.zone === 'SecretShop') fill = '#9b59b6';
            else if (n.zone === 'Roshan') fill = '#e74c3c';
            circle.setAttribute('fill', fill);
            circle.setAttribute('stroke', '#fff');
            circle.setAttribute('stroke-width', '2');

            // Click node to select delivery destination & view BFS
            circle.onclick = () => {
                const locSelect = document.getElementById('target-location-select');
                if (locSelect) {
                    locSelect.value = n.id;
                }
                highlightSelectedTargetNode(n.id);
                document.getElementById('bfs-target-select').value = n.id;
                runBfsInspection();
                showToast(`📍 Lokasi tujuan pengiriman dipilih: [${n.name}]`);
            };

            const label = document.createElementNS('http://www.w3.org/2000/svg', 'text');
            label.setAttribute('x', n.x);
            label.setAttribute('y', n.y + 26);
            label.setAttribute('text-anchor', 'middle');
            label.setAttribute('class', 'map-node-label');
            label.textContent = n.name;

            g.appendChild(circle);
            g.appendChild(label);
            nodesGroup.appendChild(g);
        });
    }

    // Heroes Markers
    const heroesLayer = document.getElementById('heroes-layer');
    heroesLayer.innerHTML = '';
    gameState.heroes.forEach(h => {
        const node = gameState.nodes.find(n => n.id === h.locationNodeId);
        if (node) {
            const g = document.createElementNS('http://www.w3.org/2000/svg', 'g');

            const circle = document.createElementNS('http://www.w3.org/2000/svg', 'circle');
            circle.setAttribute('cx', node.x);
            circle.setAttribute('cy', node.y - 20);
            circle.setAttribute('r', 8);
            circle.setAttribute('class', 'hero-marker-circle');

            const text = document.createElementNS('http://www.w3.org/2000/svg', 'text');
            text.setAttribute('x', node.x);
            text.setAttribute('y', node.y - 32);
            text.setAttribute('text-anchor', 'middle');
            text.setAttribute('class', 'hero-marker-label');
            text.textContent = `[${h.name}]`;

            g.appendChild(circle);
            g.appendChild(text);
            heroesLayer.appendChild(g);
        }
    });

    // Courier Position
    if (!isAnimating) {
        const cNode = gameState.nodes.find(n => n.id === gameState.courier.currentNodeId);
        if (cNode) {
            const marker = document.getElementById('courier-marker');
            const icon = document.getElementById('courier-icon');
            marker.setAttribute('cx', cNode.x);
            marker.setAttribute('cy', cNode.y);
            icon.setAttribute('x', cNode.x);
            icon.setAttribute('y', cNode.y + 5);
        }
    }
}

// Animate Courier flying along the BFS Path
async function animateCourierPath(pathNodes) {
    if (!pathNodes || pathNodes.length <= 1) return;
    isAnimating = true;

    const marker = document.getElementById('courier-marker');
    const icon = document.getElementById('courier-icon');

    // Highlight path edges
    for (let i = 0; i < pathNodes.length - 1; i++) {
        const u = Math.min(pathNodes[i], pathNodes[i+1]);
        const v = Math.max(pathNodes[i], pathNodes[i+1]);
        const edgeEl = document.getElementById(`edge-${u}-${v}`);
        if (edgeEl) edgeEl.classList.add('highlighted');
    }

    // Step by step flight
    for (let i = 0; i < pathNodes.length; i++) {
        const nodeId = pathNodes[i];
        const node = gameState.nodes.find(n => n.id === nodeId);
        if (node) {
            marker.setAttribute('cx', node.x);
            marker.setAttribute('cy', node.y);
            icon.setAttribute('x', node.x);
            icon.setAttribute('y', node.y + 5);
            playBfsTick();
            await new Promise(r => setTimeout(r, 600));
        }
    }

    // Un-highlight edges
    document.querySelectorAll('.map-edge.highlighted').forEach(el => el.classList.remove('highlighted'));
    isAnimating = false;
}

// Order Item
async function submitOrder() {
    const heroId = document.getElementById('hero-select').value;
    const itemData = document.getElementById('item-select').value.split('|');
    const itemName = itemData[0];
    const cost = itemData[1];
    const isPriority = itemData[2];
    const targetNodeId = document.getElementById('target-location-select').value || '1';

    try {
        const params = new URLSearchParams({ heroId, item: itemName, cost, priority: isPriority, targetNodeId });
        const res = await fetch(`${API_BASE}/order`, { method: 'POST', body: params });
        const data = await res.json();

        if (data.success) {
            playGoldSound();
            showToast(data.message);
            fetchState();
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
        const params = new URLSearchParams({ orderId });
        const res = await fetch(`${API_BASE}/cancel`, { method: 'POST', body: params });
        const data = await res.json();

        showToast(data.message);
        playGoldSound();
        fetchState();
    } catch (e) {
        showToast('Error saat membatalkan pesanan.');
    }
};

// Deliver Next via BFS
async function deliverNext() {
    if (isAnimating) return;
    try {
        const res = await fetch(`${API_BASE}/deliver`, { method: 'POST' });
        const data = await res.json();

        if (data.success) {
            showToast(data.message);
            await animateCourierPath(data.path);
            playDeliveryChime();
            fetchState();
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
        const res = await fetch(`${API_BASE}/return`, { method: 'POST' });
        const data = await res.json();
        showToast(data.message);
        fetchState();
    } catch (e) {
        showToast('Gagal memulangkan kurir.');
    }
}

// Run BFS Route Inspection
async function runBfsInspection() {
    const start = document.getElementById('bfs-start-select').value;
    const target = document.getElementById('bfs-target-select').value;

    try {
        const res = await fetch(`${API_BASE}/bfs?start=${start}&target=${target}`);
        const data = await res.json();

        const resultEl = document.getElementById('bfs-result-text');
        if (data.found) {
            const pathNames = data.path.map(id => {
                const n = gameState.nodes.find(node => node.id === id);
                return n ? n.name : id;
            }).join(' &rarr; ');

            resultEl.innerHTML = `<strong>Rute BFS (${data.path.length} titik):</strong> ${pathNames}<br><span style="color:#888;">Urutan eksplorasi BFS: [${data.visited.join(', ')}]</span>`;

            // Highlight path temporarily
            document.querySelectorAll('.map-edge.highlighted').forEach(el => el.classList.remove('highlighted'));
            for (let i = 0; i < data.path.length - 1; i++) {
                const u = Math.min(data.path[i], data.path[i+1]);
                const v = Math.max(data.path[i], data.path[i+1]);
                const edgeEl = document.getElementById(`edge-${u}-${v}`);
                if (edgeEl) edgeEl.classList.add('highlighted');
            }
            playBfsTick();
        } else {
            resultEl.innerHTML = `<span style="color:#ff6b6b;">Tidak ditemukan rute penghubung!</span>`;
        }
    } catch (e) {
        console.error(e);
    }
}

// Save & Load Database
async function saveDatabase() {
    try {
        const res = await fetch(`${API_BASE}/save`, { method: 'POST' });
        const data = await res.json();
        if (data.success) {
            showToast('Pertandingan berhasil disimpan ke SQLite (dota_save.db)!');
            playGoldSound();
        }
    } catch (e) {
        showToast('Gagal menyimpan ke database.');
    }
}

async function loadDatabase() {
    try {
        const res = await fetch(`${API_BASE}/load`, { method: 'POST' });
        const data = await res.json();
        if (data.success) {
            showToast('Data pertandingan berhasil dimuat dari SQLite!');
            playBattleHorn();
            fetchState();
        }
    } catch (e) {
        showToast('Gagal memuat database.');
    }
}

// Setup Event Listeners
document.addEventListener('DOMContentLoaded', () => {
    fetchState();
    setInterval(fetchState, 3000); // Poll every 3 seconds

    document.getElementById('btn-submit-order').onclick = submitOrder;
    document.getElementById('btn-deliver-next').onclick = deliverNext;
    document.getElementById('btn-return-base').onclick = returnToBase;
    document.getElementById('btn-run-bfs').onclick = runBfsInspection;
    document.getElementById('btn-save-db').onclick = saveDatabase;
    document.getElementById('btn-load-db').onclick = loadDatabase;

    document.getElementById('btn-tick-time').onclick = async () => {
        await fetch(`${API_BASE}/tick`, { method: 'POST' });
        fetchState();
    };

    document.getElementById('btn-toggle-sound').onclick = () => {
        soundEnabled = !soundEnabled;
        const btn = document.getElementById('btn-toggle-sound');
        btn.textContent = soundEnabled ? '🔊' : '🔇';
        if (soundEnabled) playBattleHorn();
    };

    // User gesture unlock audio
    document.body.addEventListener('click', () => getAudioContext(), { once: true });
});
