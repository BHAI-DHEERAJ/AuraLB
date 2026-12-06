#include "Aimbot.hpp"

#include <algorithm>
#include <cmath>

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Modules/Player/AntiBot.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Inventory/Item.hpp>
#include <SDK/Minecraft/Inventory/ItemStack.hpp>
#include <SDK/Minecraft/Inventory/PlayerInventory.hpp>
#include <SDK/Minecraft/Inventory/SimpleContainer.hpp>
#include <Utils/GameUtils/ActorUtils.hpp>
#include <Utils/Keyboard.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>

//
// Horion's aimbot is a post render step that sorts the valid targets by distance
// and then applies a scaled turn delta to the view. The scaling is the part that
// makes it feel like an aimbot and not a snap:
//
//     appl /= (100 - horizontalSpeed)      (and the same for the pitch)
//     if |appl| >= 1, appl /= |appl|
//
// "Aim Lock" skips that division, which is Horion's aimlock. With "vertical" off
// the pitch delta is zeroed.
//
void Aimbot::onEnable()
{
    mTarget = nullptr;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Aimbot::onBaseTick>(this);
}

void Aimbot::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Aimbot::onBaseTick>(this);
    mTarget = nullptr;
}

void Aimbot::onBaseTick(BaseTickEvent& event)
{
    auto* self = event.mActor;
    if (!self) return;

    auto* rotation = self->getActorRotationComponent();
    if (!rotation) return;

    // Horion only aims while the hud has the input
    if (auto* ci = ClientInstance::get())
    {
        if (ci->getScreenName() != "hud_screen") return;
    }

    // sort the valid targets by distance and take the closest
    mTarget = nullptr;
    float bestDistance = mRange.mValue;
    for (auto* actor : ActorUtils::getActorList(true, true))
    {
        if (!actor || actor == self) continue;
        if (AntiBot::isBot(actor)) continue;
        if (actor->getHealth() <= 0.f) continue;

        const float distance = actor->distanceTo(self);
        if (distance < bestDistance)
        {
            bestDistance = distance;
            mTarget = actor;
        }
    }

    if (!mTarget) return;

    if (mSwordsOnly.mValue)
    {
        auto* supplies = self->getSupplies();
        auto* inventory = supplies ? supplies->getContainer() : nullptr;
        auto* held = inventory ? inventory->getItem(supplies->mSelectedSlot) : nullptr;
        if (!held || !held->getItem()) return;
        const std::string& name = held->getItem()->mName;
        if (name.find("sword") == std::string::npos && name.find("axe") == std::string::npos) return;
    }

    if (mRequireClick.mValue && !Keyboard::mPressedKeys[VK_LBUTTON]) return;

    // the angle from the eye to the target, as a delta from the current view
    glm::vec3 eye = *self->getPos();
    eye.y += 1.62f;
    const glm::vec3 targetPos = *mTarget->getPos();

    const glm::vec3 delta = targetPos - eye;
    const float distance = std::sqrt(delta.x * delta.x + delta.z * delta.z);

    float yaw = std::atan2(delta.z, delta.x) * (180.f / 3.14159265f) - 90.f;
    float pitch = -std::atan2(delta.y, distance) * (180.f / 3.14159265f);

    float dy = yaw - rotation->mYaw;
    while (dy > 180.f) dy -= 360.f;
    while (dy < -180.f) dy += 360.f;
    float dp = pitch - rotation->mPitch;

    // Horion negates the pitch delta before applying it
    dp = -dp;

    if (std::fabs(dp) > mVerticalRange.mValue || std::fabs(dy) > mHorizontalRange.mValue) return;

    if (!mAimLock.mValue)
    {
        dy /= std::max(1.f, 100.f - mHorizontalSpeed.mValue);
        dp /= std::max(1.f, 100.f - mVerticalSpeed.mValue);
        if (std::fabs(dy) >= 1.f) dy /= std::fabs(dy);
        if (std::fabs(dp) >= 1.f) dp /= std::fabs(dp);
    }

    if (!mVertical.mValue) dp = 0.f;

    rotation->mYaw += dy;
    rotation->mPitch -= dp;
}
