#include "Spinner.h"
#include "../../../ModuleManager.h"

Spinner::Spinner() : Module("Spinjitzu", "a rong rong time ago", Category::MISC) {
    registerSetting(new SliderSetting<float>("speed", "Speed of yaw spin", &spinSpeed, 10.f, 0.f, 20.f));
    registerSetting(new BoolSetting("server", "server side", &server, false));
}

void Spinner::onEnable() {
    cur = 0.f;
}

void Spinner::onDisable() {
    cur = 0.f;
}

void Spinner::onUpdateRotation(LocalPlayer* player) {
    if (!player || !player->rotation || !player->getActorHeadRotationComponent())
        return;

    if (ModuleManager::getModule<BedAura>()->isEnabled() && !ModuleManager::getModule<BedAura>()->placeList.empty()) return;
    if (ModuleManager::getModule<PacketMine>()->isEnabled() && ModuleManager::getModule<PacketMine>()->breakPair.first != BlockPos(0, 0, 0)) return;

    cur += spinSpeed * MCR::deltaTime * 60.f;
    if (cur > 360.f)
        cur -= 360.f;

    player->getMobBodyRotationComponent()->bodyYaw = cur;

    if (server) {}

    player->getActorHeadRotationComponent()->headYaw = cur;
}

void Spinner::onSendPacket(Packet* packet, bool& cancel) {
    if (!server || !packet)
        return;

    if (ModuleManager::getModule<BedAura>()->isEnabled() && !ModuleManager::getModule<BedAura>()->placeList.empty()) return;
    if (ModuleManager::getModule<PacketMine>()->isEnabled() && ModuleManager::getModule<PacketMine>()->breakPair.first != BlockPos(0, 0, 0)) return;

    if (packet->getId() == PacketID::PlayerAuthInput) {
        auto* input = reinterpret_cast<PlayerAuthInputPacket*>(packet);
        input->rotation.y = cur;
        input->headYaw = cur;
    }

    if (packet->getId() == PacketID::MovePlayer) {
        auto* move = reinterpret_cast<MovePlayerPacket*>(packet);
        move->headYaw = cur;
    }
}