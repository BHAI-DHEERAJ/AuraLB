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
    // the item renderer event is fired before the hand is drawn, cancelling it
    // hides the hand completely which is the only part of the model that this
    // sdk exposes
    if (mScale.mValue <= 0.3f) event.cancel();
}
