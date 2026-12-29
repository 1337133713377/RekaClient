#include "ConfigCommand.hpp"

#include <Client/Client.hpp>
#include <Client/GUI/Engine/Engine.hpp>
#include <Utils/Utils.hpp>
#include <Utils/WinrtUtils.hpp>

void ConfigCommand::execute(const std::vector<std::string>& args) {
    const std::string action = args.empty() ? "" : String::toLower(args[0]);

    if (action == "reload") {
        Client::reloadConfig();
        addCommandMessage("§aReloaded {}.", Client::activeConfig);
        return;
    }
    if (action == "import") {
        WinrtUtils::importFiles(L".json", Utils::getConfigsPath(), false, [](const std::string& name) {
            Client::refreshConfigs();
            FlarialGUI::Notify("Imported " + name + ". Choose it in the settings to use it.");
        });
        return;
    }

    if (args.size() == 2 && (action == "create" || action == "select" || action == "delete")) {
        std::string name = args[1];
        if (!name.ends_with(".json")) name += ".json";

        const bool done = action == "create" ? Client::createConfig(name)
                        : action == "select" ? Client::switchConfig(name)
                                             : Client::deleteConfig(name);
        if (!done) addCommandMessage("§cThis is not possible with {}.", name);
        else if (action == "delete") addCommandMessage("§aDeleted {}.", name);
        else addCommandMessage("§aYou now use {}.", name);
        return;
    }

    addCommandMessage("§cUsage: .config <reload/import>, or .config <create/select/delete> <name>");
}
