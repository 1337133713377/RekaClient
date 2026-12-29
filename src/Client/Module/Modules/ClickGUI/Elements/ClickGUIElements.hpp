#pragma once

#include <d2d1.h>
#include "../../Module.hpp"


class ClickGUIElements {
public:
    static std::string SearchBar(int index, std::string &text, int limit, float x, float y);

    static void ModCard(float x, float y, Module *mod, int iconId, int index, bool visible = true, float opacity = 1.f);
};
