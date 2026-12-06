#include "AutoRespawn.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/MinecraftSim.hpp>
#include <SDK/Minecraft/GameSession.hpp>
#include <SDK/Minecraft/Network/LoopbackPacketSender.hpp>
#include <SDK/Minecraft/Network/MinecraftPackets.hpp>
#include <SDK/Minecraft/Network/Packets/Packet.hpp>
#include <Utils/GameUtils/ChatUtils.hpp>

void AutoRespawn::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &AutoRespawn::onBaseTick>(this);
}

void AutoRespawn::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &AutoRespawn::onBaseTick>(this);
}

void AutoRespawn::onBaseTick(BaseTickEvent& event)
{
    auto* ci = ClientInstance::get();
    if (!ci) return;

    if (ci->getScreenName() != "death_screen") return;

    static uint64_t lastRequest = 0;
    if (NOW - lastRequest < 1500) return;
    lastRequest = NOW;

    // the respawn packet takes no arguments and is sent straight to the server
    auto* sender = ci->getPacketSender();
    if (!sender) return;

    auto packet = MinecraftPackets::createPacket(PacketID::Respawn);
    if (packet) sender->send(packet.get());

    if (mNotify.mValue) ChatUtils::displayClientMessage("§7Respawned");
}
