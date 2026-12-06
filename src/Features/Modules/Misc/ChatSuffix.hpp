#pragma once
// ChatSuffix - appends a suffix to every chat message you send.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class ChatSuffix : public ModuleBase<ChatSuffix>
{
public:
    EnumSettingT<int> mStyle = EnumSettingT<int>("Style", "The suffix style", 0, "auralb", "> auralb", "[auralb]",
                                                 "| auralb");

    ChatSuffix() : ModuleBase<ChatSuffix>("ChatSuffix", "Adds a suffix to your chat messages", ModuleCategory::Misc, 0,
                                          false)
    {
        addSettings(&mStyle);
        mNames = {{Lowercase, "chatsuffix"},
                  {LowercaseSpaced, "chat suffix"},
                  {Normal, "ChatSuffix"},
                  {NormalSpaced, "Chat Suffix"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onChat(class ChatEvent& event);

    std::string getSettingDisplay() override { return mStyle.mValues[std::clamp(mStyle.mValue, 0, 3)]; }
};
