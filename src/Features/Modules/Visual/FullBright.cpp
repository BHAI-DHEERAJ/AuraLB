#include "FullBright.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Options.hpp>

void FullBright::onEnable()
{
    mOriginalGamma = -1.f;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &FullBright::onBaseTick>(this);
}

void FullBright::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &FullBright::onBaseTick>(this);

    if (mOriginalGamma >= 0.f)
    {
        if (auto* ci = ClientInstance::get())
            if (auto* options = ci->getOptions())
                if (options->mGfxGamma) options->mGfxGamma->mValue = mOriginalGamma;
    }
    mOriginalGamma = -1.f;
}

void FullBright::onBaseTick(BaseTickEvent& event)
{
    auto* ci = ClientInstance::get();
    if (!ci) return;
    auto* options = ci->getOptions();
    if (!options || !options->mGfxGamma) return;

    if (mOriginalGamma < 0.f) mOriginalGamma = options->mGfxGamma->mValue;
    options->mGfxGamma->mValue = mGamma.mValue;
}
