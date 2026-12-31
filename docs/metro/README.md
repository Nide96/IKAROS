# Dernière rame · Barbès → La Chapelle

**IKAROS 0.70.0-rc.1** · [English](README.en.md) · [Installation Linux](../../README.md#jouer-sans-compiler) · [Toutes les commandes](../../README.md#commandes)

[![Une rame de la ligne 2 sort de Barbès au-dessus du boulevard de la Chapelle](images/viaduc.jpg)](images/viaduc.jpg)

La rame reste trois secondes à quai. Tu as ensuite **83 secondes** pour la suivre jusqu’à La Chapelle en mode Sport. La difficulté arrive à l’entrée de la station. Si tu attends que la cabine remplisse l’écran pour ralentir, tu es déjà trop près.

## Premier essai

1. Depuis l’accueil, presse **M** ou clique sur **Suivre la ligne 2**. Le raccourci manette est **L3**. Le défi demande Vulkan. Pour explorer sans score, choisis le départ libre de Barbès indiqué plus bas.
2. Au briefing, **M** agrandit la carte. Repère la courbe au-dessus des voies ferrées et le début du freinage. Reviens au plan puis lance le vol avec **Espace**, **Options** ou **Start**.
3. En vol, **Entrée**, **Croix** ou **A** donne le départ. Garde environ **6 m** entre toi et l’arrière du métro. Vise la cabine entière et surveille l’écart de vitesse. Corrige doucement dans le virage.
4. À La Chapelle, ralentis avant que la rame s’arrête. Le bilan distingue le suivi (40 points), le cadrage (25), la plus longue séquence sans interruption (20) et la fluidité (15).

| Croisement des deux rames | Relecture au même endroit |
| :---: | :---: |
| [![L’écart, la vitesse et la durée du suivi encadrent la cabine](images/mission.jpg)](images/mission.jpg) | [![La barre de lecture situe le croisement à 22 secondes](images/replay.jpg)](images/replay.jpg) |

**Revoir ton record.** À l’écran de départ ou au bilan, **Espace** (**Triangle** ou **Y**) relit ton meilleur vol enregistré. **P** met en pause, **←** et **→** déplacent la lecture de cinq secondes, **Espace** revient au jeu. Les 2 592 positions et le score sont conservés ensemble dans `local/derniere-rame.txt` sous le dossier du profil. À égalité, le premier vol reste enregistré. Saint-Lazare garde son propre record.

## Quatre escales en vol libre

La zone jouable de Paris passe de **53,81 à 62,85 km²**, soit **9,04 km² supplémentaires** depuis la 0.67.0. Les 95 départs numérotés restent en place. Dans le plan de vol, la recherche propose désormais 5 358 voies et 90 repères. Les extensions couvrent des **parties** des arrondissements, avec une brume progressive en bord de carte.

| 11ᵉ · Cirque d’Hiver | 12ᵉ · Gare de Lyon |
| :---: | :---: |
| [![Façade polygonale et entrée du Cirque d’Hiver](images/cirque.jpg)](images/cirque.jpg) | [![Parvis de la gare de Lyon et tour de l’horloge](images/lyon.jpg)](images/lyon.jpg) |
| 20ᵉ · Place Gambetta | 18ᵉ · Jules Joffrin |
| [![La fontaine et la mairie du 20ᵉ](images/gambetta.jpg)](images/gambetta.jpg) | [![Façade de la mairie du 18ᵉ à Jules Joffrin](images/mairie.jpg)](images/mairie.jpg) |

- **11ᵉ** · Cherche le Cirque d’Hiver, puis longe le boulevard Voltaire vers Saint-Ambroise et la place Léon-Blum. [Places](../../tools/paris_onze_places/README.md) · [Églises](../../tools/paris_onze_eglises/README.md)
- **12ᵉ** · Décolle du parvis de la gare de Lyon. Essaie la porte centrale du hall 1 à deux mètres du sol. Pour un second itinéraire, cherche le marché Beauvau ou le viaduc des Arts. [Gare et quartier](../../tools/paris_douze/README.md)
- **20ᵉ** · Passe la grille du Père-Lachaise en GPS ou pars de la place Gambetta. Repère la flèche de Notre-Dame-de-la-Croix. [Ménilmontant](../../tools/paris_vingt/README.md) · [Père-Lachaise](../../tools/paris_vingt_lachaise/README.md)
- **18ᵉ** · Remonte la rue du Mont-Cenis depuis Jules Joffrin. À la tombée du jour, descends à hauteur des vitrines. À Barbès, longe le viaduc et observe la cour de Lariboisière côté nord. [Rues du 18ᵉ](../../tools/paris_nord18/README.md) · [Ligne 2](../../tools/paris_ligne2/README.md)

| Horloge de la gare de Lyon | Rue du Mont-Cenis |
| :---: | :---: |
| [![Horloge vue à hauteur des toits à l’heure bleue](images/beffroi.jpg)](images/beffroi.jpg) | [![Vitrines éclairées de part et d’autre de la rue du Mont-Cenis](images/cenis.jpg)](images/cenis.jpg) |

**Décoller depuis ma rue.** Le point demandé peut être bloqué. Vérifie la distance proposée, puis appuie sur **F** ou **R3** pour voir le point voisin. **Entrée** le garde dans le plan, **Échap** annule. Si la suggestion est un départ officiel, **F** le sélectionne directement. Les collisions restent actives.

## Raccourcis depuis les sources

```bash
./jouer.sh --menu --derniere-rame
./jouer.sh --vulkan --derniere-rame
./jouer.sh --vulkan --barbes
./jouer.sh --vulkan --gare-de-lyon
./jouer.sh --vulkan --gambetta
./jouer.sh --vulkan --pere-lachaise
./jouer.sh --vulkan --jules-joffrin
./jouer.sh --vulkan --clignancourt
```

Pour une AppImage, remplace `./jouer.sh` par `./IKAROS-0.70.0-rc.1-x86_64.AppImage`. Avec Flatpak, utilise `flatpak run --user --branch=rc io.github.Nide96.IKAROS`. Les branches Flatpak partagent [le même profil](../../packaging/linux/README.md#flatpak-branches-and-shared-profile). Ferme les autres versions avant de jouer.

## Performances et limites

Une passe par parcours et par version de développement sur Radeon 780M, Vulkan Extrême 110 %, hors écran. Rendu interne 2 112 × 1 320, sortie 1 920 × 1 200, TAA et MSAA 4×. Les temps de capture sont exclus. Le P99 est le temps que 99 % des images ne dépassent pas.

| Parcours | Images par passe | FPS 0.69.1-dev | FPS 0.69.2-dev | P99 en 0.69.2-dev |
| --- | ---: | ---: | ---: | ---: |
| Barbès | 3 264 | 82,90 | 83,51 | 16,61 ms |
| Dernière rame | 5 182 | 81,41 | 81,14 | 15,39 ms |
| Ornano | 3 264 | 73,90 | 75,33 | 17,81 ms |

Le pic à Simplon atteint 24,49 ms. Les résultats des paquets RC1, du plein écran et des vols prolongés peuvent varier. Les rames suivent un mouvement simulé. Le tracé, les bâtiments et les intérieurs sont des reconstitutions pour le vol. Les doigts et la vaisselle des cafés restent simplifiés en gros plan.

Captures du jeu sous Vulkan. 11ᵉ, 12ᵉ, 20ᵉ et Jules Joffrin proviennent respectivement des versions 0.68.1-dev à 0.68.4-dev. Le métro et le Mont-Cenis proviennent de la 0.69.2-dev. © IGN · Ville de Paris / Immergis · © [contributeurs d’OpenStreetMap](https://www.openstreetmap.org/copyright) · ODbL 1.0 · © 2026 Codriver / 9570-6198 Québec inc. ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)). [Crédits et licences](../../CREDITS.md)
