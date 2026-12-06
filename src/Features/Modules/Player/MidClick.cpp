#include "MidClick.hpp"

#include <algorithm>
#include <cctype>

#include <AuraLB.hpp>
#include <Features/Configs/PreferenceManager.hpp>
#include <SDK/Minecraft/Rendering/GuiData.hpp>
#include <Utils/GameUtils/ChatUtils.hpp>
#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Modules/Player/AntiBot.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/World/HitResult.hpp>
#include <SDK/Minecraft/World/Level.hpp>
#include <Utils/GameUtils/ActorUtils.hpp>
#include <Utils/Keyboard.hpp>

//
// Horion reads the entity from the pointer struct; the same thing is the hit
// result of the level, which is the entity under the crosshair.
//
void MidClick::onEnable()
{
    mWasDown = false;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &MidClick::onBaseTick>(this);
}

void MidClick::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &MidClick::onBaseTick>(this);
}

void MidClick::onBaseTick(BaseTickEvent& event)
{
    auto* ci = ClientInstance::get();
    auto* player = event.mActor;
    if (!ci || !player) return;

    const bool down = Keyboard::mPressedKeys[VK_MBUTTON];
    if (!down || mWasDown)
    {
        mWasDown = down;
        return;
    }
    mWasDown = true;

    auto* level = player->getLevel();
    HitResult* hit = level ? level->getHitResult() : nullptr;
    if (!hit || hit->mType != HitType::ENTITY) return;

    Actor* target = nullptr;
    for (auto* actor : ActorUtils::getActorList(true, false))
        if (actor && actor->mContext.mEntityId == hit->mEntity.id)
        {
            target = actor;
            break;
        }
    if (!target || target == player) return;

    std::string name = target->getNameTag();
    if (name.empty()) return;

    if (!AuraLB::Prefs) return;

    auto& friends = AuraLB::Prefs->mFriends;
    const auto it = std::find(friends.begin(), friends.end(), name);
    if (it == friends.end())
    {
        friends.push_back(name);
        // notice, exactly like Horion's chat message
        ChatUtils::displayClientMessage("\u00a7aAdded \u00a7f" + name + " \u00a7ato your friend list");
    }
    else
    {
        friends.erase(it);
        ChatUtils::displayClientMessage("\u00a7aRemoved \u00a7f" + name + " \u00a7afrom your friend list");
    }

    PreferenceManager::save(AuraLB::Prefs);
}
