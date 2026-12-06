#include "Crasher.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/PacketOutEvent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Network/Packets/MovePlayerPacket.hpp>
#include <SDK/Minecraft/Network/Packets/PlayerAuthInputPacket.hpp>

//
// Horion overwrites the position in the outgoing movement packets. The value it
// uses is (float)0xFFFFFFFF, which is NaN; that is what makes the server side
// choke. The same two packets are rewritten here, before the send, so the client
// never sends a position it believes in either.
//
void Crasher::onEnable()
{
    if (!ClientInstance::get() || !ClientInstance::get()->getLocalPlayer()) setEnabled(false);
    gFeatureManager->mDispatcher->listen<PacketOutEvent, &Crasher::onPacketOut>(this);
}

void Crasher::onDisable()
{
    gFeatureManager->mDispatcher->deafen<PacketOutEvent, &Crasher::onPacketOut>(this);
}

void Crasher::onPacketOut(PacketOutEvent& event)
{
    if (!event.mPacket) return;

    // (float)0xFFFFFFFF is NaN, which is exactly what Horion sends
    const float broken = static_cast<float>(0xFFFFFFFF);

    if (auto* input = event.getPacket<PlayerAuthInputPacket>())
    {
        if (input->mPos.x == broken) return; // already rewritten, do not spam
        input->mPos = glm::vec3(broken);
        return;
    }

    if (auto* move = event.getPacket<MovePlayerPacket>())
    {
        move->mPos = glm::vec3(broken);
    }
}
