//
// Created by vastrakai on 6/28/2024.
//

#include "Packet.hpp"
#include <magic_enum.hpp>

Packet::~Packet() = default;

std::string_view Packet::getName()
{
    // The name of the packet is the name of the id of the packet, so the
    // packet logger can show something useful.
    const auto name = magic_enum::enum_name(getId());
    if (name.empty()) return "Packet";
    return name;
}
