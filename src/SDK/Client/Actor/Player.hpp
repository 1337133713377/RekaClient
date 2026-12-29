#pragma once

#include "../Container/PlayerInventory.hpp"
#include "Actor.hpp"
#include "Gamemode.hpp"

class Player : public Actor {
public:
    BUILD_ACCESS(this, uintptr_t**, vtable, 0x0);
    PlayerInventory* getSupplies() {
        return Memory::getPointer<PlayerInventory>(this, GET_OFFSET("Player::playerInventory"));
    }

    std::string& getPlayerName() {
        return hat::member_at<std::string>(this, GET_OFFSET("Player::playerName"));
    }

    Gamemode* getGamemode() {
        return Memory::getPointer<Gamemode>(this, GET_OFFSET("Player::gamemode"));
    }
};