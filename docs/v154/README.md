# IKAROS 0.67.0 · Dans le sillage du drone

**Français** · [English](README.en.md) · [Installation et commandes Linux](../../README.md) · [Parcours Tuileries · Notre-Dame](../v147/README.md)

> **Linux x86-64.** Le tournage parisien et les mesures de la 0.67 proviennent de la version de développement **0.67.0-dev**. Les deux exemples de relecture et de bilan datent de la 0.64. Les performances des paquets Linux peuvent varier.

**Flatpak** · La 0.67.0 utilise la branche `stable`. Si une préversion est aussi installée, les deux branches partagent le même profil. [Choisir la branche à lancer](../../packaging/linux/README.md#flatpak-branches-and-shared-profile)

Sur le ponton d’Iéna, tu fais face à une pile de pont. À gauche ou à droite, les deux arches sont bonnes. Commence en GPS pour placer le drone, puis tente le même passage en Sport. Pour décrocher l’or, il faudra franchir les quatre portes en **8,2 secondes**.

[![Une péniche laisse deux bras d’écume sur la Seine devant le pont d’Iéna et la tour Eiffel](images/sillage.jpg)](images/sillage.jpg)

*Paris sous Vulkan en 0.67. Quand la péniche tourne, la courbe de son sillage conserve la trace du virage.*

## Premier passage à Iéna

1. **Depuis l’accueil**, appuie sur **I** pour ouvrir **Découvrir Iéna**, puis sur **Espace** pour lancer le vol. Tu pars du site 01 à Paris en GPS.
2. **Au ponton**, monte à 2 m avec **Espace** ou le stick gauche. Relâche les commandes. Le guide affiche la vitesse résiduelle en m/s pour que tu puisses vérifier le stationnaire.
3. **Devant le pont**, décale-toi vers une arche. Le repère change de côté si tu traverses l’axe de la pile. Si le jeu te demande de freiner, relâche les commandes avant de corriger l’alignement. Garde le cap jusqu’à la sortie.
4. **Après le pont**, poursuis le vol libre ou appuie sur **F4** pour ouvrir **Rase-mottes à Iéna**. En Sport FPV, descends vers la Seine. La porte turquoise déclenche le chrono. Passe les trois portes dorées en remontant après l’arche.

Le guide lit tes mouvements et te laisse les commandes. **G** le masque ou le réaffiche. En OpenGL, cette touche agit aussi sur les balises. Si tu rates l’arche en vol libre, **R** te ramène au ponton.

| Action | Clavier | DualSense | Xbox |
| --- | --- | --- | --- |
| Afficher ou masquer le guide | G | L1 + Rond | LB + B |
| Basculer entre vol libre et chrono | F4 | L1 + Carré | LB + X |
| Reculer ou avancer de 0,25 s en relecture | ← / → | Pavé directionnel ← / → | Pavé directionnel ← / → |
| Figer ou reprendre la relecture | ↓ | Pavé directionnel ↓ | Pavé directionnel ↓ |
| Passer la relecture ou la revoir depuis le bilan | Espace | Triangle | Y |
| Travailler le secteur proposé au bilan | R | Carré | X |
| Refaire tout le chrono depuis le bilan | Entrée | Croix | A |

## Comprendre une porte manquée

En pilotage manuel, après un choc ou une porte manquée, la relecture FPV remonte jusqu’à **cinq secondes** avant l’incident. Si ton vol a duré deux secondes, tu peux le revoir en entier. Appuie sur **←** pour remonter d’un quart de seconde et arrêter l’image. Les manches et la vitesse suivent l’instant affiché. La cause et le conseil restent ceux de l’incident final.

| Relecture · Iéna | Bilan · Entraînement proposé |
| :---: | :---: |
| [![Image arrêtée avant une porte manquée à droite, avec la position des deux manches](images/relecture.jpg)](images/relecture.jpg) | [![Le bilan d’Iéna conseille de retravailler le deuxième secteur](images/secteurs.jpg)](images/secteurs.jpg) |

*Exemples enregistrés en 0.64. À gauche, la porte est encore visible quand tu remontes le vol. À droite, le secteur 2 explique la plus grande perte de temps.*

Dans le tunnel des Tuileries, le jeu compare ta hauteur à l’axe du tunnel, y compris dans la rampe. Un passage trop haut avant la porte 6 donne le conseil « Trop haut. Redescends dans l’axe du tunnel. » Vérifie le moment où tu as commencé à monter, puis reprends le secteur.

**En Vulkan**, le jeu garde les dernières secondes en mémoire. Si la manette se déconnecte, le vol ou la relecture se met en pause. Le bilan reste affiché si le chrono est terminé. Pour reprendre le vol à la manette, recentre les sticks, relâche les gâchettes et valide avec **Croix** ou **A**. Au clavier, appuie sur **Entrée**. **En OpenGL**, la relecture utilise la Blackbox. L’école et le studio conservent leurs propres commandes de reprise.

## Battre son fantôme

Dans le lanceur, choisis **Vol → Défis chrono → Fantôme → Record personnel**. Termine une première course complète sans assistance et relance-la. L’écart en vol se lit en **mètres** le long du tracé. À la fin de chaque secteur, le chrono affiche l’écart **cumulé en secondes**. À très courte distance, le fantôme s’efface pour dégager la porte.

Le premier bilan donne tes temps de secteur. Dès que tu as un record, le jeu compare chaque secteur au **même vol complet**, celui de ton record avant le départ. Tu peux gagner 0,8 s sur l’ensemble de la course et perdre 0,2 s sous le pont. Dans ce cas, le bilan peut te proposer de retravailler l’arche avec **R**. L’entraînement conserve ton record.

Un fantôme **Importé** sert d’adversaire en vol. Le bilan utilise toujours ton propre record pour te conseiller.

## Des Tuileries au parvis

Depuis l’accueil, appuie sur **C**, choisis **Paris → Tuileries · Notre-Dame**, puis **Entrée** et **Espace**. Le parcours de **2 021 m** compte **12 portes** et **3 secteurs**. Pour isoler le tunnel, reviens à l’accueil et appuie sur **U**, puis **G** pour le vol libre au site 95 ou **S** pour le sprint de huit portes.

| Galerie et Méandre | Virage du Vert-Galant |
| :---: | :---: |
| [![Les fresques en forme d’yeux encadrent une porte du tunnel des Tuileries](images/tuileries.jpg)](images/tuileries.jpg) | [![Le drone s’incline vers l’anneau bleu au ras de la Seine](images/vert-galant.jpg)](images/vert-galant.jpg) |

Dans le tunnel, les luminaires alternent d’un côté à l’autre près des portes 3 et 4. Après le Louvre, vise l’anneau bleu au-dessus du fleuve. Sous Vulkan, les balises du chrono ne se dédoublent plus dans le reflet. La surface se ride autour des piles d’Iéna et des deux bras du Pont Neuf.

## À voir en vol libre sous Vulkan

**C** alterne entre les vues poursuite, FPV et cinéma. **V** donne une vue verticale, puis revient à la caméra précédente. **L** change l’éclairage. Garde les instruments visibles avec **H** et appuie sur **F9** pour afficher les images par seconde. La valeur **ALT. SEINE** indique ta hauteur par rapport au fleuve, même quand tu survoles un bateau.

| Souffle des hélices à Iéna | Arbres et quai du Petit-Pont |
| :---: | :---: |
| [![Drone en stationnaire au-dessus des rides à la surface de la Seine](images/iena.jpg)](images/iena.jpg) | [![Pieds des arbres, bande d’herbe et parement du quai près du Petit-Pont](images/petit-pont.jpg)](images/petit-pont.jpg) |

- **À Iéna**, reste bas au-dessus de l’eau, en vue extérieure. Déplace-toi latéralement puis remonte. Les quatre zones de souffle suivent le régime de chaque moteur, l’inclinaison, la vitesse et le vent. L’effet s’atténue et disparaît au-delà de 3,50 m.
- **Le long des quais**, garde une marge devant les six échelles et les douze anneaux d’amarrage ajoutés sur six tronçons. Le drone peut les heurter. La pierre sèche et les joints humides marquent la ligne d’eau.
- **Au Petit-Pont et au Vert-Galant**, trois portions de terrain utilisent le même relief pour l’image et les contacts. Les pieds d’arbres, l’écorce, l’herbe et les lanternes habillent la promenade. Les sept profils de feuillage suivent le même mouvement dans la scène, le reflet et les ombres proches.

[![À l’heure bleue, les guirlandes d’une terrasse flottante se détachent devant la tour Eiffel](images/tour-eiffel.jpg)](images/tour-eiffel.jpg)

*À l’heure bleue, longe la coque du côté du chenal. Le reflet des lampes permet de suivre le bord du bateau jusque sous le pont.*

## Jouer depuis les sources Linux

Après installation des [dépendances de compilation](../../README.md#compiler-le-jeu), lance une seule commande depuis la racine des sources. Le script compile le jeu au premier démarrage.

| Pour… | Commande |
| --- | --- |
| Choisir le moteur, la qualité et la manette | `./jouer.sh` |
| Préparer le chrono jusqu’à Notre-Dame | `./jouer.sh --cathedrale` |
| Décoller à Iéna en Vulkan avec définition adaptative | `./jouer.sh --vulkan --paris 1 --balanced` |
| Voir la Seine en Extrême 110 % | `./jouer.sh --vulkan --paris 1 --extreme-110` |

## Repères de performance et limites

Ces mesures concernent les **versions de développement** sur une **AMD Radeon 780M Graphics**, avec le pilote RADV PHOENIX sous Wayland. Le test Vulkan hors écran tourne sans limiteur en Extrême 110 %, avec trafic, TAA et MSAA 4×. Il calcule la scène en 2 112 × 1 320 pour une sortie de 1 920 × 1 200. Chaque version a effectué 20 survols de 96 images et trois courses de 3 608 images, soit 12 744 images chronométrées avant l’extraction vidéo.

| Séquence | Version | Moyenne | P99 du temps par image | Image la plus lente |
| --- | ---: | ---: | ---: | ---: |
| Survols de Paris | 0.66 | 60,35 i/s | 23,43 ms | 27,35 ms |
| Survols de Paris | 0.67 | 59,16 i/s | 21,65 ms | 25,39 ms |
| Tuileries · Notre-Dame | 0.66 | 68,01 i/s | 21,77 ms | 28,20 ms |
| Tuileries · Notre-Dame | 0.67 | 66,01 i/s | 21,58 ms | 24,77 ms |

La moyenne baisse sur les deux trajets. Le P99, durée sous laquelle se situent 99 % des images, s’améliore légèrement. Une image dépasse 25 ms en 0.67. La cadence varie entre les essais. Ces résultats ne garantissent aucun minimum et ne mesurent ni l’affichage à l’écran ni la latence des commandes. Pour alléger le rendu, commence par **Équilibré**.

Le souffle et les sillages modifient les reflets et l’écume, sans simuler un volume d’eau ni une poussée sur le drone. Le souffle reste discret selon l’angle de vue. Les racines peuvent paraître anguleuses de près et les feuilles fines scintiller en mouvement. Les essais de déconnexion ont utilisé des manettes virtuelles.

## Depuis la 0.62.2

| Version | Changement à essayer |
| --- | --- |
| 0.63 | Passer sous le pont d’Iéna avec le guide, puis courir contre son fantôme et revoir un incident. |
| 0.64 | Arrêter l’image, lire les manches et reprendre le secteur conseillé au bilan. |
| 0.65 | Suivre les éclairages du tunnel et la balise du Vert-Galant au-dessus des reflets corrigés. |
| 0.66 | Longer les ferrures des quais, observer le feuillage dans les reflets et les ombres. |
| 0.67 | Faire varier le souffle au ras de l’eau et suivre le sillage d’une péniche dans un virage. |

© IGN · Immergis / Ville de Paris · © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright) · © 2026 Codriver / 9570-6198 Québec inc. ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)). [Crédits de Paris](../../CREDITS.md) · [Données adaptées](../../assets/paris/NOTICE.txt) · [ODbL](../../assets/paris/)
