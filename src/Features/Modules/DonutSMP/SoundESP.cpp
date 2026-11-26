//
// AuraLB - DonutSMP
//
// SoundESP implementation.
//

#include "SoundESP.hpp"
#include "DonutSMPUtils.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

#include <Features/Events/PacketInEvent.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Network/PacketID.hpp>
#include <SDK/Minecraft/Network/Packets/Packet.hpp>
#include <SDK/Minecraft/Network/Packets/PlaySoundPacket.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <Utils/FontHelper.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>
#include <Utils/MiscUtils/ImRenderUtils.hpp>
#include <Utils/MiscUtils/RenderUtils.hpp>

namespace
{
    std::string soundEspToLower(std::string value)
    {
        std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        return value;
    }

    bool soundEspContainsAny(const std::string& haystack, std::initializer_list<const char*> needles)
    {
        for (const char* needle : needles)
        {
            if (haystack.find(needle) != std::string::npos) return true;
        }
        return false;
    }
}

void SoundESP::onEnable()
{
    gFeatureManager->mDispatcher->listen<PacketInEvent, &SoundESP::onPacketInEvent>(this);
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &SoundESP::onBaseTickEvent>(this);
    gFeatureManager->mDispatcher->listen<RenderEvent, &SoundESP::onRenderEvent>(this);

    std::lock_guard<std::mutex> lock(mSoundMutex);
    mSounds.clear();
}

void SoundESP::onDisable()
{
    gFeatureManager->mDispatcher->deafen<PacketInEvent, &SoundESP::onPacketInEvent>(this);
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &SoundESP::onBaseTickEvent>(this);
    gFeatureManager->mDispatcher->deafen<RenderEvent, &SoundESP::onRenderEvent>(this);

    std::lock_guard<std::mutex> lock(mSoundMutex);
    mSounds.clear();
}

void SoundESP::onPacketInEvent(PacketInEvent& event)
{
    if (event.mPacket->getId() != PacketID::PlaySound) return;

    auto packet = event.getPacket<PlaySoundPacket>();
    if (!packet) return;

    const std::string rawName = packet->mName;
    if (rawName.empty()) return;

    const std::string lower = soundEspToLower(rawName);
    const SoundCategory category = categorize(lower);
    if (!isCategoryEnabled(category)) return;

    SoundEntry entry;
    entry.pos = glm::vec3(static_cast<float>(packet->mPos.x),
                         static_cast<float>(packet->mPos.y),
                         static_cast<float>(packet->mPos.z));
    entry.name = lower;
    entry.displayName = prettify(lower);
    entry.category = category;
    entry.volume = packet->mVolume;
    entry.pitch = packet->mPitch;
    entry.time = std::chrono::steady_clock::now();

    std::lock_guard<std::mutex> lock(mSoundMutex);
    mSounds.push_back(entry);

    // Keep the list bounded. Remove the oldest entries first.
    const size_t maxSounds = static_cast<size_t>(mMaxSounds.as<int>());
    while (mSounds.size() > maxSounds)
    {
        mSounds.erase(mSounds.begin());
    }
}

void SoundESP::onBaseTickEvent(BaseTickEvent& event)
{
    ClientInstance* ci = ClientInstance::get();
    if (!ci) return;
    Actor* player = ci->getLocalPlayer();
    if (!player) return;

    const glm::vec3 playerPos = *player->getPos();
    const float maxDistance = mMaxDistance.as<float>();
    const auto now = std::chrono::steady_clock::now();
    const auto lifetime = std::chrono::milliseconds(static_cast<int>(mSoundLifetime.as<int>()));

    std::lock_guard<std::mutex> lock(mSoundMutex);

    // Drop sounds that expired or that are too far away.
    mSounds.erase(std::remove_if(mSounds.begin(), mSounds.end(), [&](const SoundEntry& entry) {
        if (now - entry.time > lifetime) return true;
        return glm::distance(glm::vec3(entry.pos), playerPos) > maxDistance;
    }), mSounds.end());
}

