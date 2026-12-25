# IKAROS 0.23 · Phase 9 · Du vol libre au chrono

## Essayer les courses

Dans le lanceur, choisis **Vol → Vulkan → Paris ou Perth → Défis chrono**. Le menu **Image** conserve les profils de vol libre, dont les trois niveaux Extrême. Le réglage à 110 % calcule l’image et le reflet à 2 112 × 1 320 sur un écran de 1 920 × 1 200. Les courses urbaines fonctionnent aussi en OpenGL. Le parcours du Val d’Or et la consultation des relectures dans la Blackbox continuent d’utiliser OpenGL.

Choisis le fantôme et pars en Sport FPV. Le franchissement de la porte turquoise déclenche le chrono. Les trois portes suivantes mesurent chacune un secteur. Après un parcours complet réussi sans assistance, les records et médailles sont disponibles avec les deux moteurs. Le fantôme suit le chrono et n’entre pas en collision avec les objets de la scène. Les [temps de référence et le partage](../v71/README.md) sont communs aux cinq circuits.

| Action sous Vulkan | Clavier | Manette |
|---|---|---|
| Basculer entre le défi et son départ en vol libre | F4 | L1 + Carré ou LB + X |
| Reprendre le secteur hors classement | R | Carré ou X |
| Refaire tout le parcours au bilan | Entrée | Croix ou A |
| Exporter un vol éligible depuis le bilan | E | R1 ou RB |
| Revenir au lanceur depuis une session ouverte par celui-ci | Échap puis B | Options puis Carré ou Start puis X |

Une référence importée en déposant un fichier `.ikg` sur le lanceur ne remplace jamais le record personnel. L’essai automatique du fantôme s’effectue en mémoire et ne délivre aucune médaille.

## Mesurer un vol prolongé

Les cinq [trajets de référence](../../src/endurance.hpp) durent 120 secondes chacun. Un contrôleur suit des consignes de trajectoire en actionnant les manches toutes les huit étapes physiques. Le moteur intègre exactement 57 600 étapes par trajet. Le temps de rendu détermine combien de pas de 1/480 s ont été demandés depuis la dernière image. Un retard de présentation ne supprime aucun pas. Chaque passage comprend un tonneau et un flip. Il s’agit d’un pilotage programmé, distinct des essais à la main.

| Vol | Début du tonneau | Début du flip | Début du contrôle de stabilité |
|---|---:|---:|---:|
| Rivoli, neige | 44 s | 91 s | 14 s |
| Seine, pont d’Iéna | 60 s | 77 s | 5 s |
| Montmartre, parvis | 35 s | 82 s | 9 s |
| Perth, pluie | 32 s | 60 s | 7 s |
| Val d’Or, chalet | 31 s | 86 s | 6 s |

Les contrôles matériels demandent un affichage Wayland de 1 920 × 1 200 et le périphérique physique configuré. Sur le ThinkPad de développement, vérifier le [relais local](../v16/relais-780m.md) et la disponibilité de l’écran avant de lancer les cinq vols.

```sh
python3 tools/codex_780m.py etat
python3 tools/codex_780m.py demander --attendre --passes 1 --sdl-gpu --vols-longs
```

Conserver le numéro de demande. En cas d’interruption de la lecture, utiliser `python3 tools/codex_780m.py attendre IDENTIFIANT --delai 1200`. Avant de déclencher le chrono, le jeu attend que la surface de rendu et la fenêtre soient toutes deux en plein écran à 1 920 × 1 200 pendant au moins 120 ms. Il répète cette vérification après le chargement de la carte. La perte du premier plan, un redimensionnement pendant la mesure ou Échap interrompt le contrôle. Les temps de chargement et cette vérification préalable restent hors du chrono.

Les fichiers `runs/endurance-*` contiennent les temps, les positions, les étapes de calcul et les dimensions des cibles de rendu. Le [lecteur](../../tools/validation_vol.py) recoupe les horloges, la durée simulée, les retournements, la définition, les identifiants du périphérique et les empreintes des fichiers. Le P99 est la durée sous laquelle se trouvent 99 % des images. Le temps passé à attendre la file graphique côté CPU ne donne pas sa durée d’exécution sur le GPU.

## Stabilité de l’image

Les transitions des secteurs éloignés de Perth sont décalées dans l’espace pour éviter de remplacer tout un front de bâtiments au même instant. Le calcul du reflet tient compte de l’orientation de la caméra en tonneau. Le filtrage du feuillage et des détails de façade vise à préserver le relief des matériaux à distance.

Après chaque vol, une seconde simulation produit les captures, le contrôle du mouvement et les séquences de défis. Elle reste hors chronomètre. Le [suivi temporel](../../src/gpu/flight_stability.hpp) projette les points visibles sur l’image précédente et la suivante. Il rejette les fortes ruptures de profondeur et conserve 30 comparaisons sur une demi-seconde. Le résidu représente la variation de luminance entre les deux intervalles, sur une échelle de 0 à 255 par image. On compte les résidus supérieurs à 16 et on conserve un indicateur de détail pour détecter un éventuel flou.

Sur la Seine, à Perth et au lac, la caméra fixe observe également 162 000 pixels par image pendant une seconde. Cette zone comprend le mouvement naturel des vaguelettes et les reflets. Une variation peut donc correspondre à un mouvement légitime. Ces échantillons ne permettent ni d’isoler tout le scintillement ni de certifier son absence pendant les dix minutes de vol.

## Contrôle visuel sans utiliser l’écran

Le mode d’inspection dessine le même vol Acro sur une image Vulkan hors écran. Il est lancé séparément et n’est jamais sélectionné automatiquement en cas de perte du premier plan. Le jeu garde ses vérifications du modèle de Radeon au démarrage et à la fin de chaque contrôle. Il ne consulte ni la caméra de l’ordinateur ni le contenu du bureau.

Sur le ThinkPad, après confirmation du [relais local](../v16/relais-780m.md), avec FFmpeg et FFprobe disponibles, demander une seule série.

```sh
python3 tools/codex_780m.py demander --attendre --passes 1 --sdl-gpu --inspection-fpv
```

Le contrôleur applique les mêmes commandes que pendant la mesure. Chaque film de deux minutes contient 3 600 vues sans son à 1 920 × 1 200, avec 16 pas de physique entre deux images. La cadence de lecture de 30 images/s est fixée pour le fichier. Elle ne modifie aucun profil du jeu et n’évalue pas sa fluidité. Chaque vue correspond à une pose calculée. Le fichier CSV consigne le pas, la position, la vitesse, l’inclinaison et les effectifs de la scène. Les vérifications rejettent notamment une inversion manquante, un saut de position, une cible de rendu différente ou un fichier vidéo tronqué.

Les fichiers `inspection-*` et les relevés chronométrés `endurance-*` sont distincts. Les deux modes vérifient également le suivi de la géométrie, l’eau et les cinq défis urbains. Les courses de contrôle sont assistées, hors classement et sans écriture de fantôme, médaille ou record personnel. L’essai des récompenses et du partage s’effectue séparément sur un profil temporaire.
