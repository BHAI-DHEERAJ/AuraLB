#include "NoFriends.hpp"

#include <Features/FeatureManager.hpp>
#include <AuraLB.hpp>
#include <Features/Modules/ModuleManager.hpp>

namespace
{
    std::vector<std::string> gStashedFriends;
    bool gStashed = false;
}

void NoFriends::onEnable()
{
    // The list is kept while this is on, it is just not consulted anywhere;
    // stashing it means turning the module off cannot lose the user's entries.
    if (AuraLB::Prefs && !gStashed)
    {
        gStashedFriends = AuraLB::Prefs->mFriends;
        gStashed = true;
    }
}

void NoFriends::onDisable()
{
    if (gStashed)
    {
        if (AuraLB::Prefs) AuraLB::Prefs->mFriends = gStashedFriends;
        gStashed = false;
    }
}

bool NoFriends::isActive()
{
    auto* mod = gFeatureManager && gFeatureManager->mModuleManager
                    ? gFeatureManager->mModuleManager->getModule<NoFriends>()
                    : nullptr;
    return mod && mod->mEnabled;
}
