#include "NightMode.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Options.hpp>

void NightMode::onEnable()
{
    mOriginalGamma = -1.f;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &NightMode::onBaseTick>(this);
}

void NightMode::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &NightMode::onBaseTick>(this);

    if (mOriginalGamma >= 0.f)
    {
        if (auto* ci = ClientInstance::get())
            if (auto* options = ci->getOptions())
                if (options->mGfxGamma) options->mGfxGamma->mValue = mOriginalGamma;
    }
    mOriginalGamma = -1.f;
}

void NightMode::onBaseTick(BaseTickEvent& event)
{
    auto* ci = ClientInstance::get();
    if (!ci) return;

    auto* options = ci->getOptions();
    if (!options || !options->mGfxGamma) return;

    // the original gamma is remembered once so disabling restores the user's
    // own setting instead of the default
    if (mOriginalGamma < 0.f) mOriginalGamma = options->mGfxGamma->mValue;
    options->mGfxGamma->mValue = mGamma.mValue;
}
