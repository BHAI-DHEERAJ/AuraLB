#include "AutoClicker.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <Hook/Hooks/MiscHooks/MouseHook.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Inventory/Item.hpp>
#include <SDK/Minecraft/Inventory/ItemStack.hpp>
#include <SDK/Minecraft/Inventory/PlayerInventory.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>

void AutoClicker::onEnable()
{
    mLastTime = NOW;
    mNextCps = MathUtils::random(mCPSMin.mValue, mCPSMax.mValue);
    gFeatureManager->mDispatcher->listen<RenderEvent, &AutoClicker::onRender>(this);
}

void AutoClicker::onDisable()
{
    gFeatureManager->mDispatcher->deafen<RenderEvent, &AutoClicker::onRender>(this);
}

void AutoClicker::click(bool left, bool right)
{
    // MouseDevice::feed takes (actionButtonId, buttonData) where the button id
    // is 1 for the left and 2 for the right button, and buttonData is the
    // pressed state.
    if (left)
    {
        MouseHook::simulateMouseInput(1, 1);
        MouseHook::simulateMouseInput(1, 0);
    }
    if (right)
    {
        MouseHook::simulateMouseInput(2, 1);
        MouseHook::simulateMouseInput(2, 0);
    }
}

void AutoClicker::onRender(RenderEvent& event)
{
    auto* ci = ClientInstance::get();
    if (!ci) return;
    auto* player = ci->getLocalPlayer();
    if (!player) return;

    // only click while the hud is focused, not while a menu is open
    if (ci->getScreenName() != "hud_screen") return;

    if (mWeaponsOnly.mValue)
    {
        auto* supplies = player->getSupplies();
        if (!supplies) return;
        auto* item = supplies->getContainer() ? supplies->getContainer()->getItem(supplies->mSelectedSlot) : nullptr;
        if (!item || !item->getItem() || !item->getItem()->isSword()) return;
    }


    bool left = false, right = false;
    switch (mButton.mValue)
    {
    case Button::Left: left = true; break;
    case Button::Right: right = true; break;
    case Button::Both: left = true; right = true; break;
    }

    if (mHold.mValue)
    {
        if (mButton.mValue == Button::Left) left = left && ImGui::IsMouseDown(0);
        else if (mButton.mValue == Button::Right) right = right && ImGui::IsMouseDown(1);
        else
        {
            left = ImGui::IsMouseDown(0);
            right = ImGui::IsMouseDown(1);
        }
    }
    if (!left && !right) return;


    const uint64_t now = NOW;
    if (now - mLastClick < static_cast<uint64_t>(1000.f / std::max(1.f, mNextCps))) return;

    mLastClick = now;
    click(left, right);

    // re-roll the cps between the configured bounds
    mNextCps = MathUtils::random(mCPSMin.mValue, std::max(mCPSMin.mValue, mCPSMax.mValue));
}
