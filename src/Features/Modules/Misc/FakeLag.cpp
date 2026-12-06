#include "FakeLag.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/PacketOutEvent.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Network/PacketID.hpp>
#include <SDK/Minecraft/Network/Packets/PlayerAuthInputPacket.hpp>
#include <Utils/FontHelper.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>

void FakeLag::onEnable()
{
    mHolding = false;
    mBurstStart = 0;
    gFeatureManager->mDispatcher->listen<PacketOutEvent, &FakeLag::onPacketOut>(this);
    gFeatureManager->mDispatcher->listen<RenderEvent, &FakeLag::onRender>(this);
}

void FakeLag::onDisable()
{
    gFeatureManager->mDispatcher->deafen<PacketOutEvent, &FakeLag::onPacketOut>(this);
    gFeatureManager->mDispatcher->deafen<RenderEvent, &FakeLag::onRender>(this);
    mHolding = false;
}

void FakeLag::onPacketOut(PacketOutEvent& event)
{
    if (!event.mPacket || event.mPacket->getId() != PacketID::PlayerAuthInput) return;

    // alternate between dropping packets for `delay` milliseconds and letting
    // one through, which produces the classic "teleport behind you" lag.
    if (!mHolding)
    {
        mHolding = true;
        mBurstStart = NOW;
        event.mCancelled = true;
        return;
    }

    if (NOW - mBurstStart < static_cast<uint64_t>(mDelay.mValue))
    {
        event.mCancelled = true;
        return;
    }

    mHolding = false;
}

void FakeLag::onRender(RenderEvent& event)
{
    if (!mShowTimer.mValue || !mHolding) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImFont* font = ImGui::GetFont();
    if (!dl || !font) return;
    ImGui::SetCurrentFont(font);

    const std::string text = "lag burst " + std::to_string(NOW - mBurstStart) + "ms";
    dl->AddText(font, 13.f, ImVec2(10.f, ImGui::GetIO().DisplaySize.y - 40.f), ColorUtils::getThemedColor(0),
                text.c_str());
}
