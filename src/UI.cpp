#include "UI.h"
#include <sstream>
#include <iomanip>

#define BTN_BUY_ITEM     2001
#define BTN_DISPATCH     2002
#define BTN_SPEED_BURST  2003
#define BTN_RETURN_BASE  2004
#define BTN_TICK         2005
#define BTN_SAVE_DB      2006
#define BTN_LOAD_DB      2007
#define BTN_SOUND        2008

static DotaGUI* g_pDotaApp = nullptr;

LRESULT CALLBACK DotaWindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (g_pDotaApp != nullptr) {
        return g_pDotaApp->handleMessage(hwnd, uMsg, wParam, lParam);
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

DotaGUI::DotaGUI(HINSTANCE hInst)
    : hInstance(hInst), hWnd(nullptr), db("dota_save.db"), selectedHeroId(1) {
    g_pDotaApp = this;
    latestLog = "Selamat datang di DOTA 2 - Courier Delivery & Map Navigation Simulator!\nBeli item untuk hero dan terbangkan kurir untuk mengantar item via rute terpendek.";
}

DotaGUI::~DotaGUI() {
    g_pDotaApp = nullptr;
}

void DotaGUI::registerWindowClass() {
    WNDCLASSEX wc = {};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = DotaWindowProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = "Dota2CourierWindowClass";

    RegisterClassEx(&wc);
}

void DotaGUI::createControls() {
    int btnX = 840;
    int btnY = 75;
    int btnW = 175;
    int btnH = 34;
    int gap = 40;

    CreateWindow("BUTTON", "+ Beli Item & Antrekan", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                 btnX, btnY + 0 * gap, btnW, btnH, hWnd, (HMENU)BTN_BUY_ITEM, hInstance, nullptr);

    CreateWindow("BUTTON", "🚀 Terbangkan Kurir (Kirim)", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                 btnX, btnY + 1 * gap, btnW, btnH, hWnd, (HMENU)BTN_DISPATCH, hInstance, nullptr);

    CreateWindow("BUTTON", "⚡ Speed Burst (Boost)", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                 btnX, btnY + 2 * gap, btnW, btnH, hWnd, (HMENU)BTN_SPEED_BURST, hInstance, nullptr);

    CreateWindow("BUTTON", "🏠 Return to Base", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                 btnX, btnY + 3 * gap, btnW, btnH, hWnd, (HMENU)BTN_RETURN_BASE, hInstance, nullptr);

    CreateWindow("BUTTON", "⏰ Maju Waktu (+30s)", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                 btnX, btnY + 4 * gap, btnW, btnH, hWnd, (HMENU)BTN_TICK, hInstance, nullptr);

    CreateWindow("BUTTON", "💾 Simpan Permainan (DB)", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                 btnX, btnY + 5 * gap, btnW, btnH, hWnd, (HMENU)BTN_SAVE_DB, hInstance, nullptr);

    CreateWindow("BUTTON", "📂 Muat Permainan (DB)", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                 btnX, btnY + 6 * gap, btnW, btnH, hWnd, (HMENU)BTN_LOAD_DB, hInstance, nullptr);

    CreateWindow("BUTTON", "🔊 Toggle Suara", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                 btnX, btnY + 7 * gap, btnW, btnH, hWnd, (HMENU)BTN_SOUND, hInstance, nullptr);
}

bool DotaGUI::initialize(int nCmdShow) {
    registerWindowClass();

    hWnd = CreateWindowEx(
        0,
        "Dota2CourierWindowClass",
        "DOTA 2 - Courier Delivery & Map Navigation (Queue & Graph Simulation)",
        WS_OVERLAPPEDWINDOW & ~(WS_THICKFRAME | WS_MAXIMIZEBOX),
        CW_USEDEFAULT, CW_USEDEFAULT, 1060, 740,
        nullptr, nullptr, hInstance, nullptr
    );

    if (!hWnd) return false;

    createControls();
    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    sound.playBattleHorn();
    return true;
}

int DotaGUI::runMessageLoop() {
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}

void DotaGUI::drawTopBar(HDC hdc) {
    RECT barRect = { 0, 0, 1060, 60 };
    HBRUSH bgBrush = CreateSolidBrush(RGB(18, 22, 28)); // Dark Dota slate
    FillRect(hdc, &barRect, bgBrush);
    DeleteObject(bgBrush);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(225, 185, 65)); // Dota 2 Gold

    HFONT titleFont = CreateFont(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                 DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    HFONT oldFont = (HFONT)SelectObject(hdc, titleFont);

    TextOut(hdc, 20, 15, "DOTA 2 : COURIER DELIVERY SYSTEM", 32);

    HFONT statsFont = CreateFont(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                 DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    SelectObject(hdc, statsFont);

    int mins = engine.matchTimeSec / 60;
    int secs = engine.matchTimeSec % 60;
    std::stringstream ss;
    ss << "Waktu: " << std::setfill('0') << std::setw(2) << mins << ":" 
       << std::setfill('0') << std::setw(2) << secs
       << "  |  Total Antar: " << engine.totalDeliveries << " item"
       << "  |  Speed Kurir: " << engine.courier.speed
       << "  |  Status: " << (engine.courier.state == COURIER_IDLE_AT_BASE ? "Idle di Base" : "Sedang Terbang");

    SetTextColor(hdc, RGB(220, 230, 240));
    std::string statsStr = ss.str();
    TextOut(hdc, 420, 20, statsStr.c_str(), statsStr.length());

    SelectObject(hdc, oldFont);
    DeleteObject(titleFont);
    DeleteObject(statsFont);
}

void DotaGUI::drawMinimapGraph(HDC hdc) {
    // 1. Gambar Area Minimap (Latar Belakang Map DOTA 2)
    RECT mapRect = { 20, 75, 820, 520 };
    HBRUSH mapBg = CreateSolidBrush(RGB(28, 32, 40));
    FillRect(hdc, &mapRect, mapBg);
    DeleteObject(mapBg);

    // River Line (Sungai Diagonal)
    HPEN riverPen = CreatePen(PS_SOLID, 8, RGB(45, 85, 125));
    HPEN oldPen = (HPEN)SelectObject(hdc, riverPen);
    MoveToEx(hdc, 180, 80, nullptr);
    LineTo(hdc, 780, 480);
    SelectObject(hdc, oldPen);
    DeleteObject(riverPen);

    // 2. Gambar Jalur Terbang Kurir (Edges Graph)
    HPEN flightPen = CreatePen(PS_DASH, 2, RGB(180, 160, 90));
    SelectObject(hdc, flightPen);

    MapVertexNode* vCurr = engine.mapGraph.headVertex;
    while (vCurr != nullptr) {
        MapEdgeNode* eCurr = vCurr->edgeHead;
        while (eCurr != nullptr) {
            MapVertexNode* vTarget = findVertex(engine.mapGraph, eCurr->targetNodeId);
            if (vTarget != nullptr && vCurr->id < vTarget->id) {
                MoveToEx(hdc, vCurr->xPos, vCurr->yPos, nullptr);
                LineTo(hdc, vTarget->xPos, vTarget->yPos);
            }
            eCurr = eCurr->next;
        }
        vCurr = vCurr->nextVertex;
    }
    SelectObject(hdc, oldPen);
    DeleteObject(flightPen);

    // 3. Gambar Vertex (Titik Lokasi Map)
    HFONT nodeFont = CreateFont(13, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    HFONT heroFont = CreateFont(12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    HFONT oldF = (HFONT)SelectObject(hdc, nodeFont);

    vCurr = engine.mapGraph.headVertex;
    while (vCurr != nullptr) {
        int x = vCurr->xPos;
        int y = vCurr->yPos;

        COLORREF nodeColor = RGB(100, 110, 120);
        if (vCurr->zoneType == "Base") nodeColor = RGB(0, 180, 80);        // Radiant Green
        else if (vCurr->zoneType == "Tower") nodeColor = RGB(218, 165, 32); // Gold Tower
        else if (vCurr->zoneType == "River") nodeColor = RGB(50, 130, 200); // Blue
        else if (vCurr->zoneType == "SecretShop") nodeColor = RGB(160, 80, 200); // Purple

        HBRUSH nBrush = CreateSolidBrush(nodeColor);
        HPEN nPen = CreatePen(PS_SOLID, 2, RGB(240, 240, 240));
        SelectObject(hdc, nBrush);
        SelectObject(hdc, nPen);

        Ellipse(hdc, x - 12, y - 12, x + 12, y + 12);
        DeleteObject(nPen);
        DeleteObject(nBrush);

        // Label Nama Titik
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(220, 220, 230));
        SelectObject(hdc, nodeFont);
        TextOut(hdc, x - 30, y + 14, vCurr->name.c_str(), vCurr->name.length());

        // Cek apakah ada Hero di titik ini
        SelectObject(hdc, heroFont);
        for (int i = 0; i < 5; i++) {
            if (engine.heroes[i].locationNodeId == vCurr->id) {
                SetTextColor(hdc, RGB(100, 220, 255)); // Hero Cyan Badge
                std::string hLabel = "[" + engine.heroes[i].name + "]";
                TextOut(hdc, x - 35, y - 28, hLabel.c_str(), hLabel.length());
            }
        }

        // Cek apakah Kurir sedang di titik ini
        if (engine.courier.currentNodeId == vCurr->id) {
            HPEN courierPen = CreatePen(PS_SOLID, 3, RGB(255, 50, 50));
            HBRUSH hollow = (HBRUSH)GetStockObject(HOLLOW_BRUSH);
            SelectObject(hdc, courierPen);
            SelectObject(hdc, hollow);
            Ellipse(hdc, x - 22, y - 22, x + 22, y + 22);

            SetTextColor(hdc, RGB(255, 215, 0)); // Gold Courier Badge
            std::string cBadge = "★ KURIR";
            TextOut(hdc, x - 25, y - 44, cBadge.c_str(), cBadge.length());
            DeleteObject(courierPen);
        }

        vCurr = vCurr->nextVertex;
    }

    SelectObject(hdc, oldF);
    DeleteObject(nodeFont);
    DeleteObject(heroFont);
}

void DotaGUI::drawQueuePanel(HDC hdc) {
    // 1. Panel Antrean Pengiriman Kurir (Kanan Bawah)
    RECT qRect = { 830, 400, 1030, 520 };
    HBRUSH bg = CreateSolidBrush(RGB(24, 28, 36));
    FrameRect(hdc, &qRect, bg);
    DeleteObject(bg);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(225, 185, 65));

    HFONT qTitleFont = CreateFont(15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    HFONT oldF = (HFONT)SelectObject(hdc, qTitleFont);

    int qCount = getCourierQueueCount(engine.deliveryQueue);
    std::stringstream ssQ;
    ssQ << "Antrean Kurir (" << qCount << " item):";
    std::string qHeader = ssQ.str();
    TextOut(hdc, 835, 405, qHeader.c_str(), qHeader.length());

    HFONT itemFont = CreateFont(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    SelectObject(hdc, itemFont);

    DeliveryQueueNode* curr = engine.deliveryQueue.front;
    int curY = 430;
    int displayCount = 0;
    while (curr != nullptr && displayCount < 4) {
        std::stringstream ssItem;
        ssItem << "#" << curr->data.orderId << " " << curr->data.heroName.substr(0, 10) 
               << " - " << curr->data.itemName;
        if (curr->data.isPriority) ssItem << " [URGENT]";

        SetTextColor(hdc, curr->data.isPriority ? RGB(255, 90, 90) : RGB(200, 210, 220));
        std::string itemStr = ssItem.str();
        TextOut(hdc, 835, curY, itemStr.c_str(), itemStr.length());
        curY += 20;
        displayCount++;
        curr = curr->next;
    }

    if (qCount == 0) {
        SetTextColor(hdc, RGB(120, 130, 140));
        TextOut(hdc, 835, curY, "(Antrean Kosong)", 16);
    }

    // 2. Panel Event Log / Status Pengiriman (Bawah)
    RECT logRect = { 20, 535, 1030, 680 };
    HBRUSH logBg = CreateSolidBrush(RGB(14, 16, 20));
    FillRect(hdc, &logRect, logBg);
    DeleteObject(logBg);

    SetTextColor(hdc, RGB(225, 185, 65)); // Gold terminal text
    HFONT logFont = CreateFont(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                               DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                               DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Consolas");
    SelectObject(hdc, logFont);

    RECT textDrawRect = { 30, 545, 1020, 670 };
    DrawText(hdc, latestLog.c_str(), latestLog.length(), &textDrawRect, DT_LEFT | DT_WORDBREAK);

    SelectObject(hdc, oldF);
    DeleteObject(qTitleFont);
    DeleteObject(itemFont);
    DeleteObject(logFont);
}

LRESULT DotaGUI::handleMessage(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        drawTopBar(hdc);
        drawMinimapGraph(hdc);
        drawQueuePanel(hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_COMMAND: {
        int wmId = LOWORD(wParam);
        sound.playClick();

        switch (wmId) {
        case BTN_BUY_ITEM:
            onBuyItemClicked();
            break;
        case BTN_DISPATCH:
            onDispatchCourierClicked();
            break;
        case BTN_SPEED_BURST:
            onSpeedBurstClicked();
            break;
        case BTN_RETURN_BASE:
            onReturnBaseClicked();
            break;
        case BTN_TICK:
            onTickClicked();
            break;
        case BTN_SAVE_DB:
            onSaveClicked();
            break;
        case BTN_LOAD_DB:
            onLoadClicked();
            break;
        case BTN_SOUND:
            onToggleSoundClicked();
            break;
        }
        InvalidateRect(hwnd, nullptr, TRUE);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

void DotaGUI::onBuyItemClicked() {
    static const struct ItemCatalog {
        const char* name;
        int cost;
        bool isPriority;
    } catalog[] = {
        { "Bottle", 675, true },
        { "Healing Salve", 100, true },
        { "Power Treads", 1400, false },
        { "Black King Bar", 4050, false },
        { "Blink Dagger", 2250, false },
        { "Observer Ward", 0, true }
    };

    // Hero 1 (SF / Mid) atau Hero 2 (Anti-Mage / Carry) berbelanja secara berkala
    int heroIdx = rand() % 5;
    int itemIdx = rand() % 6;

    std::string msg;
    int targetNodeId = engine.heroes[heroIdx].locationNodeId;
    bool ok = engine.beliItemDanPesanKurir(engine.heroes[heroIdx].id, catalog[itemIdx].name, 
                                          catalog[itemIdx].cost, catalog[itemIdx].isPriority, targetNodeId, msg);
    latestLog = msg;
    if (ok) {
        sound.playGoldPurchase();
    } else {
        sound.playWarning();
    }
}

void DotaGUI::onDispatchCourierClicked() {
    std::string msg;
    int path[50], pathLen = 0, totalDist = 0, visited[50], visitedLen = 0;
    bool ok = engine.prosesPengirimanKurir(msg, path, pathLen, totalDist, visited, visitedLen);
    latestLog = msg;
    if (ok) {
        sound.playCourierDelivery();
    } else {
        sound.playWarning();
    }
}

void DotaGUI::onSpeedBurstClicked() {
    engine.courier.speed = (engine.courier.speed == 380) ? 520 : 380;
    latestLog = (engine.courier.speed > 380)
        ? "Speed Burst aktif! Kecepatan kurir meningkat menjadi 520 m/s."
        : "Kecepatan kurir kembali normal (380 m/s).";
    sound.playSpeedBurst();
}

void DotaGUI::onReturnBaseClicked() {
    std::string msg;
    int path[50], pathLen = 0;
    engine.kembalikanKurirKeBase(msg, path, pathLen);
    latestLog = msg;
    sound.playClick();
}

void DotaGUI::onTickClicked() {
    engine.tickSecond();
    std::stringstream ss;
    int mins = engine.matchTimeSec / 60;
    int secs = engine.matchTimeSec % 60;
    ss << "=== WAKTU PERTANDINGAN MAJU: " << std::setfill('0') << std::setw(2) << mins 
       << ":" << std::setfill('0') << std::setw(2) << secs << " ===\n"
       << "Semua hero memperoleh +50 passive gold.";
    latestLog = ss.str();
}

void DotaGUI::onSaveClicked() {
    bool ok = db.saveMatchState(engine);
    if (ok) {
        latestLog = "[Database] Pertandingan dan antrean kurir berhasil disimpan ke 'dota_save.db'!";
        sound.playGoldPurchase();
    } else {
        latestLog = "[Database Error] Gagal menyimpan ke SQLite!";
    }
}

void DotaGUI::onLoadClicked() {
    bool ok = db.loadMatchState(engine);
    if (ok) {
        latestLog = "[Database] Status pertandingan dan antrean kurir berhasil dimuat dari SQLite!";
        sound.playBattleHorn();
    } else {
        latestLog = "[Database] Tidak ada data simpanan pertandingan yang valid.";
    }
}
  
void DotaGUI::onToggleSoundClicked() {
    sound.toggleSound();
    if (sound.isEnabled()) {
        latestLog = "[Audio] Suara diaktifkan.";
        sound.playBattleHorn();
    } else {
        latestLog = "[Audio] Suara dimatikan (Mute).";
    }
}