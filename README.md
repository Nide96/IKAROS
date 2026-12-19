# IKAROS · The First Flight

**Français** · [English](README.en.md) &nbsp; | &nbsp; [Démarrage rapide](#démarrage-rapide) · [FPV & Acro](#fpv-freestyle--acro) · [Steam Deck](#steam-deck) · [Compatibilité Linux](#compatibilité-linux) · [Commandes](#commandes) · [Xbox](#xbox-expérimental) · [Crédits](#crédits-et-licences)

**Simulateur de drone FPV pour Linux** · [0.13.0-rc.1](https://github.com/Nide96/IKAROS/releases/tag/v0.13.0-rc.1) · C++20 · OpenGL · SDL3

Franchis les anneaux du Val d’Or, passe sous la passerelle d’Elizabeth Quay à Perth ou longe la Seine jusqu’au Louvre. Les trois cartes se jouent hors ligne, au clavier ou à la manette. Le simulateur est expérimental, en particulier la carte de Paris.

<p align="center">
  <a href="https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/ikaros-tour.mp4">
    <picture>
      <source media="(prefers-reduced-motion: no-preference)" srcset="https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/perth-fpv.webp">
      <img src="docs/media/perth-blue-hour.jpg" width="100%" alt="Passage en FPV au ras de la Swan sous la passerelle éclairée d’Elizabeth Quay à Perth. Ouvrir le film des trois cartes.">
    </picture>
  </a>
</p>

**[▶ Film des trois cartes · 2 min](https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/ikaros-tour.mp4)** · MP4, 540p, 30 images/s, 9,9 Mo · [Capture de couverture en Full HD](docs/media/perth-blue-hour.jpg)

### Trois cartes en images

| [Val d’Or](#le-premier-quart-dheure) | [Perth](#voler-à-perth) | [Paris](#voler-à-paris) |
|:---:|:---:|:---:|
| [![Drone en vue rapprochée au-dessus du lac de montagne](docs/media/val-d-or.jpg)](docs/media/val-d-or.jpg) | [![Vue aérienne de la baie et des tours de Perth](docs/media/perth-skyline.jpg)](docs/media/perth-skyline.jpg) | [![Vol entre les jets des fontaines du Trocadéro face à la tour Eiffel](docs/media/paris-trocadero.jpg)](docs/media/paris-trocadero.jpg) |
| [![Slalom dans les anneaux au-dessus du lac](docs/media/val-d-or-gates.jpg)](docs/media/val-d-or-gates.jpg) | [![Reflets des arches d’Elizabeth Quay sur la Swan](docs/media/perth-elizabeth-quay.jpg)](docs/media/perth-elizabeth-quay.jpg) | [![Descente en virage le long de la tour Eiffel à l’heure bleue](docs/media/paris-eiffel.jpg)](docs/media/paris-eiffel.jpg) |
| École de pilotage et slalom | 113 km² et 6 départs | 50,27 km² et 19 départs |

Clique sur une capture pour l’ouvrir en 1920 × 1080. Le film suit 18 séquences de jeu, du survol du lac au dernier plongeon. Les vols sont scriptés et le rendu original a été calculé image par image sur une Radeon 780M. [Reproduire le film en 1080p60](#filmer-les-trois-cartes) · [Musique et sources des cartes](CREDITS.md)

## Démarrage rapide

### Jouer sans compiler

Choisis **un seul paquet** de la préversion 0.13.0-rc.1 pour Linux x86-64. Les deux incluent le Val d’Or, Perth, Paris et les polices. Le pilote graphique doit fournir OpenGL 3.3 et EGL.

| Téléchargement | Prérequis |
|---|---|
| [AppImage · 471 Mio](https://github.com/Nide96/IKAROS/releases/download/v0.13.0-rc.1/IKAROS-0.13.0-rc.1-x86_64.AppImage) | glibc 2.36 et libstdc++ de GCC 12 ou versions ultérieures. [Installation sur Steam Deck](#steam-deck) |
| [Flatpak · 455 Mio](https://github.com/Nide96/IKAROS/releases/download/v0.13.0-rc.1/IKAROS-0.13.0-rc.1-x86_64.flatpak) | Flatpak 1.16 ou plus récent avec Flathub configuré |

Télécharge [SHA256SUMS](https://github.com/Nide96/IKAROS/releases/download/v0.13.0-rc.1/SHA256SUMS) dans le même dossier que le paquet. Ouvre un terminal dans ce dossier et vérifie que le nom du fichier choisi est suivi de **OK**.

```bash
LC_ALL=C sha256sum --check --ignore-missing SHA256SUMS
```

**AppImage** · Rends le fichier exécutable et lance un vol à Paris.

```bash
chmod +x IKAROS-0.13.0-rc.1-x86_64.AppImage
./IKAROS-0.13.0-rc.1-x86_64.AppImage --paris
```

Sans FUSE, ajoute `--appimage-extract-and-run` avant `--paris`. Retire `--paris` pour ouvrir le menu.

**Flatpak** · La première installation peut télécharger la plateforme Freedesktop 25.08. Le jeu reste hors ligne et l’instructeur HTTP local est désactivé dans ce format.

```bash
flatpak install --user --bundle IKAROS-0.13.0-rc.1-x86_64.flatpak
flatpak run io.github.Nide96.IKAROS
```

L’option `--diagnostic` affiche le pilote SDL, le GPU et la qualité retenue. `--check-maps` enregistre quatre captures de contrôle. Les données utilisateur sont sous `$XDG_DATA_HOME/ikaros` (par défaut `~/.local/share/ikaros`) pour l’AppImage et `~/.var/app/io.github.Nide96.IKAROS/data/ikaros` pour le Flatpak. Les sauvegardes du projet source restent dans son dossier. [Fabrication et vérification des paquets](packaging/linux/README.md)

### Steam Deck

**Le pilotage est prévu avec les deux sticks intégrés, sans manette externe.** Le support reste expérimental. Les [tests SDL](tests/xbox.cpp) simulent une manette Xbox avec le profil Deck. Il reste à vérifier Steam Input, les performances et la sortie de veille sur une vraie console.

1. En mode Bureau, enregistre l’[AppImage](#jouer-sans-compiler) dans un dossier permanent. Vérifie son empreinte et rends-la exécutable avec la commande `chmod` ci-dessus.
2. Dans Steam, ouvre [Jeux → Ajouter un jeu non Steam à ma bibliothèque](https://help.steampowered.com/fr/faqs/view/4B8B-9697-2338-40EC). Clique sur **Parcourir**, sélectionne l’AppImage et ajoute-la. Le jeu est natif Linux. Laisse la compatibilité Proton désactivée.
3. Reviens en mode Jeu. Pour IKAROS, choisis le modèle **Manette** dans Steam Input. Lance le jeu et ouvre **Manette et réglages**. Vérifie que chaque stick et chaque gâchette réagissent, puis relâche-les avant de décoller.

| Pilotage en GPS ou Sport | Commande sur le Deck | Indication en jeu |
|---|---|---|
| Monter ou descendre | Stick gauche, haut / bas | Stick gauche vertical |
| Pivoter sur place | Stick gauche, gauche / droite | Stick gauche horizontal |
| Avancer ou reculer | Stick droit, haut / bas | Stick droit vertical |
| Se déplacer latéralement | Stick droit, gauche / droite | Stick droit horizontal |
| Passer en Sport ou revenir en GPS | Maintenir L1 et appuyer sur le haut de la croix directionnelle | LB + Haut |
| Freiner | Maintenir R2 à fond | RT |
| Descendre en douceur | Maintenir L2 avec le stick gauche au neutre | LT |
| Changer de caméra, dont la vue FPV | Y | Y |
| Ouvrir le mode Photo en vol | R1 | RB |

Au premier lancement sur Deck, le jeu vise 1280 × 800 en plein écran avec le profil **Équilibré** et une résolution adaptative. Si le profil manque, place `--deck` en tête des options de lancement de Steam, par exemple `--deck --paris`. Si les sticks ne répondent pas, vérifie le modèle Steam Input. L’option `--deck` seule ne crée aucune manette.

### Compatibilité Linux

Les [tests de la préversion 0.13.0-rc.1](https://github.com/Nide96/IKAROS/actions/runs/50508494392) utilisent le rendu logiciel de Mesa. Le contrôle des cartes vérifie le rendu du menu, du Val d’Or, de Perth et de Paris. Ces essais ne mesurent pas les FPS sur GPU.

| Environnement x86-64 | Vérifications réussies |
|---|---|
| Debian 12 | Compilation, 16 tests CTest, lancement de l’AppImage sans FUSE et rendu des trois cartes |
| Debian 13, Ubuntu 24.04, Fedora 43 | Lancement et rendu des trois cartes avec l’AppImage extraite dans un conteneur par distribution |
| Ubuntu 24.04 | Ouverture d’une fenêtre SDL sous X11 (Xvfb) et Wayland (Weston sans écran) |
| CachyOS | Essai local de l’AppImage publiée sans FUSE, lancement et rendu des trois cartes |
| Flatpak, Freedesktop 25.08 | Installation, lancement et rendu des trois cartes dans le bac à sable |

### Compiler le jeu

Sur Linux x86-64, installer les [dépendances de compilation](#lancer-le-jeu), puis lancer depuis un terminal.

```bash
git clone --depth 1 https://github.com/Nide96/IKAROS.git
cd IKAROS
./jouer.sh
```

Le premier lancement reconstitue les grandes cartes depuis `assets/parts/` et vérifie leur intégrité avec SHA-256. Prévoir environ 2 Go d’espace libre pour le dépôt, les données assemblées et la compilation. Git LFS, Blender et le téléchargement des sources géographiques sont inutiles pour jouer.

Pour retrouver la vue de couverture, lance `./jouer.sh --perth 2 100`. Avec le profil Élevé, appuie sur **L** pour passer à l’heure bleue, **C** pour la vue FPV et **Espace** pour décoller. Pour démarrer sur la Seine, lance `./jouer.sh --paris`.

Le moteur simule le vol à **480 Hz**. Choisis l’un des [cinq modes de pilotage](#modes), change de caméra en vol et retrouve ta trajectoire dans la [Blackbox](#second-wind).

[Menu principal](docs/v14/menu.png) · [Vidéo des collisions](docs/v13/collisions.mp4) · [Essais et mesures](#essais-et-mesures) · [Journal du projet](docs/JOURNAL.md)

## Xbox expérimental

Les manettes identifiées par SDL3 comme Xbox 360 ou Xbox One, y compris les modèles Series reconnus dans cette famille, activent automatiquement les indications Xbox. Le jeu utilise la première manette compatible. En cas de déconnexion pendant le pilotage, il se met en pause. Après connexion, relâcher les sticks et les deux gâchettes avant de reprendre.

Dans **Manette et réglages**, vérifier les sticks, LT et RT. **X** lance la calibration, **A** valide et **Y** teste les vibrations si SDL les propose. **RB** remplace le clic du pavé tactile pour la photo, y compris pendant une collision. En pause, **RB** ouvre les réglages. En relecture, **A** suspend ou reprend la lecture et **B** la ferme.

Les essais automatisés utilisent trois périphériques virtuels SDL et un témoin générique. Les liaisons USB et Bluetooth, le ressenti des vibrations et les variantes de pilotes restent à confirmer sur de vraies manettes. Les gâchettes adaptatives restent réservées à la DualSense.

[Voir les réglages Xbox](docs/v14/xbox.png)

## Crédits et licences

IKAROS est le quatrième challenge de [Nide96](https://github.com/Nide96) avec Astra 6.3, développé avec l’aide de Codex. Le code original est sous [licence MIT](LICENSE). Les modèles, photographies, textures et bases géographiques gardent leurs conditions propres. Consulter les [crédits complets](CREDITS.md) avant de les redistribuer.

- **Paris** · © IGN, © Immergis pour la Ville de Paris via Panoramax IGN, Licence Ouverte 2.0. Données de la Ville de Paris et © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), ODbL 1.0. Modèles © 2026 Codriver / 9570-6198 Québec inc., CC BY 4.0. [Notice de Paris](assets/paris/NOTICE.txt).
- **Perth** · [Perth Synthetic Reality](https://github.com/elcronos/perth-synthetic-reality) par elcronos et ses contributeurs. Base adaptée © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), ODbL 1.0. Sources complémentaires de la City of Perth, de Microsoft, de Copernicus et de Poly Haven. [Notice de Perth](assets/perth/NOTICE.txt).
- **Musique du film** · Edvard Grieg, *Dans l’antre du roi de la montagne*, Peer Gynt, suite n° 1, op. 46, IV. [Adaptation instrumentale pour IKAROS](tools/grieg.py) d’après la partition pour piano du domaine public, édition Peters, cotage 9563.

## Vol libre

À Paris, à Perth et dans le Val d’Or, le drone garde sa puissance quelle que soit la durée du vol. Le chrono et la distance parcourue remplacent la jauge de batterie. La Blackbox conserve la consommation théorique et les 36 000 derniers échantillons, soit environ 20 minutes de relecture. Le premier parcours et les exercices conservent la décharge, la température et la chute de tension sous charge.

Le drone freine en arrivant au bord de la carte ou au plafond. On peut longer la limite et faire demi-tour. Le disque de Paris fait 4 km de rayon autour du centre de la carte, décalé à l’est du pont d’Iéna. La distance parcourue peut donc largement dépasser 4 km. Il n’y a pas de coupure radio liée à la distance. Les collisions, les immersions et la pause en cas de perte de focus restent actives.

## Voler à Paris

Lancer `./jouer.sh --paris` ou sélectionner **04 · Paris / La Seine**. Le disque de vol couvre **50,27 km²** autour de la Seine, du Trocadéro au centre de Paris. Les 19 départs donnent notamment accès au Louvre, à Notre-Dame, au Sacré-Cœur et au toit de la tour Montparnasse. La carte fonctionne hors ligne.

Pour rejoindre **Beaugrenelle**, lancer `./jouer.sh --paris 2 100 5` depuis l’île aux Cygnes et se tourner vers la rive bordée de tours. [Comparer les façades du Front de Seine](docs/v12/comparatif.html) et [consulter les mesures du mode Sport](docs/v12/README.md).

Pour survoler **la fontaine de Varsovie**, lancer `./jouer.sh --paris 2 100 2` et décoller avec **Espace**. Depuis le Trocadéro, viser la tour Eiffel. Les jets sont traversables, l’eau des bassins et les margelles arrêtent le vol. Le départ **8** donne accès aux deux fontaines de la Concorde.

Pour voler devant les arcades des Tuileries, lancer `./jouer.sh --paris 2 100 17`. Les étages de 58 immeubles rue de Rivoli et rue du Louvre reprennent les photos d’Immergis pour la Ville de Paris diffusées par Panoramax IGN. Ailleurs, le jeu adapte les façades aux informations disponibles dans la BD TOPO. Les galeries de Rivoli sont ouvertes au vol. Attention aux piliers.

**Les toits de Paris** · Au départ 17, monte à 35 m au-dessus de la Seine pour longer les corniches, puis tourne à droite vers la colonne Vendôme. Dans le secteur de Rivoli, du Louvre et de Châtelet, 4 001 toitures reprennent les pentes mesurées à partir du LiDAR HD de l’IGN. Le drone peut se poser sur les parties dégagées de faible pente. Les combles et les ornements restent approximatifs. [Voir les captures avant/après et les mesures](docs/v15/README.md) · [Comparatif interactif à ouvrir en local](docs/v15/comparatif.html)

- **C** puis **Entrée** lance la démonstration en FPV. Sur DualSense, utiliser **Triangle** puis **Croix**. Une nouvelle pression sur **Entrée** ou **Croix** rend les commandes au pilote.
- **Espace** permet de décoller manuellement pour le contre-la-montre. Passer les 37 balises sous les deux arches d’Iéna et revenir se poser sur le H. **G** masque le guidage.
- **N** ou **L1 + droite** avant le décollage fait défiler les sites. Choisir **10** pour la pyramide du Louvre, **17** pour Rivoli face aux Tuileries, **18** pour la rue du Louvre ou **19** pour Rivoli côté Châtelet. **B** active le mode Sport. **L** change l’éclairage en qualité Élevé.
- **F9** affiche les FPS. `./jouer.sh --benchmark-rivoli 2 100 1` mesure 30 secondes au ras des immeubles. `./jouer.sh --benchmark-paris 2 100 1` conserve le parcours d’Iéna.

[Avant et après au Trocadéro et à la Concorde](docs/v11/comparatif.html) · [Vérifications du rendu et du scintillement](docs/v11/README.md) · [Comparer les façades](docs/v10/comparatif.html) · [Préparation des façades](docs/v10/README.md) · [Monuments et circuit de la Seine](docs/v09/README.md) · [Crédits](assets/paris/NOTICE.txt)

## Voler à Perth

Sur la Radeon 780M à 1 920 × 1 200, Perth utilise le profil **Élevé à 100 %** et la lumière **Soleil**. Passer en plein écran avec **F11** pour exploiter les 1 920 × 1 200 de la dalle. À cette échelle, le jeu calcule le reflet de la ville à la même définition que l’image. Le profil inclut le MSAA jusqu’à 4×, les ombres de contact, les vitrages et les arbres détaillés. Le choix explicite d’un profil au lancement ou dans les réglages a priorité.

Sélectionner **03 · Perth / Elizabeth Quay**. Le pont blanc est devant le ponton. Le décollage est manuel par défaut. Le simulateur charge le secteur local au premier affichage de Perth. Il n’a besoin d’aucun téléchargement au lancement.

```bash
./jouer.sh --perth
```

- **L** ou **L1 + flèche gauche** fait défiler Soleil → Heure bleue → Classique en profil Élevé. Pour voir le pont illuminé dès le départ, appuie une fois. Sur la manette, maintiens L1, appuie à gauche sur la croix directionnelle, puis relâche les deux. [Comparer les ambiances](docs/v07/comparatif.html).
- **N** ou **L1 + flèche droite** avant de décoller fait défiler six départs. Essaie **03 · Terrasse Est** pour voir les tours du centre ou **06 · Horizon Est** pour démarrer à 5,24 km du pont. La démonstration et la réinitialisation reviennent à Elizabeth Quay.
- **Espace** ou stick gauche vers le haut pour décoller en GPS. Viser 2 m au-dessus de la Swan. Le cercle or marque la prochaine balise, les points turquoise indiquent la sortie du virage. La route suit un huit de 37 balises sous le pont. Après la dernière, revenir sur le H. Le barème réserve 900 points au huit et 100 au posé.
- **B** ou **L1 + flèche haut** active le [mode Sport](#mode-sport) en pilotage manuel. Répéter pour revenir en GPS. Relâcher L1 après la bascule pour sortir du mode précision.
- **Entrée** ou **Croix** au départ lance la démonstration. Appuyer à nouveau pour piloter immédiatement. Le pilote automatique utilise les quatre axes de commande. Les vols assistés sont marqués dans la Blackbox.
- **G** masque ou réaffiche le guidage. On peut explorer librement dans un rayon de 6 km autour du pont, jusqu’à 1 500 m au-dessus de la Swan. Les escales sur les toits, les pelouses et les quais conservent les balises déjà franchies.
- **C** ou **Triangle** alterne poursuite, FPV et cinéma. **R** ou **Carré** ramène au départ. **X** ou **L3** termine le vol. **J** ouvre la Blackbox au bilan. **P** lance la relecture.
- **F9**, **Fn + F9**, **I** ou **R3** affiche les FPS. **Maj + I** affiche la courbe sur 240 images avec le repère à 40 ms. **F7** active ou coupe l’échelle adaptative de Perth, activée au lancement. Le réglage de la vallée reste indépendant.

Le [guide de Perth 0.4.0](docs/v04/README.md) présente la zone de 113 km², les six sites, les voitures animées et les limites des données. Le relief et les bâtiments des quartiers extérieurs se chargent localement pendant le vol. Une courte pause peut survenir lors du passage à un site éloigné. Les alertes s’affichent à moins de 180 m de la limite horizontale ou à moins de 80 m du plafond en poursuite, FPV et vue verticale.

### Faire escale sur un toit ou une pelouse

En GPS, essaie la pelouse près du pont, à environ 75 m sur la droite du ponton et légèrement en avant. Monte d’abord à une trentaine de mètres pour passer au-dessus des obstacles. Relâche le stick droit pour freiner, puis centre le stick gauche.

1. **V** ou **L1 + Triangle** ouvre la vue verticale. Le nez du drone pointe vers le haut de l’écran. **V**, **C** ou **Triangle** rétablit la caméra précédente.
2. Surveille la distance sous les patins, au centre en bas. **ALT. SWAN** à droite reste l’altitude du drone au-dessus de la rivière. Vise **APPUI STABLE** en turquoise et garde de la marge autour des hélices.
3. En GPS, Sport ou Altitude, maintiens **L2** avec le stick gauche centré, ou **Maj gauche + Ctrl** au clavier, jusqu’à **POSÉ**. Les moteurs se coupent.
4. Relâche la commande de descente. Pousse le stick gauche vers le haut ou appuie sur **Espace** pour redécoller sur place. **Carré** ou **R** ramène au ponton et réinitialise le vol.

Le sol doit soutenir les quatre patins sur une pente de 10° au maximum. Une arrivée trop rapide, un rebord ou une façade peuvent toujours provoquer un choc. En Élevé, le souffle couche les brins d’herbe à proximité. Consulte les [captures, limites et essais de la version 0.3.1](docs/v031/README.md).

### Choisir le niveau de détail

En **Soleil** et à l’**Heure bleue**, la Swan reflète les tours, les lumières du quai et le drone visible. Les vitrages, le métal et les zones humides de la chaussée peuvent refléter ce que la caméra voit. Le choix de lumière reste actif pendant la session, y compris en photo et en relecture. **Classique** retrouve le rendu précédent, avec un reflet à 1 440 × 900 pour un écran de 1 920 × 1 200 à 100 %. Éco et Équilibré gardent leur rendu habituel. Voir les [captures et les limites techniques](docs/v07/README.md).

**Y** permet de comparer les textures simples et détaillées pendant le vol à Perth. Les profils Équilibré et Élevé démarrent avec les nouveaux matériaux. Le profil Éco conserve le rendu simple. Le choix reste valable pendant la session. Pour voir le détail des toitures et des vitrages, essaie **05 · Toit Nord** ou **06 · Horizon Est**. Ouvre le [comparatif local](docs/v05/comparatif.html) ou consulte les [captures et les limites de la version 0.5.0](docs/v05/README.md).

En Élevé, **U** passe de 100 % à 125 % et inversement. Essaie la touche depuis le ponton. La première activation charge une texture de sol supplémentaire et compile le programme de rendu. Pour l’activer dès le départ, utilise `./jouer.sh --perth 2 125`.

En plein écran à 1 920 × 1 200, le réglage à 125 % calcule l’image et les reflets à 2 400 × 1 500. Il améliore le détail du sol, la végétation au loin et la diffusion de la lumière entre les tours. La vue finale conserve la définition de l’écran. Si la résolution adaptative descend à 100 % ou moins, le moteur repasse au rendu natif ou réduit. **Maj + I** affiche le pourcentage effectif.

### Mesurer le chargement des quartiers

```bash
./jouer.sh --benchmark-metro 2 100
python3 -B tools/analyse_perth.py
```

La caméra parcourt 4,5 km vers l’est en 30 secondes. Le profil de rendu est fixe. Le trajet accéléré met à l’épreuve les transferts de géométrie et les mises à jour des ombres. Les rapports portent la mention IKS1. Les deux parties Est 1 et Est 2 couvrent respectivement les 22 premières et les 8 dernières secondes.

### Vérifier les 25 FPS sur la machine de jeu

```bash
./jouer.sh --benchmark-perth 2 100
./jouer.sh --benchmark-perth 2 125
```

Le dernier argument facultatif après le pourcentage règle la lumière pour les deux parcours de Perth. Utiliser `0` pour Classique, `1` pour Soleil par défaut ou `2` pour Heure bleue. Par exemple, `./jouer.sh --benchmark-perth 2 100 2` mesure le passage sous le pont à l’heure bleue. Le rapport indique la variante réellement utilisée dans le champ `Lighting`.

Ce test graphique de 30 secondes utilise une caméra pilotée par le programme, en plein écran sur le bureau local. Il mesure un passage bas et un survol de la ville à échelle fixe, après préchauffage. La mesure recommence après une perte de focus ou un changement de taille. Échap annule. Le terminal et les fichiers `runs/benchmark-perth-*.txt` et `.csv` donnent le GPU, la résolution réelle, la moyenne, le 1 % bas, la pire image et le nombre d’images dépassant 40 ms. Pour valider le seuil strict sur le parcours, ce dernier nombre doit être nul. Le test ne mesure ni la latence manette-écran ni tous les trajets possibles.

Une vue du jeu est sauvegardée dans `captures/perth-test-*.png` pendant le préchauffage. Si le pilote fournit un chronomètre OpenGL, la colonne `gl_ms` isole le temps des commandes de rendu. Lancer `python3 -B tools/analyse_perth.py` pour contrôler les données de la dernière mesure et séparer les deux passages. La colonne `ms` reste la référence pour comparer au seuil de 40 ms.

Si les temps dépassent régulièrement 40 ms, essayer `./jouer.sh --perth 1 85` pour le profil Équilibré, puis `./jouer.sh --perth 0 67` pour le profil Éco. En vol, toutes les 15 images, trois durées supérieures à 35 ms font baisser l’échelle de 5 points, dix de 10 points. Six groupes rapides permettent de récupérer 2,5 points. Le HUD reste natif. La définition interne ne descend pas sous 50 %.

Données © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright). Base adaptée de [Perth Synthetic Reality](https://github.com/elcronos/perth-synthetic-reality), sous ODbL 1.0. Voir les [attributions](assets/perth/NOTICE.txt) et la [fiche technique et les résultats](docs/v03/README.md).

## Quand le drone heurte un obstacle

Sur les trois cartes, un choc solide déclenche une séquence de **1,45 s** avant le bilan. L’angle du contact, la vitesse, le régime des hélices et la masse influencent le rebond, la rotation et les projections. En vue extérieure, la caméra suit le châssis. En FPV, les impacts les plus violents fissurent la protection de l’objectif pour la durée de la séquence. Si le drone retombe dans l’eau pendant ce délai, l’immersion prend le relais.

**R** ou **Carré** relance le vol tout de suite. **Entrée** ou **Croix** passe au bilan. **C** ou **Triangle** change la caméra. **O** ou le pavé tactile fige la scène pour la photographier. **P** ou **Create** ouvre la relecture. **J** ou **L1** ouvre la Blackbox.

La Blackbox des nouveaux vols mémorise la normale de la surface et le régime juste avant la coupure. La relecture reconstruit le mouvement après le choc. Le temps de vol, la consommation et les dégâts s’arrêtent au premier contact. Les anciens journaux sans ces informations s’arrêtent au choc solide comme auparavant.

[Voir le choc à Beaugrenelle en FPV et au ralenti, puis le rebond sur un anneau au-dessus du lac](docs/v13/collisions.mp4) · [Crédits des images et de la carte de Paris](CREDITS.md)

## Quand le drone touche le lac

Le premier contact coupe la poussée et fige le temps de vol. Pendant les 2,2 secondes qui suivent, le châssis freine et s’enfonce. Les hélices ralentissent. La vue extérieure suit les gerbes et les ondes. En FPV, la ligne d’eau traverse la lentille, le son s’étouffe et le jeu affiche « IMMERSION ». Le bilan distingue la descente de la vitesse horizontale.

Utiliser **C** ou **Triangle** pour changer de caméra, **O** ou le pavé tactile pour figer l’action, **Entrée** ou **Croix** pour passer au bilan et **R** ou **Carré** pour repartir. **Retour arrière** reprend en pause jusqu’à cinq secondes avant l’impact si le vol le permet. La reprise est assistée.

Les anciens vols terminés par « Amerrissage » sont compatibles. Dans la Blackbox (**J** depuis le menu), sélectionner le vol avec Haut ou Bas, puis **P**. Le jeu reconstitue la séquence à partir du dernier état enregistré. Les 2,2 secondes supplémentaires appartiennent à la relecture. Le CSV, le temps de vol et les scores s’arrêtent au contact.

## Photographier le Val d’Or, Perth et Paris

En vol, en démonstration ou pendant une relecture, appuyer sur **O** ou **F8**. La simulation et le soleil s’arrêtent. Le cadrage se fait à la résolution de la fenêtre. La capture PNG exclut la grille, les instruments, le fantôme et la trajectoire. Le profil de vol retrouve son échelle précédente à la sortie. Le mode Photo est désactivé pendant une mesure de performances.

| Commande photo | Clavier et souris | DualSense | Xbox expérimental | [Steam Deck](#steam-deck) expérimental |
|---|---|---|---|---|
| Ouvrir ou fermer | O ou F8 | Clic du pavé tactile | RB | R1 |
| Tourner autour du drone | Glisser avec le bouton gauche ou utiliser les flèches | Stick droit | Stick droit | Stick droit |
| Se rapprocher et s’éloigner | Molette ou Page haut et Page bas | Stick gauche vertical | Stick gauche vertical | Stick gauche vertical |
| Parcours entier, drone seul, paysage | V | Carré | X | X |
| Val d’Or, heure du vol, 05 h 47, 06 h 20, 07 h 00 | T | Triangle | Y | Y |
| Perth en Élevé, Soleil, Heure bleue, Classique | T ou L | Triangle ou L1 + flèche gauche | Y ou LB + flèche gauche | Y ou L1 + flèche gauche |
| Grille et indications | H | Gauche | Gauche | Gauche |
| Mise au point sur le drone, hors profil Éco | C | Droite | Droite | Droite |
| Enregistrer dans `captures/` | Entrée ou F12 | Croix | A | A |
| Revenir au même instant du vol | Échap | Rond | B | B |

Les deux chalets sur pilotis sont des obstacles. La plateforme turquoise reste le point d’arrivée. La lumière des fenêtres, les reflets des crêtes et les sillages au pied des anneaux aident à lire les distances. Le profil Équilibré conserve la brume volumétrique. Élevé ajoute la diffusion des hautes lumières, les rayons de soleil calculés au quart de la résolution par axe et les ombres filtrées des anneaux, pontons, sapins et chalets sur le lac. Le feuillage et les matériaux en bois sont plus détaillés dans ce profil. Le mode Paysage de la caméra photo cache le drone et les éléments du parcours uniquement pendant le cadrage.

## Second Wind

La **Blackbox** relit les vols antérieurs. Depuis le menu, appuyer sur J, choisir un vol avec Haut et Bas ou la molette, puis cliquer sur un instant de la courbe. Les trois grandeurs sont chacune rapportées à leur propre maximum, avec les valeurs physiques sous le graphe. Les repères verticaux correspondent aux anneaux. La ligne or dessine un itinéraire de référence et le tracé vert indique la trajectoire effectivement parcourue. Les écarts aux anneaux sont interpolés entre les échantillons, à distinguer du score calculé à chaque pas de simulation.

**P** lance le replay trois secondes avant le point sélectionné. Les commandes apparaissent en bas au format Mode 2. Essayer Haut et Bas pour la vitesse de 0,25× à 2×, Espace pour arrêter ou repartir à 1× et C pour la caméra. En vol, le meilleur parcours réussi sans assistance apparaît en turquoise. Le fantôme suit le temps écoulé depuis le décollage. Un record n’est enregistré qu’après un atterrissage réussi.

**N** lance la leçon proposée. Un passage trop excentré déclenche une répétition 13 m avant l’anneau en reprenant le décalage constaté. L’objectif est de ramener l’écart à 65 % du précédent, entre 0,55 et 1,70 m. Un contact brutal déclenche un exercice de posé sous 1 m/s. La touche R permet de réessayer cet exercice. Les répétitions assistées ne modifient aucun record.

**Tab** ouvre l’atelier depuis l’accueil ou la pause. Utiliser Haut et Bas pour parcourir les paramètres, puis Gauche et Droite pour les modifier. Le profil, les neuf gains PID, la masse de la batterie et la température prennent effet au prochain départ manuel. Les réglages sont conservés dans `local/atelier.cfg` à la sortie de l’atelier. R restaure le châssis sélectionné et répare les hélices. La conservation des dégâts au prochain départ en vol libre est facultative. Le soleil progresse de 05 h 47 à 07 h 00 en 7 min 18 s de vol à partir du réglage initial.

Après un choc à l’école, la reprise automatique remonte jusqu’à cinq secondes dans le passé et attend une validation en pause. L’instantané contient les régulateurs, le vent, la batterie, les moteurs et la progression. Le vol original reste dans `runs/`. Une reprise est marquée assistée. Au bilan, J permet de garder le choc à l’écran pour l’analyser avant la reprise. La touche Retour arrière restaure un instantané disponible hors école également.

## Lancer le jeu

Pour l’AppImage ou le Flatpak, suis les [instructions de lancement du paquet](#jouer-sans-compiler). Depuis les sources, lance `./jouer.sh` à la racine du dépôt. Le script compile le jeu dans `build/` au premier lancement. Pour forcer la recompilation après une modification, lance `IKAROS_REBUILD=1 ./jouer.sh`.

Le jeu fonctionne hors ligne. Il ne demande ni compte ni accès administrateur. Les bibliothèques liées dynamiquement sont SDL3 (3.2 ou ultérieure), libepoxy, EGL, FreeType, libpng, libjpeg-turbo, zlib, libcurl et json-c. Il faut OpenGL 3.3. Les polices Open Sans et Fira Code sont incluses. La compilation utilise aussi GCC ou Clang avec C++20, GLM, pkg-config, CMake 3.20 ou plus récent et Ninja. Ces dépendances étaient présentes sur le ThinkPad de développement. FFmpeg ne sert qu’à l’export vidéo.

## Le premier quart d’heure

1. Lance **Vol de démonstration**. Change de caméra avec C ou Triangle. Appuie sur Entrée ou Croix en plein vol pour prendre les commandes. Sur Xbox, utilise Y pour la caméra et A pour prendre les commandes. Le bandeau passe à **PILOTAGE MANUEL** et deux cadrans montrent les commandes. Si « Relâche les sticks » apparaît, les laisser revenir au neutre. Il est aussi possible de cliquer sur la consigne. Les commandes de la démonstration entrent dans le même contrôleur de vol que les tiennes.
2. Ouvre **École de pilotage**. La première leçon demande de monter à 6 m puis de se reposer sur le ponton. La deuxième vise un vol stationnaire à 7 m au-dessus du lac. Le ponton culmine déjà à 3 m.
3. En **Premier vol**, franchis les trois cercles du côté du départ vers l’arrivée. Essaie de faire passer le drone par le losange. Après le troisième anneau, aligne le H du petit radar avec la flèche. Ralentis avant de descendre.
4. Appuie sur P en pause ou au bilan pour revoir la trajectoire. Les flèches gauche et droite déplacent la lecture de trois secondes. Appuie sur **Échap** pour quitter la relecture puis sur **R** pour recommencer le vol.

Le contact doit se faire à 1,65 m/s de descente maximum, avec une vitesse horizontale de 2,25 m/s maximum et une inclinaison inférieure à environ 29°. Le parcours vaut 1 000 points. Chaque anneau peut en rapporter 230 selon le centrage, la douceur du contact 210 et la précision sur le ponton 100.

## Commandes

Sur Steam Deck, le jeu affiche les noms des boutons Xbox. Lis la dernière colonne pour trouver la touche physique. **LB/RB** correspondent à **L1/R1**, **LT/RT** à **L2/R2** et **LS/RS** au clic des sticks **L3/R3**.

| Action | AZERTY | Mode 2 DualSense | Xbox expérimental | [Steam Deck](#steam-deck) expérimental |
|---|---|---|---|---|
| Menu | Flèches, Entrée, Échap | Croix directionnelle, Croix, Rond | Croix directionnelle, A, B | Croix directionnelle, A, B |
| Gaz ou montée et descente | Espace, Ctrl | Stick gauche vertical | Stick gauche vertical | Stick gauche vertical |
| Lacet | A, E | Stick gauche horizontal | Stick gauche horizontal | Stick gauche horizontal |
| Tangage | Z, S ou flèches verticales | Stick droit vertical | Stick droit vertical | Stick droit vertical |
| Roulis | Q, D ou flèches horizontales | Stick droit horizontal | Stick droit horizontal | Stick droit horizontal |
| Précision | Maj gauche | L1 | LB | L1 |
| Sport / retour GPS en vol manuel | B | L1 + flèche haut | LB + flèche haut | L1 + flèche haut |
| Freiner en GPS ou Sport | Relâcher la direction | Centrer le stick droit ou maintenir R2 à fond | Centrer le stick droit ou maintenir RT à fond | Centrer le stick droit ou maintenir R2 à fond |
| Descente douce en GPS, Sport ou Altitude | Maj gauche et Ctrl | L2 avec les gaz au neutre | LT avec les gaz au neutre | L2 avec les gaz au neutre |
| Poursuite, FPV, cinéma | C | Triangle | Y | Y |
| Départ suivant en ville, avant le décollage | N | L1 + flèche droite | LB + flèche droite | L1 + flèche droite |
| Vue verticale en ville | V | L1 + Triangle | LB + Y | L1 + Y |
| Textures en ville en Équilibré ou Élevé | Y | Clavier | Clavier | Clavier |
| Éclairage en Élevé, en vol ou en relecture | L | L1 + flèche gauche | LB + flèche gauche | L1 + flèche gauche |
| Orientation de la vue FPV |  | Pavé tactile ou R1 et gyroscope | Non disponible | Non disponible |
| [Mode de vol suivant](#modes) | F | Croix directionnelle droite | Croix directionnelle droite | Croix directionnelle droite |
| Vent | T | Bas | Bas | Bas |
| Afficher le HUD | H | Gauche | Gauche | Gauche |
| Télémétrie | F2 | Haut | Haut | Haut |
| Pause | Échap | Options | Menu | Menu |
| Recommencer | R | Carré en vol | X en vol | X en vol |
| Terminer le vol libre | X | L3 | LS | L3 |
| Relecture en pause, pendant la collision ou au bilan | P | Create | Affichage | Affichage |
| Retour au menu en pause | B | Carré | X | X |
| Guide | F1 | Create en vol | Affichage en vol | Affichage en vol |
| Réglages | K dans le menu ou la pause | R1 en pause | RB en pause | R1 en pause |
| Afficher ou masquer les FPS et le temps moyen par image | F9, I ou F3 | R3 | RS | R3 |
| Graphique de temps de trame | Maj + F9 ou Maj + I | | Clavier | Clavier |
| Mesure automatique depuis le menu | F10 | | Clavier | Clavier |
| Atelier depuis le menu | Tab | L1 | LB | L1 |
| Blackbox au bilan, pendant la collision ou en pause | J | L1 | LB | L1 |
| Relecture depuis la Blackbox | P ou Entrée | Croix | A | A |
| Exercice conseillé depuis la Blackbox | N | Carré | X | X |
| Demander un conseil à Qwen4 | Q dans la Blackbox | Triangle | Y | Y |
| Photo en vol ou en relecture | O ou F8 | Clic du pavé tactile | RB | R1 |
| Plein écran, capture PNG | F11, F12 | | Clavier | Clavier |
| Couper le son | M | | Clavier | Clavier |

Les touches de direction utilisent leur position physique. Les légendes correspondent à un clavier AZERTY français. La version clavier des gaz est filtrée pour éviter des impulsions brutales.

Le compteur apparaît en haut à droite, sous le chrono. Si le clavier utilise les touches multimédias, essaie **Fn + F9**, la lettre **I** ou clique sur **FPS** en bas du menu principal. Le compteur reste visible quand tu masques le HUD.

## Calibration et essais DualSense

Les commandes de la manette sont implémentées. Seule une manette virtuelle a servi aux tests automatisés. Pour contrôler le matériel, commencer en USB avec un câble de données, puis répéter en Bluetooth.

1. Aller dans **Manette et réglages**. Vérifier le nom, le type de liaison et le mouvement des deux points. Choisir **Calibrer les sticks** ou presser K ou Carré.
2. Lâcher les deux sticks jusqu’à 24 échantillons, puis valider. Faire deux tours complets en butée avec chaque stick, puis valider. Le profil de chaque identifiant SDL est conservé dans `local/`.
3. Tester le neutre, les directions et l’amplitude, puis modifier la zone morte et l’exponentielle. La commande de vol attend le retour au neutre après connexion ou calibration.
4. Appuyer sur V ou Triangle dans les réglages pour demander une vibration. Vérifier physiquement l’effet. Sur une DualSense reconnue, essayer la résistance des gâchettes, désactivée par défaut. La désactiver pour revenir au fonctionnement standard.
5. Contrôler les valeurs du gyroscope et le contact du pavé dans les réglages. Essayer leur action en FPV. Contrôler les changements de couleur avec les modes de vol, puis tester une déconnexion et une reconnexion en vol. Le jeu doit passer en pause lors du retrait.
6. Si un périphérique manque, consulter les lignes SDL3 du terminal. Vérifier la détection depuis la session de bureau avec `lsusb -d 054c:` en USB et `grep -iE 'sony|054c|dualsense' /proc/bus/input/devices`. Une capacité annoncée par le pilote ne suffit pas à valider un effet physique.

## Modes

En haut à gauche, le premier mot indique le mode de vol, le second la caméra. **SPORT / FPV** conserve les aides du mode Sport. Dans les cinq modes, le stick gauche horizontal commande le lacet. En Sport, le drone pivote plus vite qu’en GPS.

| Mode | Stick droit | Stick gauche vertical | Quand tu relâches les sticks |
|---|---|---|---|
| GPS | Vitesse horizontale | Vitesse de montée ou de descente | Le drone freine et tente de garder sa position et son altitude. |
| Altitude | Inclinaison | Vitesse de montée ou de descente | Il revient à plat et tient sa hauteur. Le vent peut le déporter. |
| Angle | Inclinaison | Poussée manuelle | Il revient à plat. À toi de gérer la hauteur et la dérive. |
| Acro | Vitesse de rotation en roulis et tangage | Poussée manuelle | Il cesse de tourner et reste incliné. Il peut accélérer et perdre de la hauteur. |
| Sport | Vitesse horizontale accrue | Montée et descente plus rapides | Comme en GPS, il freine et tente de tenir sa position et son altitude. |

### FPV Freestyle & Acro

**ACRO / FPV fonctionne en vol libre dans le Val d’Or, à Perth et à Paris.** La caméra FPV est disponible dans les [cinq modes](#modes). En Acro, le drone ne se remet pas à plat et ne maintient ni sa position ni son altitude. Le profil **Freestyle** de l’atelier change la réponse du châssis. Tu peux garder le profil **École** pour apprendre.

1. Décolle en GPS au-dessus du lac du Val d’Or. Monte à environ 30 m et laisse le drone se stabiliser.
2. Sélectionne **FPV** avec **Triangle** sur DualSense, **Y** sur Xbox ou Steam Deck, ou **C** au clavier. Si le HUD indique déjà FPV, garde cette vue.
3. Sans maintenir L1 ou LB, appuie **trois fois à droite sur la croix directionnelle** ou **trois fois sur F**. Tu passes de GPS à Altitude, puis Angle et Acro. Depuis Sport, compte **quatre pressions**. Vérifie **ACRO / FPV** en haut à gauche.

**Revenir à plat.** Donne une petite impulsion à droite avec le stick droit, puis recentre-le. L’horizon reste penché. Donne une brève impulsion à gauche pour revenir à plat, puis recentre le stick. Dose les gaz au stick gauche pour garder ta hauteur. En Acro, les gâchettes de freinage et de descente douce sont inactives.

**Premier tonneau.** Reprends de la hauteur au-dessus du lac. Maintiens le stick droit sur le côté pendant la rotation, puis recentre-le juste avant que l’horizon revienne à plat. Corrige l’inclinaison et remets des gaz. Pour revenir en GPS depuis Acro, appuie **deux fois** à droite sur la croix ou sur **F**. Tu passes par Sport.

Pour t’entraîner à l’**École de pilotage**, l’exercice 8 **Immersion FPV** garde le GPS. L’exercice 9 **Premiers pas en Acro** te demande de tenir cinq secondes à plat entre 5 et 12 m. Tu peux y activer la caméra FPV. Les exercices imposent leur mode de vol.

#### Régler les gaz en Angle et en Acro

- **`raw_throttle = 0`** par défaut. Garde ce réglage sur DualSense, Xbox et Steam Deck. Au centre, la poussée compense le poids du drone à plat. Dès que tu l’inclines, tu dois ajuster les gaz.
- **`raw_throttle = 1`** active les gaz bruts expérimentaux pour une radiocommande sans ressort de rappel sur les gaz. Le centre ne correspond plus automatiquement à la poussée de vol stationnaire. SDL doit reconnaître la radio comme une manette.

Après le premier lancement, ferme le jeu, modifie la ligne `raw_throttle` dans le fichier de ton installation, puis relance IKAROS. Remets la valeur à `0` pour retrouver le réglage initial.

| Installation | Fichier à modifier |
|---|---|
| Depuis les sources | [flight.cfg](flight.cfg) à la racine du dépôt |
| AppImage | `$XDG_DATA_HOME/ikaros/flight.cfg` ou, par défaut, `~/.local/share/ikaros/flight.cfg` |
| Flatpak | `~/.var/app/io.github.Nide96.IKAROS/data/ikaros/flight.cfg` |

Le même fichier contient les paramètres mécaniques et les gains du PID. Tu peux les laisser tels quels pour apprendre l’Acro.

### Mode Sport

Pour un premier essai à Perth, décolle en GPS et tourne le dos au pont pour avoir la rivière devant toi. Passe en FPV avec **C** ou **Triangle**, puis active Sport avec **B** ou **L1 + flèche haut**. Relâche L1 et pousse le stick droit vers l’avant ou maintiens **Z**. La vue s’élargit avec la vitesse et la caméra compense une partie du tangage. La barre dorée sous le compteur indique la vitesse horizontale par rapport à la consigne maximale du châssis.

En air calme, le profil École atteint **75,6 km/h** et parcourt encore **23 m** après le retour au neutre. Garde de la marge avant le pont. **R2** freine tant que tu le maintiens. Si le stick reste poussé quand tu relâches R2, le drone réaccélère. Pour repasser en GPS, utilise le même raccourci qu’à l’aller.

En Sport, le stick gauche à fond ou **Espace** et **Ctrl** visent **+12 m/s** et **−8 m/s**. La réponse est progressive autour du neutre. Pour poser le drone, relâche le stick vertical et maintiens **L2** (environ **−0,86 m/s** en air calme) ou **Maj gauche + Ctrl**. Laisse plusieurs mètres pour freiner avant le sol.

Sport fonctionne aussi dans le Val d’Or. Le profil Racing reste un choix de châssis dans l’atelier. L’école et les démonstrations conservent leurs modes imposés. Voir la [capture FPV sur la Swan](docs/v06/perth-sport-fpv.png) et les [mesures par châssis](docs/JOURNAL.md#sport).

## Filmer les trois cartes

[Le lanceur](tour.sh) produit **2 minutes de jeu** en plein cadre, sans menu, titre, HUD ni prise de vue du bureau. Les 18 chapitres du MP4 permettent de retrouver les vols dans un lecteur compatible. Les commandes du drone sont scriptées à 480 Hz. La vue FPV correspond à la caméra embarquée et peut se combiner avec les cinq modes.

En plus des dépendances du jeu, prévoir FFmpeg avec libx264 et AAC, Python 3, NumPy et SciPy. Sur CachyOS, les paquets correspondants sont `ffmpeg`, `python`, `python-numpy` et `python-scipy`.

```bash
./tour.sh              # Radeon 780M, 1 920 × 1 080, 60 images/s
./tour.sh --apercu     # Moteur OpenGL actif, 1 280 × 720, 30 images/s
./tour.sh --verifier   # Contrôle des vols et des contacts, sans rendu ni encodage
```

La commande `./challenge.sh --tour` lance le même film. Le rendu par défaut vérifie la présence de la 780M dans le nom du moteur OpenGL. Il calcule les 7 200 images une par une en qualité élevée à 100 %. L’encodage H.264 utilise le processeur. La cadence de lecture du MP4 ne mesure donc pas le débit en jeu. Le mode de diagnostic `--controle` réduit la qualité et conserve seulement deux images par seconde en 480 × 270 avec tout le son pour vérifier le montage.

| Repère | Séquence |
|---|---|
| 0 min 00 | Val d’Or en mode Angle, slalom GPS, tonneau Acro en FPV et reprise au ralenti |
| 0 min 22 | Perth depuis la Swan, vol urbain, posé sur un toit, maintien d’altitude et passage en Sport sous la passerelle d’Elizabeth Quay |
| 0 min 54 | Trocadéro, Louvre, Notre-Dame, pont d’Iéna, Arc de triomphe et tour Eiffel à l’heure bleue |
| 1 min 42 | Impact en FPV puis en vue extérieure, collision avec un anneau, chute dans le lac et plongeon dans la Seine |

Le [rendu musical de Grieg](tools/grieg.py) se fait hors ligne. Le mixage stéréo à 48 kHz conserve le vent, les rotors, les chocs et les immersions du jeu. Les [crédits des cartes et de la musique](CREDITS.md) accompagnent le MP4 dans ses métadonnées et dans le rapport. Conserve les attributions dans la description si une plateforme retire les métadonnées.

Le film aboutit dans `captures/IKAROS-Tour-Radeon780M.mp4`, avec son rapport `.txt`. Le script contrôle la durée, la définition, les pistes, les chapitres et le nombre d’images avant de déposer ces fichiers. Un suffixe protège les prises précédentes.

## Enregistrer le challenge 04 d’Astra 6.3

Sur le ThinkPad, choisis la durée dans ton terminal.

```bash
./challenge.sh --long   # Visite du Val d’Or et de Perth, 1 min 48 s
./challenge.sh          # Bande-annonce de Perth, 26 s
```

Le script vérifie que le moteur OpenGL actif indique bien **Radeon 780M**. Il filme le jeu en profil Élevé à 100 %, en 1 920 × 1 080 à 60 images/s, sans ouvrir de fenêtre. Chaque prise conserve les fichiers précédents. Le rapport du même nom en `.txt` indique le périphérique et le format.

**Visite de 1 min 48 s** · `captures/IKAROS-Astra63-04-long-Radeon780M.mp4`. Les 14 chapitres permettent de retrouver les séquences dans les lecteurs compatibles. Le slalom s’achève sur le ponton du Val d’Or. La Blackbox montre la trajectoire de ce vol. L’atelier et le mode photo précèdent un tonneau en Acro, son ralenti et une immersion. À partir de 1 min 04 s, le drone parcourt Perth, fait escale sur un toit et passe sous le pont en Sport à l’heure bleue.

**Bande-annonce de 26 s** · `captures/IKAROS-Astra63-04-Radeon780M.mp4`. Le drone survole la Swan au soleil, suit un virage du parcours GPS, accélère en Sport puis passe sous le pont en FPV. Le dernier plan survole Elizabeth Quay.

Les deux films utilisent les commandes scriptées du simulateur à 480 Hz. Les incrustations affichent la vitesse horizontale et l’altitude simulées. Le son vient du jeu. L’export utilise un dossier temporaire isolé et ne lit ni le bureau, ni le microphone, ni les journaux de vol personnels.

Le rendu avance image par image. Les 60 images/s correspondent à la cadence de lecture du MP4. Pour mesurer la vitesse réelle du jeu, utilise `--benchmark-perth`. FFmpeg encode l’image en H.264 sur le processeur et le son en AAC stéréo à 48 kHz. Les [crédits de Perth](assets/perth/NOTICE.txt) accompagnent la vidéo dans ses métadonnées.

Si la Radeon est inaccessible, le script interrompt l’export avant de publier le MP4. Pour produire une version de contrôle à 1 280 × 720 et 30 images/s avec le moteur OpenGL disponible, lance `./challenge.sh --long --apercu` ou `./challenge.sh --apercu`. Le film et son rapport portent alors le suffixe `apercu`.

## Essais et mesures

```bash
./verifier.sh
./jouer.sh --benchmark 1
./jouer.sh --benchmark 2 85
./jouer.sh --profile 2 85
./jouer.sh --profile 0
./jouer.sh --gallery 1920
./jouer.sh --film
```

Le premier script compile, exécute les quinze suites CTest, simule une navigation SDL, dessine les galeries hors écran et relit le journal du vol témoin. Les captures d’essai restent dans `.work/qa/`. Pour reproduire les mesures de vitesse et de freinage, lancer `ctest --test-dir build -V -R '^sport$'` après compilation.

Les options `--profile` et `--benchmark` acceptent un second nombre facultatif de 50 à 125 pour définir le pourcentage de rendu par axe. Sur un écran 1 920 × 1 200, `--profile 2 85` active les effets Élevé à 1 632 × 1 020 en plein écran, avec un HUD à la résolution de l’écran. Sans argument, le GPU et la taille de l’écran déterminent la qualité. Sur la 780M à 1 920 × 1 200, le Val d’Or ouvre en Équilibré à 85 %, Perth et Paris en Élevé à 100 %. En passant par le menu, choisir K puis modifier les deux premières lignes. Pour comparer à résolution identique, mesurer les profils 1 et 2 à 85 %, avec la même alimentation et les mêmes applications ouvertes.

Pour le benchmark, garder la fenêtre au premier plan pendant tout le vol de démonstration. Le programme demande le plein écran et la désactivation de la synchronisation verticale, ignore les deux premières secondes, puis sauvegarde un rapport `runs/benchmark-<date>.txt` et une série `runs/benchmark-<date>.csv`. Chaque campagne conserve ses fichiers. F10 déclenche le même parcours depuis le menu et revient au jeu. Le test neutralise la résolution dynamique et les aides visuelles du parcours. Le bandeau BENCHMARK identifie le test automatique. Toute prise de contrôle avec Croix sur DualSense, A sur Xbox ou Entrée au clavier pendant la mesure annule le relevé et rend la main au pilote. La perte de focus suspend la mesure. La reprise relance le parcours depuis le début. Vérifier le nom du pilote et la résolution avant d’interpréter les résultats. Les durées reflètent la boucle de l’application, y compris les attentes du pilote. Le compositeur peut toujours imposer une cadence. Le profil 0 utilise 67 % de la résolution par axe, le 1 utilise 85 % et le 2 utilise 100 %. Le curseur permet de modifier cette échelle séparément. La cible de 60 images/s donne 16,67 ms par image. Regarder aussi le 95e et le 99e centiles.

La galerie enregistre les vues PNG dans `captures/`. Pour forcer le rendu sur CPU, utiliser `LIBGL_ALWAYS_SOFTWARE=true ./jouer.sh --gallery 1920`. La commande de film échantillonne la simulation à 30 images/s pendant 34 secondes, synthétise le vent et les moteurs à 48 kHz, puis écrit `captures/IKAROS-Premier-vol.mp4`. Elle remplace le film précédent. Aucune musique ni ressource distante.

Le graphique Maj + F9 suit jusqu’à 240 images. Le « 1 % bas » est le nombre de FPS associé à la moyenne des durées du centième le plus lent, arrondi au nombre d’images supérieur. Les temps de trame incluent les attentes de présentation. Dans le Val d’Or, l’échelle adaptative est facultative. Deux groupes consécutifs de 45 images comportant au moins six durées supérieures à 18,3 ms réduisent l’échelle de 5 points. Cinq groupes stables la remontent de 2,5 points jusqu’au plafond choisi. La limite basse est de 50 %. L’interface conserve la résolution de la fenêtre.

## Instructeur local

Le débriefing par règles fonctionne sans service. Pour l’option IA, charger le modèle principal Qwen4 dans EXL3 Studio avec TabbyAPI sur `127.0.0.1:5000`. La touche Q dans la Blackbox demande un avis. L’atelier propose aussi le bilan automatique, désactivé au départ. Si TabbyAPI exige une authentification, fournir uniquement la clé API utilisateur dans la variable d’environnement `IKAROS_TABBY_KEY` du processus. Éviter la clé d’administration. Pour saisir la clé au lancement sous zsh sans la placer dans l’historique, exécuter dans le répertoire du jeu

```zsh
(read -rs 'IKAROS_TABBY_KEY?Clé API locale de Studio : ' && export IKAROS_TABBY_KEY && ./jouer.sh)
```

IKAROS vérifie le nom dans `/v1/models` et ne charge ni ne décharge aucun modèle. Seules les mesures agrégées du vol sélectionné partent vers `/v1/chat/completions`, sans fichier, proxy ni redirection. Une réponse valide contient un conseil et un numéro de leçon compris entre 1 et 10. Les consignes ne pilotent jamais les moteurs. Si la connexion échoue, si le modèle est absent ou si le format est invalide, les conseils par règles restent affichés. L’intégration réelle avec le service et la validation physique des retours DualSense restent à faire.

## Données

Le fichier local `local/commandes.txt` indique le départ des démonstrations et le passage au pilotage manuel, avec la méthode de détection et l’état du neutre. Le journal d’un vol contient un CSV à 30 Hz et un résumé JSON de schéma `ikaros.flight.v1` dans `runs/`. Pour un très long vol, le CSV et la relecture conservent les 20 dernières minutes. Le résumé porte sur la session entière. Conserver les paires CSV et JSON pour relire les sessions. Le terme Blackbox désigne ici le lecteur interne IKAROS. Les enregistrements Betaflight ne sont pas encore importés.

Le modèle de vol est empirique. La logique de simulation tourne sur un fil indépendant à pas fixe de 1/480 s, les entrées SDL restant lues par trame. Les scénarios hors écran utilisent le même intégrateur de façon déterministe. Pour régénérer le modèle 3D avec Blender, lancer `./tools/blender.sh`. Le jeu charge directement `assets/IK04.mesh`. La scène source se trouve dans `assets/IK04.blend`.

L’état de validation et les limites du modèle sont détaillés dans [le journal de développement](docs/JOURNAL.md).
