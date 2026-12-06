#include "BowAimbot.hpp"

#include <cmath>

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/PacketOutEvent.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <Features/Modules/Player/AntiBot.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <SDK/Minecraft/Inventory/Item.hpp>
#include <SDK/Minecraft/Inventory/ItemStack.hpp>
#include <SDK/Minecraft/Inventory/PlayerInventory.hpp>
#include <SDK/Minecraft/Inventory/SimpleContainer.hpp>
#include <SDK/Minecraft/Network/Packets/MovePlayerPacket.hpp>
#include <Utils/GameUtils/ActorUtils.hpp>
#include <Utils/Keyboard.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>
#include <Utils/MiscUtils/RenderUtils.hpp>

bool BowAimbot::isHoldingBow(Actor* self)
{
    auto* supplies = self ? self->getSupplies() : nullptr;
    auto* inventory = supplies ? supplies->getContainer() : nullptr;
    if (!inventory) return false;

    auto* held = inventory->getItem(supplies->mSelectedSlot);
    if (!held || !held->getItem()) return false;

    return held->getItem()->mName.find("bow") != std::string::npos;
}

void BowAimbot::onEnable()
{
    mTarget = nullptr;
    mHasAngle = false;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &BowAimbot::onBaseTick>(this);
    gFeatureManager->mDispatcher->listen<PacketOutEvent, &BowAimbot::onPacketOut>(this);
    gFeatureManager->mDispatcher->listen<RenderEvent, &BowAimbot::onRender>(this);
}

void BowAimbot::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &BowAimbot::onBaseTick>(this);
    gFeatureManager->mDispatcher->deafen<PacketOutEvent, &BowAimbot::onPacketOut>(this);
    gFeatureManager->mDispatcher->deafen<RenderEvent, &BowAimbot::onRender>(this);
    mTarget = nullptr;
    mHasAngle = false;
}

Actor* BowAimbot::findTarget(Actor* self)
{
    Actor* best = nullptr;
    float bestDistance = 130.f;

    for (auto* actor : ActorUtils::getActorList(true, true))
    {
        if (!actor || actor == self) continue;
        if (AntiBot::isBot(actor)) continue;
        if (actor->getHealth() <= 0.f) continue;

        const float distance = actor->distanceTo(self);
        if (distance < bestDistance)
        {
            bestDistance = distance;
            best = actor;
        }
    }

    return best;
}

void BowAimbot::onBaseTick(BaseTickEvent& event)
{
    auto* self = event.mActor;
    if (!self) return;

    mTarget = nullptr;

    if (!isHoldingBow(self)) return;
    // Horion aims only while the bow is drawn
    if (!Keyboard::mPressedKeys[VK_RBUTTON] || !Keyboard::isUsingMoveKeys()) return;

    mTarget = findTarget(self);
    if (!mTarget) return;

    auto* rotation = self->getActorRotationComponent();
    auto* targetState = mTarget->getStateVectorComponent();
    if (!rotation || !targetState) return;

    glm::vec3 origin = *self->getPos();
    origin.y += 1.62f; // eye height

    glm::vec3 pos = targetState->mPos;
    pos.y += 0.9f; // aim at the chest

    if (mPredict.mValue)
    {
        const float distance = glm::distance(origin, pos);
        glm::vec3 velocity = targetState->mVelocity;
        velocity.x *= distance / 2.f;
        velocity.z *= distance / 2.f;
        pos += velocity;
    }

    const glm::vec3 delta = pos - origin;
    const float yaw = std::atan2(delta.z, delta.x) * (180.f / 3.14159265f) - 90.f;
    const float length = std::sqrt(delta.x * delta.x + delta.z * delta.z);

    // Horion's gravity solve: 1 - g * (g * len^2 + 2 * y), g = 0.002
    constexpr float g = 0.002f;
    const float tmp = 1.f - g * (g * (length * length) + 2.f * delta.y);
    if (tmp < 0.f) return;

    const float pitch = -std::atan((1.f - std::sqrt(tmp)) / (g * length)) * (180.f / 3.14159265f);
    mSilentAngle = glm::vec2(pitch, yaw);
    mHasAngle = true;

    if (mSilent.mValue) return;

    // non-silent aim eases the real view towards the angle
    if (pitch < 89.f && pitch > -89.f)
    {
        const float step = 1.f / std::max(1.f, mSmoothing.mValue);
        rotation->mPitch += (pitch - rotation->mPitch) * step;
        rotation->mYaw += (yaw - rotation->mYaw) * step;
    }
}

void BowAimbot::onPacketOut(PacketOutEvent& event)
{
    if (!mSilent.mValue || !mHasAngle || !mTarget) return;

    if (auto* move = event.getPacket<MovePlayerPacket>())
    {
        move->mRot = mSilentAngle;
        move->mYHeadRot = mSilentAngle.y;
    }
}

void BowAimbot::onRender(RenderEvent& event)
{
    if (!mVisualize.mValue || !mTarget) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    if (!dl) return;

    auto* state = mTarget->getStateVectorComponent();
    if (!state) return;

    const glm::vec3 from = state->mPos + glm::vec3(-0.5f, 0.f, -0.5f);
    const glm::vec3 to = state->mPos + glm::vec3(0.5f, 1.8f, 0.5f);

    ImVec2 corners[8]{};
    const glm::vec3 points[8] = {{from.x, from.y, from.z}, {to.x, from.y, from.z}, {to.x, from.y, to.z},
                                 {from.x, from.y, to.z}, {from.x, to.y, from.z}, {to.x, to.y, from.z},
                                 {to.x, to.y, to.z}, {from.x, to.y, to.z}};

    bool visible = false;
    for (int i = 0; i < 8; ++i) visible |= RenderUtils::worldToScreen(points[i], corners[i]);
    if (!visible) return;

    static const int edges[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6},
                                     {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
    for (const auto& edge : edges) dl->AddLine(corners[edge[0]], corners[edge[1]], IM_COL32(255, 160, 60, 255), 1.4f);
}
