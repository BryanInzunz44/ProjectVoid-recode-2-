#include "Spammer.h"
#include "../../../../../../SDK/Game.h"
#include "../../../../../../SDK/MCTextFormat.h"
#include "../../../../../../SDK/Network/Packet/TextPacket.h"
#include "../../../../../Client.h"
#include <cstdlib>

ChatSpammer::ChatSpammer() : Module("Spammer", "Spams chat messages", Category::MISC) {
    // Register settings
    registerSetting(new SliderSetting<float>("Delay", "Delay between messages (seconds)", &delay, 5.0f, 0.5f, 60.0f));
    registerSetting(new BoolSetting("Random Order", "Send messages in random order", &randomOrder, false));
    registerSetting(new EnumSetting("Mode", "Type of messages to send", { "Normal", "Promotional", "Toxic", "Custom" }, &messageMode, 0));

    // Initialize message banks
    normalMessages = {
        "Hello everyone!",
        "Nice weather today!",
        "How's it going?",
        "GG everyone!",
        "Good game!"
    };

    promoMessages = {
        "Check out Void client!",
        "Void client best!",
        "Get Void today!",
        "This spam is brought to you by Void",
        "Void - the best utility mod!"
    };

    toxicMessages = {
    "Cope harder nn, your tears fuel my gaming chair's RGB lighting",
    "Stay mad, stay bad, and keep sucking at this game like your life depends on it",
    "L + ratio + you fell off + skill issue + mad cuz bad + touch grass",
    "Imagine being this terrible at the game while I style on you with one hand",
    "Your gameplay makes me physically ill - do the world a favor and uninstall",
    "I've seen bots with better movement and aim than your sorry ass",
    "You play like your monitor is off and your mouse is a potato",
    "Your existence in this lobby is an insult to gaming as a whole",
    "The only thing more disappointing than your K/D ratio is your life choices",
    "I'd call you trash but that would be an insult to garbage collectors everywhere",
    "Your skills are as nonexistent as your father's presence in your life",
    "You're the reason why some games need IQ tests before installing",
    "I'd explain why you suck but I don't have any crayons handy",
    "Your gameplay is like a horror movie - painful to watch but funny when it's over",
    "The only thing you're carrying is the weight of your own disappointment",
    "Even my grandma plays better and she thinks WASD is a radio station",
    "You're so bad you make the tutorial bots look like esports pros",
    "I'd roast you but my mom said I shouldn't bully the mentally challenged",
    "Your aim is so bad I thought you were trying to heal me",
    "The only thing you've hit today is rock bottom"
    };
}

void ChatSpammer::onNormalTick(LocalPlayer* actor) {
    elapsedTime += 0.05f;

    if (elapsedTime >= delay) {
        elapsedTime = 0.f;
        sendNextMessage();
    }
}

void ChatSpammer::sendNextMessage() {
    std::vector<std::string>* currentBank = &normalMessages;

    switch (messageMode) {
    case PROMOTIONAL: currentBank = &promoMessages; break;
    case TOXIC: currentBank = &toxicMessages; break;
    case CUSTOM: currentBank = &customMessages; break;
    }

    if (currentBank->empty()) return;

    if (randomOrder) {
        currentIndex = rand() % currentBank->size();
    }
    else {
        currentIndex = (currentIndex + 1) % currentBank->size();
    }

    PlayerUtil::SendTextMessage(currentBank->at(currentIndex));
}

void ChatSpammer::addCustomMessage(const std::string& msg) {
    customMessages.push_back(msg);
}

void ChatSpammer::clearCustomMessages() {
    customMessages.clear();
}