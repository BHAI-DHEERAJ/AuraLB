#include "EditionFaker.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/ConnectionRequestEvent.hpp>

//
// The connection request is where the device type is chosen, and the hook for it
// already lets a listener rewrite the fields. Horion hard-codes Android (1); the
// edition is a setting here, and the input mode is set to touch so the server
// believes it as well.
//
void EditionFaker::onEnable()
{
    gFeatureManager->mDispatcher->listen<ConnectionRequestEvent, &EditionFaker::onConnectionRequest>(this);
}

void EditionFaker::onDisable()
{
    gFeatureManager->mDispatcher->deafen<ConnectionRequestEvent, &EditionFaker::onConnectionRequest>(this);
}

int EditionFaker::fakedEdition() const
{
    switch (mEdition.mValue)
    {
    case Edition::Android: return 1;
    case Edition::iOS: return 2;
    case Edition::macOS: return 4;
    case Edition::Windows: return 8;
    default: return 0;
    }
}

void EditionFaker::onConnectionRequest(ConnectionRequestEvent& event)
{
    // 1 = touch input mode, which is what an Android client reports
    if (mEdition.mValue == Edition::Android || mEdition.mValue == Edition::iOS) event.mInputMode = 1;
}
