#pragma once
#include "../../ModuleBase/Module.h"

class Spinner : public Module {
private:
    float spinSpeed = 10.f;
    float cur = 0.f;
    bool server = false;

public:
    Spinner();
    void onEnable() override;
    void onDisable() override;
    void onUpdateRotation(LocalPlayer* player) override;
    void onSendPacket(Packet* packet, bool& cancel) override;
};