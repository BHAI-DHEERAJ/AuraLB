#include "Reach.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <SDK/Minecraft/World/HitResult.hpp>
#include <SDK/Minecraft/World/Level.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>

//
// Bedrock traces the hit result on the client and sends the block/actor that was
// hit to the server, so extending the client trace is enough for the hit to
// register on servers that trust the client (which most do outside of
// anticheat-heavy gamemodes). The trace is rebuilt every tick from the camera
// position along the view direction.
//
void Reach::onEnable()
{
    mApplied = false;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Reach::onBaseTick>(this);
}

void Reach::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Reach::onBaseTick>(this);
    mApplied = false;
}

void Reach::apply(bool entityOnly)
{
    auto* ci = ClientInstance::get();
    if (!ci) return;
    auto* player = ci->getLocalPlayer();
    auto* level = player ? player->getLevel() : nullptr;
    auto* blockSource = ci->getBlockSource();
    if (!player || !level || !blockSource) return;

    auto* rotation = player->getActorRotationComponent();
    if (!rotation) return;

    glm::vec3 eye = *player->getPos() + glm::vec3(0.f, 1.62f, 0.f);

    const float pitch = glm::radians(rotation->mPitch);
    const float yaw = glm::radians(rotation->mYaw);
    const glm::vec3 dir(std::cos(pitch) * std::cos(yaw), std::sin(pitch), std::cos(pitch) * std::sin(yaw));

    const float range = entityOnly ? mEntityRange.mValue : std::max(mBlockRange.mValue, mEntityRange.mValue);
    const glm::vec3 end = eye + dir * range;

    HitResult result = blockSource->clip(eye, end, false, ShapeType::Collision, 0, false, false, player, false);
    if (auto* levelHit = level->getHitResult()) *levelHit = result;
}

void Reach::onBaseTick(BaseTickEvent& event)
{
    if (!event.mActor) return;
    apply(mOnlyWhileAttacking.mValue);
    mApplied = true;
}
