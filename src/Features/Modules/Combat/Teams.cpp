#include "Teams.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Modules/ModuleManager.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Inventory/Item.hpp>
#include <SDK/Minecraft/Inventory/ItemStack.hpp>
#include <SDK/Minecraft/Inventory/SimpleContainer.hpp>

#include <cctype>
#include <string>

//
// Horion registers two switches and lets the aura consult them. The colour check
// compares the name tag colour of the two players, the allied check compares the
// armour they wear, which is what "is allied" means in practice.
//
void Teams::onEnable() {}
void Teams::onDisable() {}

bool Teams::isTeammate(Actor* actor, Actor* self)
{
    auto* mod = gFeatureManager && gFeatureManager->mModuleManager
                    ? gFeatureManager->mModuleManager->getModule<Teams>()
                    : nullptr;
    if (!mod || !mod->mEnabled || !actor || !self) return false;

    if (mod->mColorCheck.mValue)
    {
        const std::string mine = self->getNameTag();
        const std::string theirs = actor->getNameTag();
        const size_t myColour = mine.find('\u00a7');
        const size_t theirColour = theirs.find('\u00a7');
        if (myColour != std::string::npos && theirColour != std::string::npos && myColour + 1 < mine.size() &&
            theirColour + 1 < theirs.size())
        {
            if (std::tolower(mine[myColour + 1]) == std::tolower(theirs[theirColour + 1])) return true;
        }
    }

    if (mod->mAlliedCheck.mValue)
    {
        // same helmet means same kit
        auto* myArmour = self->getArmorContainer();
        auto* theirArmour = actor->getArmorContainer();
        if (myArmour && theirArmour)
        {
            auto* mine = myArmour->getItem(0);
            auto* theirs = theirArmour->getItem(0);
            if (mine && theirs && mine->getItem() && theirs->getItem() &&
                mine->getItem()->mName == theirs->getItem()->mName)
                return true;
        }
    }

    return false;
}