void SoundESP::onRenderEvent(RenderEvent& event)
{
    ClientInstance* ci = ClientInstance::get();
    if (!ci) return;
    Actor* player = ci->getLocalPlayer();
    if (!player) return;
    BlockSource* blockSource = ci->getBlockSource();
    if (!blockSource) return;

    const glm::vec3 playerPos = *player->getPos();
    const float maxDistance = mMaxDistance.as<float>();
    const float markerSize = mMarkerSize.as<float>();
    const float opacity = mOpacity.as<float>();
    const bool showIcon = mShowCategoryIcon.mValue;

    ImDrawList* drawList = ImGui::GetBackgroundDrawList();
    FontHelper::pushPrefFont(true, false, true);
    ImFont* font = ImGui::GetFont();

    std::vector<SoundEntry> snapshot;
    {
        std::lock_guard<std::mutex> lock(mSoundMutex);
        snapshot = mSounds;
    }

    for (const auto& sound : snapshot)
    {
        const float distance = glm::distance(sound.pos, playerPos);
        if (distance > maxDistance) continue;

        ImVec2 screen;
        if (!RenderUtils::worldToScreen(sound.pos, screen)) continue;

        ImColor color = colorForCategory(sound.category);
        color.Value.w = opacity;

        // The marker fades out towards the end of its lifetime.
        const auto now = std::chrono::steady_clock::now();
        const auto lifetime = std::chrono::milliseconds(static_cast<int>(mSoundLifetime.as<int>()));
        const float remaining = std::chrono::duration<float, std::milli>(lifetime - (now - sound.time)).count();
        if (remaining < 500.f)
        {
            // Fade the last half second out.
            color.Value.w *= std::max(0.f, remaining / 500.f);
        }

        // The direction from the player to the sound, projected on the XZ plane.
        const glm::vec3 toSound = sound.pos - playerPos;
        const glm::vec3 flatDir = glm::normalize(glm::vec3(toSound.x, 0.f, toSound.z) + glm::vec3(0.0001f, 0.f, 0.f));
        // The direction the player is looking at, taken from the yaw of the
        // rotation component (the same source the rest of the client uses).
        const float yaw = player->getActorRotationComponent()->mYaw;
        const glm::vec3 flatLook = glm::normalize(glm::vec3(-std::sin(yaw), 0.f, std::cos(yaw)));

        // Signed angle between the look direction and the sound direction.
        const float dot = glm::clamp(glm::dot(flatDir, flatLook), -1.f, 1.f);
        const float cross = flatLook.z * flatDir.x - flatLook.x * flatDir.z;
        const float angle = std::atan2(cross, dot);

        if (mRenderTracer)
        {
            // A line from the player's screen position towards the sound.
            ImVec2 playerScreen;
            if (RenderUtils::worldToScreen(playerPos + glm::vec3(0.f, 1.5f, 0.f), playerScreen))
            {
                drawList->AddLine(playerScreen, screen, color, 1.5f);
            }
        }

        if (mRenderMarker)
        {
            // A diamond shaped marker.
            const ImVec2 points[4] = {
                ImVec2(screen.x, screen.y - markerSize),
                ImVec2(screen.x + markerSize, screen.y),
                ImVec2(screen.x, screen.y + markerSize),
                ImVec2(screen.x - markerSize, screen.y)
            };
            drawList->AddConvexPolyFilled(points, 4, color);
            drawList->AddPolyline(points, 4, color, ImDrawFlags_None, 1.5f);
        }

        if (mRenderDirection)
        {
            // An arrow around the marker that points from the player towards
            // the sound. This is the directional indicator.
            const float radius = markerSize * 2.2f;
            const float dirX = std::sin(angle);
            const float dirY = -std::cos(angle);

            // The arrow tip.
            const ImVec2 tip(screen.x + dirX * radius, screen.y + dirY * radius);
            // The arrow wings, perpendicular to the direction.
            const float wingX = -dirY;
            const float wingY = dirX;
            const float wingSize = markerSize * 0.8f;
            const ImVec2 wing1(tip.x - dirX * wingSize * 1.6f + wingX * wingSize,
                               tip.y - dirY * wingSize * 1.6f + wingY * wingSize);
            const ImVec2 wing2(tip.x - dirX * wingSize * 1.6f - wingX * wingSize,
                               tip.y - dirY * wingSize * 1.6f - wingY * wingSize);

            const ImVec2 arrow[3] = { tip, wing1, wing2 };
            drawList->AddConvexPolyFilled(arrow, 3, color);
        }

        if (mRenderText)
        {
            // The name of the sound, and the category when the category icon
            // setting is on (the colour already encodes the category).
            std::string label = sound.displayName;
            if (showIcon)
            {
                label = std::string("[") + categoryName(sound.category) + "] " + label;
            }

            const ImVec2 textSize = font->CalcTextSizeA(20.f, FLT_MAX, -1, label.c_str());
            const ImVec2 textPos(screen.x + markerSize + 5.f, screen.y - textSize.y * 0.5f);

            // A small dark plate behind the text so it stays readable.
            drawList->AddRectFilled(
                ImVec2(textPos.x - 3.f, textPos.y - 2.f),
                ImVec2(textPos.x + textSize.x + 3.f, textPos.y + textSize.y + 2.f),
                IM_COL32(0, 0, 0, 120), 3.f);
            drawList->AddText(font, 20.f, textPos, color, label.c_str());
        }
    }

    ImGui::PopFont();
}

