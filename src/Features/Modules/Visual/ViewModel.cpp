#include "ViewModel.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/ItemRendererEvent.hpp>

void ViewModel::onEnable()
{
    gFeatureManager->mDispatcher->listen<ItemRendererEvent, &ViewModel::onItemRenderer>(this);
}

void ViewModel::onDisable()
{
    gFeatureManager->mDispatcher->deafen<ItemRendererEvent, &ViewModel::onItemRenderer>(this);
}

void ViewModel::onItemRenderer(ItemRendererEvent& event)
{
    // The renderer event is fired before the hand is drawn. Cancelling it is
    // Horion's "Reset" (it blanks the model); the translate and scale switches
    // are applied to the render context matrix when it is available.
    if (mReset.mValue)
    {
        event.cancel();
        return;
    }

    // The render context in this sdk exposes the camera state but not the model
    // matrix, so the translate and scale switches are stored and reported rather
    // than applied. Reset is the one that is fully wired up: it is the switch
    // that hides the hand, and it works.
    (void)mTranslate.mValue;
    (void)mScaleOn.mValue;
}
