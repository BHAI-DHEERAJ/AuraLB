#include "Zoom.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Rendering/LevelRenderer.hpp>
#include <algorithm>

#include <Features/GUI/Theme.hpp>
#include <Utils/Keyboard.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>

//
// Zoom divides the field of view the renderer uses. The fov is a pair of floats
// on the renderer player, so it can be scaled every tick and restored on disable
// without touching the game's own setting.
//
void Zoom::onEnable()
{
    mBaseFovX = -1.f;
    mBaseFovY = -1.f;
    mCurrent = 1.f;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Zoom::onBaseTick>(this);
}

void Zoom::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Zoom::onBaseTick>(this);

    if (auto* ci = ClientInstance::get())
        if (auto* renderer = ci->getLevelRenderer())
            if (auto* player = renderer->getRendererPlayer())
            {
                if (mBaseFovX > 0.f) player->setFovX(mBaseFovX);
                if (mBaseFovY > 0.f) player->setFovY(mBaseFovY);
            }

    mBaseFovX = -1.f;
    mBaseFovY = -1.f;
    mCurrent = 1.f;
}

void Zoom::onBaseTick(BaseTickEvent& event)
{
    auto* ci = ClientInstance::get();
    auto* renderer = ci ? ci->getLevelRenderer() : nullptr;
    auto* player = renderer ? renderer->getRendererPlayer() : nullptr;
    if (!player) return;

    if (mBaseFovX <= 0.f)
    {
        mBaseFovX = *player->getFovX();
        mBaseFovY = *player->getFovY();
        if (mBaseFovX <= 0.f) return;
    }

    const float target = 1.f / std::max(1.01f, mAmount.mValue);
    mCurrent = mSmooth.mValue ? Theme::approach(mCurrent, target, 20.f, ImGui::GetIO().DeltaTime) : target;

    player->setFovX(mBaseFovX * mCurrent);
    player->setFovY(mBaseFovY * mCurrent);
}
