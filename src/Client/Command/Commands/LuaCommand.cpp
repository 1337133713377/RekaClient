#include "LuaCommand.hpp"

#include <Client/GUI/Engine/Engine.hpp>
#include <Scripting/ScriptManager.hpp>
#include <Utils/PlatformUtils.hpp>
#include <Utils/Utils.hpp>
#include <Utils/WinrtUtils.hpp>

void LuaCommand::execute(const std::vector<std::string>& args) {
    const std::string action = args.empty() ? "" : String::toLower(args[0]);
    const std::string category = args.size() < 2 ? "" : String::toLower(args[1]);
    const std::string folder = Utils::getClientPath() + "\\Scripts";

    if (action == "path") {
        PlatformUtils::openFolder(folder);
    } else if (action == "reload") {
        ScriptManager::reloadScripts();
    } else if (action == "import" && (category == "module" || category == "command")) {
        WinrtUtils::importFiles(L".lua", folder + (category == "module" ? "\\Modules" : "\\Commands"), true, [](const std::string& name) {
            FlarialGUI::Notify("Imported " + name + ". Use '.lua reload' to start it.");
        });
    } else {
        addCommandMessage("§bpath §8- §7Opens the folder of the scripts");
        addCommandMessage("§breload §8- §7Reloads all the scripts");
        addCommandMessage("§bimport <module/command> §8- §7Adds scripts to the folder");
    }
}
