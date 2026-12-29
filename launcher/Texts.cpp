#include "Texts.hpp"

#include <windows.h>

namespace {
    constexpr Texts english{
        .play = L"Play",
        .activate = L"Activate",
        .working = L"One moment…",
        .activated = L"Activated",

        .closed = L"Minecraft is closed.",
        .waiting = L"Minecraft is starting…",
        .open = L"Minecraft is open, without Rekaclient.",
        .loading = L"Loading Rekaclient into the game…",
        .inside = L"Rekaclient is in the game. In a world, press K to open its menu.",
        .otherClient = L"Another client is already in the game. Close Minecraft, then start it from here.",
        .noAccess = L"Minecraft runs as an administrator. Start Rekaclient as an administrator too.",
        .cannotStart = L"Windows did not find Minecraft. Start it yourself, then come back here.",
        .failed = L"Rekaclient could not be loaded. The antivirus may have blocked it.",

        .lightTitle = L"Light graphics (more FPS)",
        .lightOff = L"Turns off Vibrant Visuals, V-Sync and the costly effects of the game.",
        .lightOn = L"Turn off to get your previous settings back.",
        .lightGameOpen = L"Close Minecraft first: it writes its settings when it closes.",
        .lightNeverStarted = L"Start Minecraft once first, so that it creates its settings.",
        .lightFailed = L"The settings of the game could not be changed.",

        .folder = L"Open the folder",
        .source = L"Source code",
        .notice = L"Based on Flarial Client. Free software under AGPL-3.0, without any warranty.",
    };

    constexpr Texts french{
        .play = L"Jouer",
        .activate = L"Activer",
        .working = L"Un instant…",
        .activated = L"Activé",

        .closed = L"Minecraft est fermé.",
        .waiting = L"Minecraft démarre…",
        .open = L"Minecraft est ouvert, sans Rekaclient.",
        .loading = L"Chargement de Rekaclient dans le jeu…",
        .inside = L"Rekaclient est dans le jeu. Dans un monde, appuie sur K pour ouvrir son menu.",
        .otherClient = L"Un autre client est déjà dans le jeu. Ferme Minecraft, puis relance-le d'ici.",
        .noAccess = L"Minecraft est lancé en administrateur. Lance aussi Rekaclient en administrateur.",
        .cannotStart = L"Windows n'a pas trouvé Minecraft. Lance-le toi-même, puis reviens ici.",
        .failed = L"Rekaclient n'a pas pu se charger. L'antivirus l'a peut-être bloqué.",

        .lightTitle = L"Graphismes légers (plus de FPS)",
        .lightOff = L"Coupe Vibrant Visuals, la synchro verticale et les effets coûteux du jeu.",
        .lightOn = L"Désactive pour retrouver tes réglages d'avant.",
        .lightGameOpen = L"Ferme d'abord Minecraft : il écrit ses réglages en se fermant.",
        .lightNeverStarted = L"Lance d'abord Minecraft une fois, pour qu'il crée ses réglages.",
        .lightFailed = L"Les réglages du jeu n'ont pas pu être modifiés.",

        .folder = L"Ouvrir le dossier",
        .source = L"Code source",
        .notice = L"Basé sur Flarial Client. Logiciel libre sous AGPL-3.0, sans aucune garantie.",
    };
}

const Texts& Texts::get() {
    return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_FRENCH ? french : english;
}
