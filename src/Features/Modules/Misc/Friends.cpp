//
// Created by vastrakai on 7/12/2024.
//

#include "Friends.hpp"

#include <AuraLB.hpp>
#include <Features/Modules/Player/Teams.hpp>

void Friends::onInit()
{
    mFriends = AuraLB::Prefs->mFriends;
}

bool Friends::isFriend(const std::string& name)
{
    /*if (std::find(mFriends.begin(), mFriends.end(), name) != mFriends.end())
        return true;*/
    return StringUtils::containsAnyIgnoreCase(name, mFriends);
}

bool Friends::isFriend(Actor* actor)
{
    return isFriend(actor->getRawName()) || Teams::instance->isOnTeam(actor);
}

void Friends::addFriend(const std::string& name)
{
    mFriends.push_back(name);
    AuraLB::Prefs->mFriends = mFriends;
    PreferenceManager::save(AuraLB::Prefs);
}

void Friends::addFriend(Actor* actor)
{
    addFriend(actor->getRawName());
}

void Friends::removeFriend(const std::string& name)
{
    std::erase(mFriends, name);
    AuraLB::Prefs->mFriends = mFriends;
    PreferenceManager::save(AuraLB::Prefs);
}

void Friends::removeFriend(Actor* actor)
{
    removeFriend(actor->getRawName());
}

void Friends::clearFriends()
{
    mFriends.clear();
    AuraLB::Prefs->mFriends = mFriends;
    PreferenceManager::save(AuraLB::Prefs);
}
