# IKAROS 0.19 · Lanceur bilingue

[Français](#préparer-un-vol) · [English](#plan-a-flight) · [Retour au projet](../../README.md)

## Préparer un vol

Depuis la racine du dépôt, lance `./jouer.sh`. Le jeu se compile au premier démarrage. **L** bascule entre français et anglais. Le premier écran propose Paris en GPS et en vue FPV. Sur PC, laisse **Moteur → Auto** et **Qualité → Moyen dynamique** pour privilégier Vulkan. Le bouton de décollage affiche le moteur prévu et sa qualité. Sur Steam Deck, le premier démarrage privilégie OpenGL et le plein écran.

![Plan de vol en français, Paris et le sélecteur de moteur](vol.png)

Sélectionne un profil à droite ou appuie sur **1** pour Balade (GPS et FPV), **2** pour Sport (poursuite), **3** pour Acro (FPV sans stabilisation) ou **4** pour la démo (cinéma). **Carré** sur DualSense et **X** sur Xbox font défiler ces choix. Tu peux encore modifier les réglages avant de valider.

Clique sur une vignette pour changer de carte. Chaque carte garde son dernier départ libre. Clique sur le nom du départ pour ouvrir la liste, même au Val d’Or avec ses deux pontons. Les flèches sur les côtés parcourent les choix un par un. Les 27 sites se répartissent entre Paris (19), Perth (6) et le Val d’Or (2).

Les raccourcis affichés suivent le clavier ou la manette que tu utilises. Dans une liste ouverte, **Espace**, **Options** ou **Start** valide le choix et te laisse dans le lanceur. **Échap**, **Rond** ou **B** annule le choix. Pour ajuster un curseur, utilise les flèches gauche et droite, la molette ou fais glisser le curseur.

| Pour essayer | Sélection |
|---|---|
| Les arcades de Rivoli sous la neige | Vulkan, Paris, Démo Rivoli. Dans Image, Moyen dynamique. Dans Environnement, Heure bleue, Neige et décorations de Noël |
| Un vol rapide à Perth | Vulkan, Perth, Vol libre, Sport. Dans Audio, choisis une première piste puis écoute un extrait |
| Les anneaux du lac en poursuite | Auto, Val d’Or, Parcours du lac, Poursuite |
| Un premier vol manuel sans stabilisation | Vol libre, Acro et FPV. Dans Commandes, ouvre la calibration avant de décoller |

**Décoller** lance la session. Si le drone est posé, utilise le stick gauche pour monter. En GPS, **Espace** permet aussi de quitter le sol. Pendant une démo, appuie sur **Entrée**, **Croix** ou **A** pour piloter. Vulkan te place au point de départ. OpenGL te donne les commandes en plein vol.

| Action | Clavier | DualSense | Xbox ou Steam Input |
|---|---|---|---|
| Profil de vol | 1 à 4 | Carré | X |
| Onglet précédent ou suivant | Maj + Tab ou Tab | L1 ou R1 | LB ou RB |
| Choisir une ligne ou régler la valeur | Flèches | Croix directionnelle ou stick gauche | Croix directionnelle ou stick gauche |
| Valider une valeur | Entrée | Croix | A |
| Fermer la liste ou revenir | Échap | Rond | B |
| Changer de langue | L | Triangle | Y |
| Lancer le vol sans liste ouverte | Espace | Options | Start |
| Quitter le vol et revenir aux paramètres du lanceur | Échap puis **B** | Options puis **Carré** | Start puis **X** |

**En pause**, appuie sur **B** au clavier, **Carré** sur DualSense ou **X** sur Xbox pour quitter le vol et retrouver les paramètres. Pour reprendre le même vol, appuie de nouveau sur **Échap**, **Options** ou **Start**. Sous Vulkan, **Rond** sur DualSense ou **B** sur Xbox ramène aussi aux paramètres depuis la pause.

**En vol**, la touche **B** bascule entre Sport et GPS, et **Carré** ou **X** recommence le vol. La touche **R** permet de recommencer même en pause.

**Image** affiche les réglages disponibles pour le moteur choisi. En Vulkan, les profils Moyen et Standard activent la circulation, les animations et les illuminations. Moyen vise 60 images par seconde. **F11** bascule le lanceur en plein écran. Le menu retrouve ce réglage au retour du vol. OpenGL permet aussi de régler la résolution 3D et la synchronisation verticale. Son filtre temporel en ville demande le profil Élevé, au moins 85 % de résolution et une caméra compatible.

**Vol → Caméra** propose les vues Poursuite, FPV et Cinéma. En vol, **C**, **Triangle** ou **Y** fait défiler ces vues. Vulkan propose aussi un départ en vue verticale. **V**, **L1 + Triangle** ou **LB + Y** bascule entre la verticale et la caméra précédente. Si tu passes de la verticale à OpenGL dans le lanceur, tu retrouves la FPV.

**Environnement** contrôle la lumière, la météo, le vent et les décorations. En Vulkan, Perth remplace la neige par la pluie. En OpenGL, la météo concerne Paris et le soleil au Val d’Or demande le profil **Élevé**. Le défi de Rivoli impose le mode Sport, la caméra FPV au départ et un vent nul. Tu retrouves ton réglage de vent en vol libre.

**Audio** sépare le volume de la musique du volume général. Le menu reste silencieux tant que tu ne demandes pas d’extrait. La préécoute dure 15 secondes au maximum. Elle s’arrête si tu changes d’onglet ou de morceau, ou si tu coupes le son. Le vol stabilisé et les modes Sport ou Acro ont chacun quatre pistes. [Crédits des partitions](../../CREDITS.md)

**Commandes** regroupe la langue, les vibrations et les gâchettes DualSense. **Outils** ouvre l’école, l’atelier, la Blackbox, la calibration et le menu classique dans OpenGL. Tu retrouves le moteur choisi pour le vol suivant.

### Bascule automatique

**Auto** privilégie Vulkan pour les vols libres et les démos. Le défi Rivoli, le parcours du lac et les outils utilisent directement OpenGL. Une fois le vol libre sélectionné, le bouton de décollage indique de nouveau Vulkan si disponible.

![Parcours du lac sous OpenGL en mode Auto, avec une DualSense](lac.png)

Si Vulkan signale un échec avant la première image, le lanceur essaie OpenGL une fois et garde **Auto** pour la suite. La démo Rivoli devient alors un vol libre au départ 17. La caméra verticale reste disponible en ville et passe en FPV au lac. Un retour au menu ou une erreur en cours de vol ne déclenche aucun nouveau décollage.

Les boutons **Vulkan** et **OpenGL** imposent le moteur. Les anciens profils gardent leur sélection. Si Vulkan est imposé et indisponible, choisis **Auto** ou **OpenGL**. Les commandes directes et les benchmarks conservent le moteur demandé.

## Plan a flight

Run `./jouer.sh` from the project root. Press **L** or select **EN**. The first launch builds the game. Choose **Flight** to set your renderer, map, activity, launch site, flight mode and camera. Click a map thumbnail to change location. Click the site name to see the full list. **Space**, **Options** or **Start** launches the selected session once the list is closed.

The shortcuts follow the keyboard or controller you're using. With a list open, **Space**, **Options** or **Start** confirms your selection and keeps the launcher open. **Esc**, **Circle** or **B** cancels it. Adjust sliders with Left and Right, the mouse wheel or by dragging.

With **Auto** on desktop, the first flight uses **Vulkan · Dynamic medium** when available. Steam Deck starts in fullscreen OpenGL. The launch button shows the planned renderer and quality. Each map remembers your last free-flight site.

![Perth in Sport mode with the Chase camera](flight.png)

Use **1** for Explore (GPS and FPV), **2** for Sport (Chase), **3** for Acro (unassisted FPV) or **4** for Demo (Cinema). **Square** on DualSense or **X** on Xbox cycles through presets. You can still adjust your choices before takeoff.

Press **Enter**, **Cross** or **A** during a demo to fly manually. Vulkan starts you at the launch site. OpenGL hands you control mid-flight.

![Sound and music controls in English with Perth at blue hour](audio.png)

| Tab | What to set |
|---|---|
| Flight | Choose one of 19 Paris sites, 6 in Perth or 2 alpine piers. Both renderers offer Chase, FPV and Cinema. Vulkan also offers Top-down at launch. OpenGL adds the Rivoli time trial and the lake course. |
| Graphics | Select a quality preset, temporal AA, fullscreen, flight instruments and FPS. OpenGL also offers render scale, dynamic resolution and vertical sync. Vulkan Dynamic medium targets 60 FPS. |
| Environment | Set lighting, weather and wind. Vulkan Medium and Standard include Christmas lights. Perth gets rain instead of snow. OpenGL offers weather in Paris and requires High for sunlight at the lake. Rivoli suspends wind for the challenge and keeps your free-flight preference. |
| Audio | Adjust master and music volume separately. Choose Adaptive, Constant or Off. Preview up to 15 seconds of the opening track. The four Sport and Acro tracks differ from the four for stabilised flight. |
| Controls | Choose a language, rumble and DualSense triggers. Open the calibration tool to tune sticks and Acro rates. |
| Tools | Open the flight school, workshop, Blackbox, calibration or classic OpenGL menu. The next flight keeps your selected renderer. |

In flight, **C**, **Triangle** or **Y** cycles through the cameras. On Vulkan, use **V**, **L1 + Triangle** or **LB + Y** for the top-down view and back. Switching to OpenGL with Top-down selected starts in FPV.

**Tab** and **Shift + Tab** move between tabs. Use the arrow keys and **Enter** to adjust settings. Gamepad equivalents are the shoulders, D-pad and **A / Cross**. **Y / Triangle** changes language. **F11** toggles fullscreen in the launcher.

**To end a flight and return to launcher settings** in either renderer, press **Esc then B** on the keyboard, **Options then Square** on DualSense or **Start then X** on Xbox. To resume from pause, press **Esc**, **Options** or **Start** again. While paused in Vulkan, **Circle** on DualSense or **B** on Xbox also returns to launcher settings.

**In flight**, the keyboard’s **B** key toggles Sport and GPS, and **Square** or **X** restarts the flight. **R** on the keyboard restarts the flight even when paused.

### Automatic fallback

**Auto** prefers Vulkan for free flight and demos. The Rivoli challenge, lake course and pilot tools open directly in OpenGL. Selecting free flight restores Vulkan when available.

If Vulkan reports a startup failure before the first frame, the launcher tries OpenGL once and keeps **Auto** selected. The Rivoli demo becomes a free flight at site 17. Top-down stays available in cities and switches to FPV at the lake. Leaving a flight or encountering an error after the first frame never triggers another takeoff.

Selecting **Vulkan** or **OpenGL** locks the renderer. Previous profiles keep their original selection. If your profile requires Vulkan and it is unavailable, choose **Auto** or **OpenGL**. Direct commands and benchmarks keep the requested renderer.

## Raccourcis et sauvegarde / Shortcuts and preferences

| Commande / Command | Français | English |
|---|---|---|
| `./jouer.sh` | Lanceur bilingue | Bilingual launcher |
| `./jouer.sh --deck` | Lanceur avec profil Deck | Launcher with Deck profile |
| `./packaging/linux/raccourci.sh` | Ajouter IKAROS au menu Linux de ton compte | Add IKAROS to your Linux applications menu |
| `./packaging/linux/raccourci.sh --local` | Créer IKAROS.desktop dans le dépôt | Create IKAROS.desktop in this checkout |
| `./jouer.sh --opengl` | Menu classique | Classic menu |
| `./jouer.sh --vulkan --medium --perth` | Vol direct à Perth | Direct flight in Perth |

Les raccourcis utilisent le chemin absolu du dépôt. Relance la commande si tu déplaces le dossier. Les options `--remove` et `--remove-local` retirent respectivement le raccourci du menu Linux et celui du dossier. Certains gestionnaires de fichiers demandent d’autoriser le lancement au premier clic.

Les choix du lanceur sont écrits dans `local/launcher.cfg` au lancement du jeu et à la fermeture du menu. Le lanceur retient aussi la dernière caméra choisie quand tu quittes un vol Vulkan. Les autres changements en vol restent temporaires. Les profils de manette, l’atelier, les enregistrements et `flight.cfg` restent séparés. Les commandes de vol directes et les benchmarks ignorent les préférences du lanceur.

Shortcuts use the absolute checkout path. Run the command again after moving the folder. Use `--remove` for the applications menu or `--remove-local` for the project shortcut. The launcher saves settings to `local/launcher.cfg` when you start a session or close the menu. The launcher also remembers the last camera selected when you exit a Vulkan flight. Other in-flight changes are temporary. Direct commands and benchmarks ignore this file.

Vulkan nécessite SDL 3.4 ou plus récent et `glslc` à la compilation. Le sélecteur indique la présence des fichiers compilés. Seul le démarrage du moteur permet de vérifier le pilote. Si la compilation de Vulkan échoue, `./jouer.sh` tente de construire le lanceur et OpenGL seuls.

Vulkan builds require SDL 3.4 or newer and `glslc`. The selector checks the build, and the renderer checks the driver on startup. If the Vulkan build fails, `./jouer.sh` attempts to build the launcher and OpenGL alone.

## Contrôles fonctionnels / Functional checks

Pour tester le menu sur ton bureau, lance `./jouer.sh --menu --check-display`. Le lanceur affiche son premier écran, indique le pilote vidéo SDL, le moteur 2D et la taille de l’image, puis se ferme sans modifier tes préférences. Si tu as rencontré `Window framebuffer support not available`, le lanceur corrigé utilise une texture SDL pour présenter l’image sous Wayland et X11.

Run `./jouer.sh --menu --check-display` to check the launcher on your desktop. It briefly shows the first screen, reports the SDL video driver, 2D renderer and pixel dimensions, then exits without saving preferences. The fix for `Window framebuffer support not available` uses an SDL texture to present the menu on Wayland and X11.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure -R 'launch_|menu_window|menu_display|gpu_pilot'
```

Le test `menu_window` passe par les pilotes SDL factices et une manette virtuelle. Les deux programmes de jeu sont remplacés par des processus de test pour vérifier leurs arguments, la remontée des erreurs et le retour au menu. Les images ci-dessus sont dessinées par le lanceur sur CPU avec les [captures du jeu](../media/). Ces tests ne mesurent aucune performance 3D.

The window test uses SDL dummy drivers, a virtual controller and stand-in child processes. It checks dispatch, failure handling and the return to the launcher. The screenshots use the CPU menu renderer and existing game photos. These checks do not measure 3D performance.