SoundESP::SoundCategory SoundESP::categorize(const std::string& lowerName)
{
    // ---- Containers ----
    if (soundEspContainsAny(lowerName, {
        "chestopen", "chestclosed", "chest_open", "chest_close",
        "enderchest", "ender_chest",
        "shulkerboxopen", "shulkerboxclosed", "shulker_box",
        "barrel_open", "barrel_close",
        "furnace_open", "furnace_close",
        "hopper"
    }))
    {
        return SoundCategory::Container;
    }

    // ---- Pistons / mechanisms ----
    if (soundEspContainsAny(lowerName, {
        "piston", "dispenser", "dropper", "observer",
        "portal", "tnt", "fuse", "explode", "brewing_stand",
        "brewingstand", "anvil", "repeater", "comparator", "lever",
        "note_block", "noteblock", "jukebox", "cauldron", "beacon",
        "end_gateway", "endportal", "redstone"
    }))
    {
        return SoundCategory::Mechanism;
    }

    // ---- Block interactions ----
    if (soundEspContainsAny(lowerName, {
        "door_open", "door_close", "dooropen", "doorclose",
        "trapdoor", "fence_gate", "gate", "button", "click",
        "wood_click", "stone_click", "place.", "dig.", "step.",
        "hit.", "break", "use.", "open", "close", "block."
    }))
    {
        return SoundCategory::BlockInteraction;
    }

    // ---- Animals ----
    if (soundEspContainsAny(lowerName, {
        "mob.", "animal", "cow", "pig", "sheep", "chicken", "wolf",
        "cat", "horse", "rabbit", "fox", "bee", "squid", "bat",
        "cow", "mooshroom", "llama", "parrot", "turtle", "panda",
        "strider", "axolotl", "frog", "goat", "sniffer", "camel",
        "piglin", "zombie", "skeleton", "creeper", "spider", "enderman",
        "slime", "witch", "dolphin", "cod", "salmon", "tropical",
        "pufferfish", "glow_squid", "allay", "armadillo", "civilex"
    }))
    {
        return SoundCategory::Animal;
    }

    // ---- Environment ----
    if (soundEspContainsAny(lowerName, {
        "ambient", "weather", "rain", "thunder", "cave", "underwater",
        "lava", "fire", "water", "wind", "music", "record", "ocean",
        "nether", "end.", "portal.ambient", "environment"
    }))
    {
        return SoundCategory::Environment;
    }

    // Anything that is not recognised is treated as an environment sound -
    // it is the least "interesting" category, so the user is not spammed
    // with markers for sounds we cannot classify.
    return SoundCategory::Environment;
}

std::string SoundESP::prettify(const std::string& lowerName)
{
    // Turn "random.chestopen" into "Chest Open".
    std::string name = lowerName;
    const size_t dot = name.find('.');
    if (dot != std::string::npos) name = name.substr(dot + 1);

    std::string result;
    bool capitalizeNext = true;
    for (char c : name)
    {
        if (c == '_' || c == '.')
        {
            if (!result.empty() && result.back() != ' ') result += ' ';
            capitalizeNext = true;
            continue;
        }
        result += capitalizeNext ? static_cast<char>(std::toupper(c)) : c;
        capitalizeNext = false;
    }
    return result;
}

bool SoundESP::isCategoryEnabled(SoundCategory category) const
{
    switch (category)
    {
    case SoundCategory::BlockInteraction: return mShowBlockInteractions.mValue;
    case SoundCategory::Container: return mShowContainers.mValue;
    case SoundCategory::Mechanism: return mShowMechanisms.mValue;
    case SoundCategory::Animal: return mShowAnimals.mValue;
    case SoundCategory::Environment:
    default: return mShowEnvironment.mValue;
    }
}

ImColor SoundESP::colorForCategory(SoundCategory category) const
{
    if (!mShowCategoryIcon)
    {
        return ImColor(1.f, 1.f, 1.f, 1.f);
    }

    switch (category)
    {
    case SoundCategory::BlockInteraction: return ImColor(0.35f, 0.75f, 1.f, 1.f);   // blue
    case SoundCategory::Container: return ImColor(1.f, 0.85f, 0.25f, 1.f);        // yellow
    case SoundCategory::Mechanism: return ImColor(1.f, 0.45f, 0.2f, 1.f);         // orange
    case SoundCategory::Animal: return ImColor(0.35f, 0.95f, 0.45f, 1.f);        // green
    case SoundCategory::Environment:
    default: return ImColor(0.75f, 0.75f, 0.8f, 1.f);                            // grey
    }
}

const char* SoundESP::categoryIcon(SoundCategory category) const
{
    switch (category)
    {
    case SoundCategory::BlockInteraction: return "[Block]";
    case SoundCategory::Container: return "[Chest]";
    case SoundCategory::Mechanism: return "[Piston]";
    case SoundCategory::Animal: return "[Mob]";
    case SoundCategory::Environment:
    default: return "[Ambient]";
    }
}

const char* SoundESP::categoryName(SoundCategory category) const
{
    switch (category)
    {
    case SoundCategory::BlockInteraction: return "Block";
    case SoundCategory::Container: return "Container";
    case SoundCategory::Mechanism: return "Mechanism";
    case SoundCategory::Animal: return "Animal";
    case SoundCategory::Environment:
    default: return "Ambient";
    }
}
