#pragma once

#include <Command/Command.hpp>

class ConfigCommand : public Command {
public:
    ConfigCommand() : Command("config", "Manages your configs.") {}
    void execute(const std::vector<std::string>& args) override;
};
