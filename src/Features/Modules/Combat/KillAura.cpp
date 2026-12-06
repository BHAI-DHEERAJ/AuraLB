#include "KillAura.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/GameMode.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <Utils/GameUtils/ActorUtils.hpp>
#include <Utils/GameUtils/ChatUtils.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>
#include <Utils/MiscUtils/RenderUtils.hpp>

void KillAura::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &KillAura::onBaseTick>(this);
    gFeatureManager->mDispatcher->listen<RenderEvent, &KillAura::onRender>(this);
}

void KillAura::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &KillAura::onBaseTick>(this);
    gFeatureManager->mDispatcher->deafen<RenderEvent, &KillAura::onRender>(this);
    mTarget = nullptr;
    mLastTarget = nullptr;
}

Actor* KillAura::findTarget(Actor* localPlayer)
{
    if (!localPlayer) return nullptr;

    auto actors = ActorUtils::getActorList(mPlayersOnly.mValue, true);
    Actor* best = nullptr;
    float bestDistance = FLT_MAX;

    for (auto* actor : actors)
    {
        if (!actor || actor == localPlayer) continue;
        if (actor->getHealth() <= 0.f) continue;

        const float distance = actor->distanceTo(localPlayer);
        if (distance > mRange.mValue) continue;
        if (!mThroughWalls.mValue && !localPlayer->canSee(actor)) continue;

        // switch mode keeps attacking the newest target until it dies or leaves
        // range, single mode sticks to one target as well, multi mode always
        // picks the closest one.
        if (mMode.mValue == TargetMode::Multi)
        {
            if (distance < bestDistance)
            {
                bestDistance = distance;
                best = actor;
            }
        }
        else if (mTarget && mTarget != localPlayer && mTarget->getHealth() > 0.f &&
                 mTarget->distanceTo(localPlayer) <= mRange.mValue)
        {
            best = mTarget;
        }
        else if (distance < bestDistance)
        {
            bestDistance = distance;
            best = actor;
        }
    }

    return best;
}

void KillAura::attack(Actor* localPlayer, Actor* target)
{
    if (!localPlayer || !target) return;

    if (mSwing.mValue) localPlayer->swing(ActorSwingSource::Attack);

    if (auto* gameMode = localPlayer->getGameMode()) gameMode->attack(*target);
}

void KillAura::onBaseTick(BaseTickEvent& event)
{
    Actor* localPlayer = event.mActor;
    if (!localPlayer) return;

    mTarget = findTarget(localPlayer);

    if (mTarget && mTarget != mLastTarget && mNotify.mValue)
        ChatUtils::displayClientMessage("§7Target: §f" + mTarget->getRawName());

    mLastTarget = mTarget;
    if (!mTarget) return;

    if (mFaceTarget.mValue)
    {
        if (auto* rotation = localPlayer->getActorRotationComponent())
        {
            const glm::vec2 rots = MathUtils::getRots(*localPlayer->getPos(), mTarget->getAABB());
            rotation->mYaw = rots.y;
            rotation->mPitch = rots.x;
            rotation->mOldYaw = rots.y;
            rotation->mOldPitch = rots.x;
        }
    }

    const float aps = mAPS.mValue > 0.f ? mAPS.mValue : 10.f;
    const uint64_t delay = static_cast<uint64_t>(1000.f / aps);
    if (NOW - mLastAttack < delay) return;

    mLastAttack = NOW;
    attack(localPlayer, mTarget);
}

void KillAura::onRender(RenderEvent& event)
{
    if (!mVisuals.mValue || !mTarget) return;

    glm::vec3 targetPos = *mTarget->getPos();
    targetPos.y += 1.0f;

    ImVec2 screenPos{};
    if (!RenderUtils::worldToScreen(targetPos, screenPos)) return;

    auto* drawList = ImGui::GetBackgroundDrawList();
    const ImColor accent = ColorUtils::getThemedColor(0);
    drawList->AddCircle(ImVec2(screenPos.x, screenPos.y), 8.f, accent, 24, 1.6f);
    drawList->AddCircleFilled(ImVec2(screenPos.x, screenPos.y), 2.2f, accent, 12);
}
