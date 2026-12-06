#include <imgui_internal.h>
#include "FakeLag.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/PacketOutEvent.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Network/LoopbackPacketSender.hpp>
#include <SDK/Minecraft/Network/MinecraftPackets.hpp>
#include <SDK/Minecraft/Network/PacketID.hpp>
#include <Utils/FontHelper.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>

void FakeLag::onEnable()
{
    mHeld.clear();
    gFeatureManager->mDispatcher->listen<PacketOutEvent, &FakeLag::onPacketOut>(this);
    gFeatureManager->mDispatcher->listen<RenderEvent, &FakeLag::onRender>(this);
}

void FakeLag::onDisable()
{
    gFeatureManager->mDispatcher->deafen<PacketOutEvent, &FakeLag::onPacketOut>(this);
    gFeatureManager->mDispatcher->deafen<RenderEvent, &FakeLag::onRender>(this);
    flush();
}

void FakeLag::flush()
{
    auto* ci = ClientInstance::get();
    auto* sender = ci ? ci->getPacketSender() : nullptr;
    if (!sender || mHeld.empty()) return;

    mFlushing = true;
    for (auto& held : mHeld)
    {
        auto packet = MinecraftPackets::createPacket<PlayerAuthInputPacket>();
        if (!packet) continue;
        *packet = held.mPacket;
        packet->mClientTick = held.mPacket.mClientTick;
        sender->sendToServer(packet.get());
    }
    mHeld.clear();
    mFlushing = false;
}

void FakeLag::onPacketOut(PacketOutEvent& event)
{
    if (mFlushing || !event.mPacket) return;
    if (event.mPacket->getId() != PacketID::PlayerAuthInput) return;

    auto* packet = event.getPacket<PlayerAuthInputPacket>();
    if (!packet) return;

    mHeld.push_back({});
    mHeld.back().mPacket = *packet;
    mHeld.back().mSentTime = NOW;

    // drop the packet from this frame, it is replayed later
    event.mCancelled = true;

    // release everything that has been held for long enough
    if (NOW - mHeld.front().mSentTime >= static_cast<uint64_t>(mDelay.mValue)) flush();
}

void FakeLag::onRender(RenderEvent& event)
{
    if (!mShowTimer.mValue || mHeld.empty()) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImFont* font = ImGui::GetFont();
    if (!dl || !font) return;
    ImGui::SetCurrentFont(font);

    const uint64_t age = NOW - mHeld.front().mSentTime;
    const std::string text = "lagging " + std::to_string(age) + "ms";
    dl->AddText(font, 13.f, ImVec2(10.f, ImGui::GetIO().DisplaySize.y - 40.f), ColorUtils::getThemedColor(0),
                text.c_str());
}
