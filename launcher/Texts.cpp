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

        .megaTitle = L"Mega FPS",
        .megaDetails = L"Everything below at once, with 8 chunks of render distance.",
        .distanceTitle = L"Limit of the render distance (what helps the most)",
        .distanceOfGame = L"none",
        .chunks = L" chunks",
        .particlesTitle = L"Fewer particles",
        .particlesDetails = L"No smoke, explosions, leaves or drops. Hits and potions stay.",
        .cardTitle = L"Choose the graphics card",
        .cardDetails = L"Opens the settings of Windows. Useful on laptops, which often have two.",
        .measure = L"To measure the difference: the FPS Test plugin, in the menu of the game. These settings apply to the next start of Minecraft.",

        .home = L"Home",
        .cosmetics = L"Cosmetics",
        .performance = L"Performance",
        .settings = L"Settings",

        .nothing = L"None",
        .swordColor = L"Like the sword",
        .random = L"Surprise me",
        .removeAll = L"Take all off",
        .dragToTurn = L"Drag to turn",
        .restartGame = L"Close Minecraft, then play from here to see your changes.",
        .cosmeticsFailed = L"The cosmetics could not be put in the game.",

        .everyoneTitle = L"On everyone",
        .everyoneDetails = L"Only on your screen.",
        .inspectTitle = L"Inspect the knife",
        .inspectDetails = L"Sneak to look at it.",
        .holdTitle = L"Hold it like in CS2",
        .holdDetails = L"Otherwise, like a sword.",
        .handFov = L"FOV of the hands",
        .titleScreenTitle = L"Title screen of Rekaclient",
        .titleScreenDetails = L"Our name and a night landscape in the main menu of the game.",

        .update = L"Update to version ",
        .downloading = L"Downloading… ",
        .installing = L"Installing…",
        .updateFailed = L"The update failed, nothing has changed. Try again, or download it from GitHub.",
        .cannotReplace = L"Rekaclient cannot be replaced in this folder. Move it to the desktop, then try again.",
        .updatesTitle = L"Look for new versions",
        .updatesDetails = L"Asks GitHub when Rekaclient opens, then every 6 hours. Nothing is installed without you.",
        .searchTitle = L"Look for an update now",
        .searchInstalled = L"Installed version: ",
        .searchNothing = L"You have the latest version: ",
        .searchFound = L"Click to install version ",
        .searching = L"Asking GitHub…",
        .searchFailed = L"GitHub does not answer. Check your connection, then try again.",

        .folder = L"Open the folder",
        .folderDetails = L"Settings, scripts and logs of the client.",
        .source = L"Source code",
        .sourceDetails = L"Read it, change it, or report a problem.",
        .notice = L"Based on Flarial Client. Free software under AGPL-3.0, without any warranty.",

        .isFrench = false,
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

        .megaTitle = L"Méga FPS",
        .megaDetails = L"Tout ce qui est en dessous d'un coup, avec 8 chunks d'affichage.",
        .distanceTitle = L"Limite de la distance d'affichage (ce qui aide le plus)",
        .distanceOfGame = L"aucune",
        .chunks = L" chunks",
        .particlesTitle = L"Moins de particules",
        .particlesDetails = L"Sans fumée, explosions, feuilles ni gouttes. Les coups et potions restent.",
        .cardTitle = L"Choisir la carte graphique",
        .cardDetails = L"Ouvre les réglages de Windows. Utile sur les PC portables qui en ont deux.",
        .measure = L"Pour mesurer le gain : le plugin FPS Test, dans le menu du jeu. Ces réglages s'appliquent au prochain lancement de Minecraft.",

        .home = L"Accueil",
        .cosmetics = L"Cosmétiques",
        .performance = L"Performances",
        .settings = L"Réglages",

        .nothing = L"Aucun",
        .swordColor = L"Comme l'épée",
        .random = L"Au hasard",
        .removeAll = L"Tout enlever",
        .dragToTurn = L"Glisse pour tourner",
        .restartGame = L"Ferme Minecraft, puis joue depuis ici pour voir tes changements.",
        .cosmeticsFailed = L"Les cosmétiques n'ont pas pu être mis dans le jeu.",

        .everyoneTitle = L"Sur tout le monde",
        .everyoneDetails = L"Seulement sur ton écran.",
        .inspectTitle = L"Inspecter le couteau",
        .inspectDetails = L"Accroupis-toi pour le voir.",
        .holdTitle = L"Tenir comme dans CS2",
        .holdDetails = L"Sinon, comme une épée.",
        .handFov = L"FOV des mains",
        .titleScreenTitle = L"Écran titre de Rekaclient",
        .titleScreenDetails = L"Notre nom et un paysage de nuit dans le menu principal du jeu.",

        .update = L"Mettre à jour vers la ",
        .downloading = L"Téléchargement… ",
        .installing = L"Installation…",
        .updateFailed = L"La mise à jour a échoué, rien n'a changé. Réessaie, ou télécharge-la sur GitHub.",
        .cannotReplace = L"Rekaclient ne peut pas être remplacé dans ce dossier. Mets-le sur le bureau, puis réessaie.",
        .updatesTitle = L"Chercher les nouvelles versions",
        .updatesDetails = L"Demande à GitHub à l'ouverture, puis toutes les 6 heures. Rien ne s'installe sans toi.",
        .searchTitle = L"Rechercher une mise à jour",
        .searchInstalled = L"Version installée : ",
        .searchNothing = L"Tu as la dernière version : ",
        .searchFound = L"Clique pour installer la ",
        .searching = L"Je demande à GitHub…",
        .searchFailed = L"GitHub ne répond pas. Vérifie ta connexion, puis réessaie.",

        .folder = L"Ouvrir le dossier",
        .folderDetails = L"Réglages, scripts et journaux du client.",
        .source = L"Code source",
        .sourceDetails = L"Pour le lire, le modifier ou signaler un problème.",
        .notice = L"Basé sur Flarial Client. Logiciel libre sous AGPL-3.0, sans aucune garantie.",

        .isFrench = true,
    };
}

const Texts& Texts::get() {
    return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_FRENCH ? french : english;
}
