#pragma once
// EditionFaker - pretends the client runs on Android instead of Windows.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class EditionFaker : public ModuleBase<EditionFaker>
{
public:
    enum class Edition
    {
        Android,
        iOS,
        macOS,
        Windows,
        Unknown,
    };

    EnumSettingT<Edition> mEdition =
        EnumSettingT<Edition>("Edition", "Device edition sent to the server", Edition::Android, "Android", "iOS", "macOS",
                              "Windows", "Unknown");

    EditionFaker() : ModuleBase<EditionFaker>("EditionFaker", "Fakes your device to android", ModuleCategory::Misc, 0,
                                             false)
    {
        addSettings(&mEdition);
        mNames = {{Lowercase, "editionfaker"},
                  {LowercaseSpaced, "edition faker"},
                  {Normal, "EditionFaker"},
                  {NormalSpaced, "Edition Faker"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onConnectionRequest(class ConnectionRequestEvent& event);

    // The current fake edition as the game's enum value.
    [[nodiscard]] int fakedEdition() const;
};
