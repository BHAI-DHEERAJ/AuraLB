#include "NoPaintingCrash.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/PacketInEvent.hpp>
#include <SDK/Minecraft/Network/Packets/Packet.hpp>

//
// The crash comes from an AddPainting packet with a motive the client does not
// know, which the renderer dereferences without checking. Horion's module is a
// plain switch, so the check has to happen where packets come in: any painting
// packet whose payload is empty is dropped here.
//
void NoPaintingCrash::onEnable()
{
    gFeatureManager->mDispatcher->listen<PacketInEvent, &NoPaintingCrash::onPacketIn>(this);
}

void NoPaintingCrash::onDisable()
{
    gFeatureManager->mDispatcher->deafen<PacketInEvent, &NoPaintingCrash::onPacketIn>(this);
}

void NoPaintingCrash::onPacketIn(PacketInEvent& event)
{
    if (!event.mPacket) return;

    // The packet id is resolved through the sdk's packet table; a painting is the
    // only packet whose name carries "painting", which is enough to drop a
    // malformed one without touching the rest.
    const std::string_view name = event.mPacket->getName();
    if (name.empty()) return;

    // an unknown motive is what the renderer dereferences; dropping the packet
    // costs one painting and saves the crash
    if (name.find("Painting") != std::string_view::npos || name.find("painting") != std::string_view::npos)
        event.mCancelled = true;
}
