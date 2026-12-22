# IKAROS 0.21 · Carte des départs

Dans le [plan de vol](vol.png), sélectionne **Paris** ou **Perth**, puis **Vol libre**. Ouvre **Voir la carte** ou clique sur le nom du départ. Le point orange indique le départ mémorisé pour la ville affichée. Le repère vert indique le lieu que tu explores.

![Les 20 départs de Paris](paris-0.png)

Pour passer du pont d’Iéna à la tour Eiffel, survole le repère **3** et tourne la molette vers le haut. Clique sur le repère ou le nom dans la liste pour revenir au plan de vol. **Décoller** reste une action séparée. À Perth, le repère **1** correspond à Elizabeth Quay.

![Les six départs de Perth](perth-0.png)

Pour lancer un [défi chrono](../../README.md#défis-chrono-à-paris-et-perth), choisis **Auto** ou **OpenGL** et ouvre la carte. Clique sur l’anneau doré à droite du nom du lieu, ou survole le lieu et appuie sur **X** au clavier. Vérifie le profil du parcours avant de sélectionner **Démarrer**. [Voir la carte des défis de Paris](../v56/etoile-v1-map.png).

| Action | Souris | Clavier | Manette |
|---|---|---|---|
| Ouvrir la carte | Voir la carte ou Départ | M | Clic sur le stick gauche |
| Changer de ville | Paris ou Perth | C | LB ou RB, L1 ou R1 |
| Explorer | Survol des points ou molette sur la liste | Haut ou Bas | Haut ou Bas |
| Zoom 1×, 2×, 4× | Molette sur la carte ou boutons − et + | Gauche ou Droite | Gauche ou Droite |
| Choisir | Clic sur un repère ou un nom | Entrée | A ou Croix |
| Annuler | Clic droit, croix ou clic à l’extérieur | Échap | B ou Rond |
| Décoller depuis le plan de vol | Décoller | Espace | Start ou Options |

Changer de ville dans la carte ne modifie le plan de vol qu’après validation d’un départ. Annuler laisse intacts la ville, le mode de pilotage et le lieu de départ. Le lac conserve sa liste de deux pontons. Les démonstrations et défis à départ imposé gardent leurs propres points de départ.

[Le Louvre à 2×](paris-1.png) · [Perth à 4× en anglais, avec les commandes de manette](perth-2.png)

## Données et contrôles

Le nord se trouve en haut. Le [lanceur](../../src/menu/chart.hpp) projette les coordonnées horizontales des points de départ du jeu. À 1×, il espace les pastilles voisines du pont d’Iéna et de la tour Eiffel pour éviter que leurs zones de clic se chevauchent. À 2× et 4×, les repères retrouvent leur position exacte. Le fond de carte illustre le réseau de rues, les cours d’eau et la végétation. Il ne délimite pas le périmètre de vol. Seuls les départs déjà prévus par le jeu sont sélectionnables.

Les deux fonds de 2 048 × 2 048 pixels sont livrés avec le jeu et chargés à la première ouverture de chaque ville. Aucune connexion réseau n’est nécessaire. [Paris](../../assets/paris/launch.txt) utilise la BD TOPO de l’IGN et [Perth](../../assets/perth/launch.txt) les données de Perth Synthetic Reality, dont OpenStreetMap et la City of Perth. Les crédits et licences sont conservés dans les notices de [Paris](../../assets/paris/NOTICE.txt) et de [Perth](../../assets/perth/NOTICE.txt).

Le [générateur hors ligne](../../tools/launch_charts.py) lit les deux fichiers de voirie IKR1 et les relevés locaux préparés par les outils de Paris et Perth. Il nécessite NumPy, SciPy et Pillow. Les fonds déjà fournis suffisent pour compiler le lanceur.

Les tests du lanceur utilisent le pilote SDL factice et un rendu CPU. Ils contrôlent les zones de clic, les coordonnées au zoom, la navigation et la validation séparée du décollage. Les captures proviennent du même dessin en mémoire. Pour les reproduire depuis la racine du jeu dans un répertoire de travail distinct, après configuration de CMake, utiliser les commandes suivantes.

```bash
cmake --build build --parallel 3 --target ikaros_menu launch_menu_test menu_window_test
ctest --test-dir build --output-on-failure -R 'launch_menu|menu_window|menu_display'
build/menu_window_test .work/apercus-carte
```
