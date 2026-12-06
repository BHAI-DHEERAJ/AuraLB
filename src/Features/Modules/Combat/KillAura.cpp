#include "KillAura.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/PacketOutEvent.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <Features/Modules/Player/AntiBot.hpp>
#include <Features/Modules/Combat/Teams.hpp>
#include <SDK/Minecraft/Actor/ActorType.hpp>
#include <SDK/Minecraft/Actor/Components/AABBShapeComponent.hpp>
#include <SDK/Minecraft/Actor/Components/ActorTypeComponent.hpp>
#include <SDK/Minecraft/Actor/Components/MobHurtTimeComponent.hpp>
#include <SDK/Minecraft/Inventory/Item.hpp>
#include <SDK/Minecraft/Inventory/ItemStack.hpp>
#include <SDK/Minecraft/Inventory/PlayerInventory.hpp>
#include <SDK/Minecraft/Inventory/SimpleContainer.hpp>
#include <SDK/Minecraft/Network/Packets/MovePlayerPacket.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/GameMode.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <Utils/GameUtils/ActorUtils.hpp>
#include <algorithm>

#include <Utils/GameUtils/ChatUtils.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>
#include <Utils/MiscUtils/RenderUtils.hpp>


//
// Horion's Killaura runs on its player tick with a counter: every tick the target
// list is rebuilt, and once the counter passes `delay` a swing and an attack go
// out. The list is sorted by distance, and a single aura only hits the closest
// one while MultiAura walks the whole list.
//
void KillAura::onEnable()
{
    mDelayCounter = 0;
    mHasSilent = false;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &KillAura::onBaseTick>(this);
    gFeatureManager->mDispatcher->listen<RenderEvent, &KillAura::onRender>(this);
    gFeatureManager->mDispatcher->listen<PacketOutEvent, &KillAura::onPacketOut>(this);
}

void KillAura::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &KillAura::onBaseTick>(this);
    gFeatureManager->mDispatcher->deafen<RenderEvent, &KillAura::onRender>(this);
    gFeatureManager->mDispatcher->deafen<PacketOutEvent, &KillAura::onPacketOut>(this);
    mTargets.clear();
    mHasSilent = false;
}

bool KillAura::isValid(Actor* self, Actor* target) const
{
    if (!self || !target || target == self) return false;
    if (self->isDead() || target->isDead()) return false;
    if (target->getHealth() <= 0.f) return false;
    if (AntiBot::isBot(target)) return false;
    if (Teams::isTeammate(target, self)) return false;

    auto* type = target->getActorTypeComponent();
    if (!type) return false;

    // Horion skips XP orbs and arrows in both modes
    if (type->mType == ActorType::Experience) return false;
    if (type->mType == ActorType::Arrow) return false;

    if (!mMobAura.mValue)
    {
        // players only: Horion uses Target::isValidTarget, which filters mobs,
        // items, bots and friends
        if (!target->isPlayer()) return false;
    }
    else
    {
        // Horion's mob aura skips items, NPCs and anything with a zero hitbox
        if (type->mType == ActorType::ItemEntity) return false;
        if (target->getHealth() <= 0.f) return false;
        if (auto* shape = target->getAABBShapeComponent())
            if (shape->mWidth <= 0.01f || shape->mHeight <= 0.01f) return false;
    }

    if (mHurtTime.mValue)
        if (auto* hurt = target->getMobHurtTimeComponent())
            if (hurt->mHurtTime > 0) return false;

    return target->distanceTo(self) <= mRange.mValue;
}

std::vector<Actor*> KillAura::gatherTargets(Actor* self)
{
    std::vector<Actor*> out;
    auto* mod = gFeatureManager && gFeatureManager->mModuleManager
                    ? gFeatureManager->mModuleManager->getModule<KillAura>()
                    : nullptr;
    if (!mod || !mod->mEnabled || !self) return out;

    for (auto* actor : ActorUtils::getActorList(false, false))
        if (mod->isValid(self, actor)) out.push_back(actor);

    std::sort(out.begin(), out.end(), [self](Actor* a, Actor* b) {
        return a->distanceTo(self) < b->distanceTo(self);
    });
    return out;
}

void KillAura::findWeapon(Actor* self)
{
    auto* supplies = self ? self->getSupplies() : nullptr;
    auto* inventory = supplies ? supplies->getContainer() : nullptr;
    if (!inventory) return;

    int best = -1;
    for (int slot = 0; slot < 9; ++slot)
    {
        auto* stack = inventory->getItem(slot);
        if (!stack || !stack->getItem()) continue;
        auto* item = stack->getItem();
        // Horion compares the attack damage; the item name is the closest thing
        // this sdk exposes, so a sword beats an axe beats anything else
        const bool sword = item->mName.find("sword") != std::string::npos;
        const bool axe = item->mName.find("axe") != std::string::npos;
        if (sword) { best = slot; break; }
        if (axe && best < 0) best = slot;
    }

    if (best >= 0 && best != supplies->mSelectedSlot) supplies->mSelectedSlot = best;
}

void KillAura::faceTarget(Actor* self, Actor* target)
{
    auto* rotation = self->getActorRotationComponent();
    if (!rotation || !target) return;

    const glm::vec2 rots = MathUtils::getRots(*self->getPos(), target->getAABB());
    if (mSilentRotations.mValue)
    {
        mSilentAngle = glm::vec2(rots.x, rots.y);
        mHasSilent = true;
        return;
    }

    rotation->mYaw = rots.y;
    rotation->mPitch = rots.x;
    rotation->mOldYaw = rots.y;
    rotation->mOldPitch = rots.x;
}

void KillAura::onBaseTick(BaseTickEvent& event)
{
    auto* self = event.mActor;
    if (!self) return;

    mTargets = gatherTargets(self);
    if (mTargets.empty())
    {
        mHasSilent = false;
        return;
    }

    if (mAutoWeapon.mValue) findWeapon(self);

    if (mRotations.mValue) faceTarget(self, mTargets.front());

    if (++mDelayCounter < static_cast<int>(mDelay.mValue)) return;
    mDelayCounter = 0;

    if (mMultiAura.mValue)
    {
        for (auto* target : mTargets)
        {
            self->swing(ActorSwingSource::Attack);
            if (auto* gameMode = self->getGameMode()) gameMode->attack(*target);
        }
    }
    else
    {
        self->swing(ActorSwingSource::Attack);
        if (auto* gameMode = self->getGameMode()) gameMode->attack(*mTargets.front());
    }
}

void KillAura::onPacketOut(PacketOutEvent& event)
{
    if (!mRotations.mValue || !mSilentRotations.mValue || !mHasSilent) return;

    if (auto* move = event.getPacket<MovePlayerPacket>())
    {
        move->mRot = mSilentAngle;
        move->mYHeadRot = mSilentAngle.y;
    }
}

void KillAura::onRender(RenderEvent& event)
{
    if (mTargets.empty()) return;

    auto* drawList = ImGui::GetBackgroundDrawList();
    if (!drawList) return;

    const ImColor accent = ColorUtils::getThemedColor(0);
    for (auto* target : mTargets)
    {
        if (!target) continue;
        glm::vec3 pos = *target->getPos();
        pos.y += 1.f;

        ImVec2 screen{};
        if (!RenderUtils::worldToScreen(pos, screen)) continue;
        drawList->AddCircle(ImVec2(screen.x, screen.y), 8.f, accent, 24, 1.6f);
    }
}
