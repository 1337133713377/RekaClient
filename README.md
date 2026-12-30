<p align="center"><img src="docs/logo.png" width="128" alt=""></p>
<h1 align="center">Rekaclient</h1>
<p align="center">Un client libre pour Minecraft Bedrock sur Windows : des infos à l'écran, des réglages pour gagner des FPS et un menu dans le jeu.<br><a href="README.en.md">English version</a></p>

> [!NOTE]
> Rekaclient est une **version modifiée de [Flarial Client](https://github.com/flarialmc/dll-oss)**, changée depuis le 27 décembre 2026. L'équipe de Flarial ne l'a pas faite et ne s'en occupe pas : ne lui signale pas les problèmes de Rekaclient.
> Ce n'est pas un produit officiel de Minecraft. Mojang et Microsoft ne l'ont pas approuvé et n'y sont pas associés.

## Installer

1. Télécharge `Rekaclient.exe` dans les [versions publiées](../../releases).
2. Ouvre-le et clique sur **Jouer** : le jeu démarre et le client se charge tout seul.
3. Une fois dans un monde, appuie sur **K** pour ouvrir le menu.

Le menu est en français si ton Windows l'est. Tu peux choisir la langue dans ses réglages.

Dans le menu, « Placer les mods » (ou la touche **L**) sert à déplacer les modules à la souris. La molette change leur taille, le clic droit ouvre leurs réglages.

**Mises à jour :** le lanceur cherche les nouvelles versions à l'ouverture, puis toutes les 6 heures. Quand il y en a une, un bouton **Mettre à jour** apparaît sous « Jouer » : un clic l'installe et relance Rekaclient. Tu peux aussi chercher tout de suite dans les réglages. Rien ne s'installe sans toi, et tes réglages sont gardés. Avant la 1.2.0, ce bouton n'existe pas : télécharge la nouvelle version à la main une dernière fois.

**Windows affiche un avertissement ?** C'est normal : le programme n'est pas signé, car une signature est payante. Certains antivirus se méfient aussi des clients, parce qu'ils se chargent dans un jeu en cours. Le code est public : tu peux le lire et [le compiler toi-même](#compiler).

**Pour l'enlever**, supprime `Rekaclient.exe` et le dossier `%LOCALAPPDATA%\Rekaclient`. Dans le jeu, supprime aussi les packs « Rekaclient » (**Paramètres → Stockage → Packs de ressources**).

## Cosmétiques

<p align="center"><img src="docs/launcher.png" width="720" alt="L'accueil de Rekaclient"></p>

Ouvre la page **Cosmétiques** de Rekaclient, choisis ce que tu veux, puis clique sur **Jouer**. Il y en a plus de 370, et une recherche pour les trouver :

- **Couteaux** à la place des épées : le **karambit**, le **papillon** et la **baïonnette M9**, en vraie 3D, avec 49 skins et leurs animations (sortie, inspection et coups). Accroupis-toi pour inspecter le couteau, ou choisis une touche (à partir de Minecraft 1.26.70). Une pièce de couleur montre toujours en quoi est faite l'épée.
  - **Tenir comme dans CS2** : ton bras, avec ton skin, tient le couteau. Désactive-le pour le tenir comme une épée, sans le bras.
  - **Taille du couteau** : de 60 % à 200 %. Il grandit autour du poing, donc le manche reste dans ta main.
  - **FOV des mains** : de 50° à 100°, pour tout ce que tu as en main. Celui du jeu est de 70°. Un double-clic sur le curseur y revient.
- **Ailes** qui battent plus vite quand tu cours ou que tu planes, **objets qui tournent autour de la tête**, **chapeaux**, **visage** (lunettes, masques, barbe), **capes**, **dos** (katanas, jetpack, guitare, queues), **auras** et **compagnons**.
- **Ta propre cape** : dans **Capes**, clique sur « Ta propre cape » et choisis une image de ton PC.
- **Tenues** : garde jusqu'à 12 tenues et change en un clic. **Copier le code** donne une ligne à envoyer à un ami, qui la met avec **Coller un code**.
- Un **écran titre** avec notre nom et un paysage de nuit. Il est activé au départ : tu peux le couper dans les réglages de Rekaclient.

Ce qu'il faut savoir :

- **Seul toi les vois.** Les autres joueurs voient ton skin et ton épée normale.
- Le jeu lit les cosmétiques en démarrant : après un changement, ferme Minecraft et relance-le depuis Rekaclient. La page « Cosmétiques » du menu en jeu enregistre aussi tes choix pour la fois suivante.
- Les couteaux marchent depuis la version 1.20 du jeu. Le reste, avec la tenue de CS2 et le FOV des mains, demande la 1.26.70 : avant, désactive **Tenir comme dans CS2**.
- Ce sont des packs de ressources, que Rekaclient fabrique et active pour toi. S'ils n'apparaissent pas, active « Rekaclient » et « Rekaclient - Cosmetics » dans **Paramètres → Ressources globales**. Un autre pack qui change le joueur ou les épées, ou celui d'un serveur, peut prendre leur place.
- Ils sont encore très peu essayés dans le jeu. Si quelque chose est mal placé, signale-le avec une capture.

## Gagner des FPS

Ouvre la page **Performances** de Rekaclient (l'éclair). **Méga FPS** active d'un coup les trois premiers réglages, et tes réglages reviennent quand tu le coupes. Ferme Minecraft avant.

- **Limite de la distance d'affichage** : c'est ce qui aide le plus, mais tu vois moins loin. Méga FPS la met à 8 chunks. Elle n'augmente jamais celle que tu avais.
- **Graphismes légers** : coupe Vibrant Visuals, la synchronisation verticale et les effets coûteux du jeu.
- **Moins de particules** : sans fumée, explosions, feuilles qui tombent ni gouttes. Les coups, les potions et les totems restent.
- **Choisir la carte graphique** : ouvre les réglages de Windows. Utile sur un PC portable qui en a deux.
- **Unlimited FPS**, dans les réglages du menu (activé au départ) : ignore la synchronisation verticale. Coupe-le si l'image se déchire ou si ton PC chauffe trop.
- **High Priority**, au même endroit (activé au départ) : le jeu passe avant les autres programmes ouverts.

**Pour savoir ce que tu gagnes**, active le plugin **FPS Test** dans le menu du jeu. Reste au même endroit, appuie sur J et attends 20 secondes. Refais-le après avoir changé un réglage : il te donne la différence. Nous n'annonçons pas de chiffre, car le gain dépend de ton PC.

## Versions du jeu

| Version | Ce qui marche |
| --- | --- |
| 1.26.70 à 1.26.79 | Les modules de base et ceux de la liste « en plus », adaptés à cette version. Essayé dans le jeu avec la 1.26.71, mais pas encore module par module |
| Plus anciennes, à partir de 1.20 | Tous les modules, avec les données de Flarial Client. Pas encore essayé avec Rekaclient |
| Plus récentes ou inconnues | Les modules de base, qui ne lisent rien dans le jeu |

- **Modules de base :** FPS, CPS, Keystrokes, Clock, Memory, Stopwatch, Motion Blur, Saturation, Cinematic Camera, Meds, DVD Screen, Deepfry, Lewis.
- **Plugins**, sur toutes les versions : FPS Test, FPS Graph, Background Saver, Now Playing (la musique en cours), Crosshair Overlay, Screen Filter, Countdown, Session Info, CPS Record, Notes, Date, Battery, CPU Usage.
  - **Pour s'amuser :** Music Visualizer (des barres qui dansent avec ta musique), Screen Pet (un chat, un renard, un canard… en bas de l'écran), Falling Particles (neige, pétales, cœurs…), Click Effects, RGB Border, Fireworks, Dice.
  - **Pour la survie :** Ore Guide (la hauteur de chaque minerai), Portal Calculator, Challenges, Speedrun Timer, Checklist.
  - **Pour t'entraîner :** Click Test, Reaction Test, Counter (tes victoires, avec deux touches).
  - **Pour filmer :** Hide Box (cache tes coordonnées), Custom Picture (ton logo), Cinema Bars, Screen Grid.
  - **Pour ton PC et toi :** Music Keys (change de musique depuis le jeu), Stutter Counter, Network Speed, Video Memory, Internet Ping, World Clock, Analog Clock, Days Until, Key Counter, Break Reminder.
- **En plus sur 1.26.7x :** FreeLook (regarde autour de toi sans tourner, avec la touche de ton choix ; certains serveurs l'interdisent), FOV Changer, Zoom, Fullbright, Toggle Sprint, Toggle Sneak, Coordinates, DirectionHUD, Speed Display, Pitch Display, Time Changer, Fog Color, SnapLook, Auto Perspective, Java Dynamic FOV, Mouse Strokes, CPS Limiter, Null Movement, Modern Handling, Sens Multiplier, Disable Mouse Wheel, Upside Down.

Si une mise à jour du jeu change trop de choses, Rekaclient le voit et ne garde que les modules de base.

## À savoir

- Le menu s'ouvre dans un monde, pas dans le menu principal du jeu.
- Avec les modules de base seuls, le jeu reçoit encore les clics pendant que le menu est ouvert.
- Les scripts Lua et les commandes dans le chat ne marchent pas sur 1.26.7x. N'installe que des scripts de confiance : ils peuvent agir sur tout l'ordinateur.
- N'utilise qu'un client à la fois : Rekaclient ne se charge pas si Flarial, Latite ou Onix est déjà dans le jeu. Il ne marche pas non plus avec MSI Afterburner / RivaTuner.
- Chaque serveur a ses règles. Certains interdisent les clients ou des modules comme Null Movement et CPS Limiter : vérifie avant de jouer.

## Vie privée

Pas de compte, pas de publicité, pas de statistiques. Les rapports de plantage restent dans `%LOCALAPPDATA%\Rekaclient\logs`. À l'ouverture, puis toutes les 6 heures, le lanceur demande à GitHub s'il existe une version plus récente. GitHub voit ton adresse IP, comme pour n'importe quel site, et rien d'autre n'est envoyé. Tu peux le couper dans ses réglages. Dans le jeu, le client ne va sur Internet que pour les modules de The Hive (`api.playhive.com`), qui n'existent que sur les anciennes versions du jeu. Un script Lua peut aussi le faire.

## Compiler

Il faut Windows 10 ou 11, [Git](https://git-scm.com) et [Visual Studio 2022](https://visualstudio.microsoft.com/fr/downloads/) (ou ses « Build Tools ») avec « Développement Desktop en C++ ».

```bat
git clone https://github.com/1337133713377/RekaClient.git
cd RekaClient
.\build.bat
```

Le résultat est `build\Rekaclient.exe`. La première fois, compte environ 3 minutes sur un PC récent, davantage sur un ancien : les bibliothèques sont téléchargées depuis GitHub.

### Publier une version

1. Augmente le numéro dans `CMakeLists.txt`, et écris le texte de la version dans `docs/releases/<numéro>.md`. `{SHA256}` y est remplacé par l'empreinte du programme.
2. Fusionne ces changements dans `main` : **la version se publie toute seule**. Essaie donc le programme avant.

GitHub compile le programme, vérifie son numéro et le met en ligne avec son texte. Les joueurs le reçoivent avec le bouton **Mettre à jour**. Un changement dans `main` sans nouveau numéro ne publie rien.

Pour retirer une version ratée, supprime `Rekaclient.exe` de sa page : elle n'est plus proposée, et ne revient pas toute seule. Pour réparer ou remettre une version, ouvre l'onglet **Actions**, choisis **Publier une version**, puis **Run workflow**.

## Licence

[GNU AGPL 3.0](LICENSE), comme Flarial Client : tu peux utiliser, modifier et partager ce programme, à condition de donner aussi son code source sous la même licence. Il est fourni sans aucune garantie.

Merci à toutes les personnes qui ont créé [Flarial Client](https://github.com/flarialmc/dll-oss), et aux auteurs des [logiciels, polices et icônes utilisés](THIRD_PARTY.md).
