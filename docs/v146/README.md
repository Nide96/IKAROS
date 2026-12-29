# IKAROS 0.62-dev · La Seine à hauteur de coque

## Tuileries · Notre-Dame

Depuis l’accueil, appuie sur **C** et sélectionne **Paris**, puis **Tuileries · Notre-Dame**. Sur la carte des chronos, **/** permet de chercher « cathédrale ». Le parcours Sport part du port du Louvre et enchaîne 12 portes en trois secteurs. Le raccourci `./jouer.sh --cathedrale` présélectionne ce défi. La course **Tunnel des Tuileries** conserve ses huit portes et son propre classement.

## Trois vols pour voir les changements

1. Dans le lanceur, choisis **Découvrir Iéna** et règle la lumière sur **Heure bleue**. Approche à basse altitude du restaurant Les Hirondelles, côté tour Eiffel. Longe la bande de peinture juste au-dessus de l’eau. Les hublots des péniches et les balises des passerelles permettent de distinguer les volumes de leur reflet.
2. Fais demi-tour à la sortie du pont. Sous les voûtes, la lumière des inserts remonte sur la pierre. Au Carrousel et au Pont Neuf, observe les appliques en approchant du chemin de rive.
3. Lance `./jouer.sh --cathedrale` pour rejoindre Notre-Dame depuis les Tuileries. Les faisceaux de la galerie suivent les courbes du tracé. À l’arrivée, compare les ombres sous chacun des trois portails. Pour rester dans le tunnel, utilise `./jouer.sh --tuileries`.

## Rendu et contrôles

Le comparatif de cette version utilise Vulkan Extrême 110 %. Le déplacement des reflets dépend de la taille des vagues et de leur empreinte à l’écran. Le rendu réutilise les niveaux de détail existants de la réflexion. Sept bateaux au mouillage ont un nouveau profil de coque. Cinq péniches ont des hublots. Les contacts physiques et les portes du chrono sont conservés.

Le moteur Vulkan prépare les coordonnées longitudinales sur la copie graphique de 404 tronçons de galerie. Les rampes lumineuses suivent les 808 mètres de ces tronçons. Les fresques gardent une intensité fixe dans leur repère. La profondeur des portails repose sur l’éclairage des surfaces existantes. La version n’ajoute aucune photographie à la carte.

Après compilation, `build/ikaros_gpu --seine-poses` vérifie les dégagements des dix trajets courts sur CPU, sans créer de fenêtre. Le test `gpu_city` vérifie le décodage de la galerie et les 4 848 sommets du sol et de la voûte. Les modes de comparaison `--seine-avant` et `--seine-apres` sont réservés au banc de mesure. Chaque exécutable doit correspondre à la version à mesurer. La lecture des captures a lieu hors chronométrage.

## Les fresques dès l’entrée

Auparavant, le test de direction éliminait de nombreux panneaux devant la caméra. Même parmi les panneaux retenus, les détails changeaient en vol à trois distances différentes. Il suffisait d’avancer dans la galerie pour voir la peinture apparaître par morceaux.

Les 52 premiers mètres font déjà partie de la géométrie fixe de la carte. Pour les 808 mètres suivants, le chargement de Paris prépare les 101 travées de huit mètres, côté Seine et côté ville, avec les 14 compositions originales et tous leurs détails. Les 40 573 triangles occupent 3 404 796 octets dans le tampon statique. Ils restent disponibles après un demi-tour et après une sortie du tunnel. En vue principale, une seule commande de dessin suffit pour la galerie.

Le test CPU couvre 67 698 positions échantillonnées sur des trajets aller et retour, approches comprises. Il vérifie aussi que les 16 blocs de structure sont entièrement dans la zone de chargement obligatoire sur ces trajets. Le parcours de mesure vérifie aussi que le chargement est unique et que chaque image intérieure utilise l’ensemble de la galerie. La courbure du tunnel, les obstacles et la perspective continuent naturellement de masquer ce qui se trouve derrière eux.

## Mesure sur le ThinkPad

En plein écran sur AMD Radeon 780M Graphics, Vulkan Extrême 110 %, les trois traversées du tunnel en course totalisent 3 918 images à 74,72 FPS de moyenne. La plus lente prend 22,91 ms. La télémétrie de la caméra enregistre un seul chargement de la galerie sur 4 513 images intérieures, prises de vue et préparation comprises.

Sur l’intégralité des trois tours, la moyenne est de 64,05 FPS. Trente intervalles sur 10 824 dépassent 25 ms, dont 28 au même virage près du Pont Neuf. Les vingt survols séparés produisent 25 dépassements supplémentaires sur 1 920 images. Le seuil de 40 FPS n’est donc pas garanti partout. Les pics observés pendant les vols sont de 487,22 Mio de RAM résidente et 1 697,17 Mio de VRAM du jeu. Les deux valeurs peuvent se recouvrir en mémoire partagée.
