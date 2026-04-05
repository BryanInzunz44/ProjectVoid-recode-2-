#pragma once
#include "../../ModuleBase/Module.h"

// ��������������� ���������� ������� �������, ������� ������������
class Fly;
class NoClip;
class Jetpack;

class ReverseStep : public Module {
private:
    bool isActive;

public:
    ReverseStep();

    // �����, ������� ���������� ������ ���
    virtual void onNormalTick(LocalPlayer* localPlayer) override;

    // ���������� ������ ���� � ���� ������
    virtual std::string getModeText() override;
};