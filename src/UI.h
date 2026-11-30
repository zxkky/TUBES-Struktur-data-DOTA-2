#ifndef DOTA_UI_H
#define DOTA_UI_H

#include <windows.h>
#include <string>
#include "DotaEngine.h"
#include "Database.h"
#include "Sound.h"

class DotaGUI {
private:
    HINSTANCE hInstance;
    HWND hWnd;
    DotaEngine engine;
    DotaDatabase db;
    DotaSoundSystem sound;
    std::string latestLog;
    int selectedHeroId;

    void registerWindowClass();
    void createControls();
    void drawTopBar(HDC hdc);
    void drawMinimapGraph(HDC hdc);
    void drawQueuePanel(HDC hdc);

public:
    DotaGUI(HINSTANCE hInst);
    ~DotaGUI();

    bool initialize(int nCmdShow);
    int runMessageLoop();
    LRESULT handleMessage(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

    // Aksi Tombol
    void onBuyItemClicked();
    void onDispatchCourierClicked();
    void onSpeedBurstClicked();
    void onReturnBaseClicked();
    void onTickClicked();
    void onSaveClicked();
    void onLoadClicked();
    void onToggleSoundClicked();
};

#endif // DOTA_UI_H
