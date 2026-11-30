#ifndef DOTA_SOUND_H
#define DOTA_SOUND_H

class DotaSoundSystem {
private:
    bool soundEnabled;

public:
    DotaSoundSystem();
    ~DotaSoundSystem();

    void toggleSound();
    bool isEnabled() const;

    void playBattleHorn();      
    void playGoldPurchase();     
    void playCourierDelivery();   // Suara item tiba di hero
    void playSpeedBurst();       // Suara boost kurir
    void playWarning();          // Suara alert/warning
    void playClick();            // Klik menu
};

#endif // DOTA_SOUND_H
