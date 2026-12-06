#include "InventoryMove.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <Utils/Keyboard.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>

namespace
{
    bool isContainerScreen(const std::string& screen)
    {
        return screen.find("inventory") != std::string::npos || screen.find("container") != std::string::npos ||
               screen.find("chest") != std::string::npos || screen.find("crafting") != std::string::npos ||
               screen.find("furnace") != std::string::npos || screen.find("shulker") != std::string::npos;
    }
}

void InventoryMove::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &InventoryMove::onBaseTick>(this);
}

void InventoryMove::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &InventoryMove::onBaseTick>(this);
}

void InventoryMove::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* ci = ClientInstance::get();
    if (!ci) return;

    const std::string screen = ci->getScreenName();
    if (screen.empty() || !isContainerScreen(screen)) return;
    if (mOnlyInventory.mValue && screen.find("chat") != std::string::npos) return;

    if (!Keyboard::isUsingMoveKeys()) return;

    auto* state = player->getStateVectorComponent();
    auto* rotation = player->getActorRotationComponent();
    if (!state || !rotation) return;

    // 0.2 is the vanilla walking speed per tick, the multiplier is applied on
    // top of it so the movement matches the on screen keys
    const glm::vec2 motion = MathUtils::getMotion(rotation->mYaw, 0.2f * mSpeed.mValue);
    state->mVelocity.x = motion.x;
    state->mVelocity.z = motion.y;
}
