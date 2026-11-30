#include "Sound.h"
#include <windows.h>
#include <thread>

DotaSoundSystem::DotaSoundSystem() : soundEnabled(true) {}
DotaSoundSystem::~DotaSoundSystem() {}

void DotaSoundSystem::toggleSound() {
    soundEnabled = !soundEnabled;
}

bool DotaSoundSystem::isEnabled() const {
    return soundEnabled;
}

void DotaSoundSystem::playBattleHorn() {
    if (!soundEnabled) return;
    std::thread([]() {
        // Nada fanfar horn Dota 2: C4 -> E4 -> G4 -> C5
        Beep(261, 200);
        Beep(329, 200);
        Beep(392, 250);
        Beep(523, 500);
    }).detach();
}

void DotaSoundSystem::playGoldPurchase() {
    if (!soundEnabled) return;
    std::thread([]() {
        Beep(1200, 60);
        Beep(1600, 100);
    }).detach();
}

void DotaSoundSystem::playCourierDelivery() {
    if (!soundEnabled) return;
    std::thread([]() {
        Beep(659, 100); // E5
        Beep(880, 150); // A5
        Beep(1318, 250);// E6
    }).detach();
}

void DotaSoundSystem::playSpeedBurst() {
    if (!soundEnabled) return;
    std::thread([]() {
        for (int freq = 600; freq <= 1400; freq += 150) {
            Beep(freq, 25);
        }
    }).detach();
}

void DotaSoundSystem::playWarning() {
    if (!soundEnabled) return;
    std::thread([]() {
        Beep(350, 150);
        Beep(250, 200);
    }).detach();
}

void DotaSoundSystem::playClick() {
    if (!soundEnabled) return;
    std::thread([]() {
        Beep(1400, 20);
    }).detach();
}
