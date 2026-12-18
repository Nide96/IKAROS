# IKAROS 0.3.0 • Swan River

## Première carte urbaine

Le pont d’Elizabeth Quay, à Perth, devient un terrain d’exercice FPV. Le ponton de départ se trouve 29 m au sud de la première balise. On peut explorer un disque de 1 km de rayon autour du centre du parcours et monter à 500 m au-dessus de la Swan. Ces limites sont des choix de simulation. Le décor s’étend au-delà pour dessiner l’horizon.

Le huit est défini en mètres dans le repère local de la carte. X indique l’est, Y la verticale et Z le sud. Son centre est (76, 2, −75) et le ponton culmine à 1,20 m. Les 37 balises sont échantillonnées sur une boucle paramétrique de 29 m et 15 m de demi-amplitudes. Il faut s’approcher à moins de 2,35 m de chaque point dans l’ordre. Le dernier referme la boucle. Un posé en douceur sur le H termine cet exercice. On peut aussi quitter la ligne et voler librement.

La démonstration utilise un asservissement de vitesse et les quatre commandes du drone à 480 Hz. La prise de contrôle garde la position, la vitesse, le mode de vol et la batterie. Le parcours de mesure graphique est distinct. Ses angles et sa durée sont imposés pour pouvoir comparer des profils.

## Deux vues en vol

Images calculées par IKAROS hors écran avec Mesa llvmpipe à 125 % en 1 920 × 1 200. Les rendus montrent Elizabeth Quay à 112 m puis le passage à 2 m de la Swan. Données © contributeurs OpenStreetMap, Perth Synthetic Reality et sources détaillées dans [NOTICE.txt](../../assets/perth/NOTICE.txt).

![Survol à 112 m au-dessus de la Swan](perth-ville-125.png)

![Approche du pont à deux mètres au-dessus de la rivière](perth-pont-125.png)

## Données et fonctionnement hors ligne

Les fichiers [quay.ikp](../../assets/perth/quay.ikp), [groves.ikg](../../assets/perth/groves.ikg) et [central.ikt](../../assets/perth/central.ikt) sont livrés avec le jeu. Le chargement commence lors de la première sélection de Perth. Aucun script de téléchargement ne s’exécute dans le jeu.

La carte provient de la scène portable v1.0.0 de [Perth Synthetic Reality](https://github.com/elcronos/perth-synthetic-reality/releases/tag/v1.0.0). La base géographique adaptée conserve l’ODbL 1.0. Données © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright). Les crédits du relief, des bâtiments et du ciel sont regroupés dans [NOTICE.txt](../../assets/perth/NOTICE.txt) et [CREDITS.md](../../assets/perth/CREDITS.md).

Pour reconstruire la base depuis les fichiers géographiques de la publication amont, utiliser Python 3.11 ou plus récent avec NumPy et Pillow. Le premier script accède à Internet si des couches manquent dans le cache. Les empreintes de fichiers sont vérifiées avant conversion. La deuxième commande régénère les fichiers embarqués.

```bash
python3 -B tools/perth_fetch.py
python3 -B tools/perth_pack.py
sha256sum assets/perth/quay.ikp assets/perth/groves.ikg assets/perth/central.ikt
```

Le format IKP1 est un flux gzip en petit-boutiste. Les douze premiers octets contiennent la signature, le nombre de cellules et le nombre de sommets non indexés. Chaque cellule stocke quatre longueurs cumulées en entiers de 32 bits. Les sommets de 24 octets conservent les positions en flottants de 32 bits, les normales signées, les matériaux, les couleurs, les paramètres de façade et des coordonnées UV de 16 bits. Le flux se termine par un atlas de sol RGB8 de 3 072 × 3 072 et un ciel RGB8 de 2 048 × 512 avec compression de la dynamique par racine carrée.

Le flux gzip IKG1 contient les bornes de la couche arborée à remplacer, puis douze modèles. Chaque modèle indique son nombre de sommets et son nombre d’instances, puis stocke les sommets et huit flottants par arbre pour la position, la taille, l’orientation et la teinte.

Le flux gzip IKT1 contient la découpe centrale du sol à la résolution de la source. Il conserve 3 072 × 3 072 texels RGB8 couvrant 2 925 m de côté. Les deux bits de poids faible de chaque canal sont mis à zéro. Sa lecture est réservée au profil Élevé au-dessus de 100 %.

## Rendu et collisions

- Le paquet comprend 2 336 608 triangles répartis en 22 595 cellules. L’élimination hors champ et quatre niveaux de détail fonctionnent séparément pour la vue directe et le miroir. Les plages adjacentes sont regroupées avant le dessin OpenGL.
- L’indexation en mémoire conserve les discontinuités de normales, de matériaux et d’UV. Elle ramène les 7 009 824 entrées à 3 171 450 sommets distincts dans les tampons graphiques. Les six captures de contrôle à 960 × 600 ont conservé leur empreinte SHA-256 lors de ce changement.
- L’éclairage urbain utilise un ciel panoramique, un soleil fixe, une carte d’ombres précalculée et les reflets planaires de la rivière. L’eau conserve le souffle, les gerbes et l’immersion FPV. La profondeur sous l’eau est une approximation de 3 m.
- Le volume de collision du drone est une approximation ellipsoïdale. Une hiérarchie de volumes englobants indexe 1 648 488 triangles. Le calcul suit le segment entre deux pas et reste indépendant de la distance d’affichage. Une partie de la géométrie lointaine disparaît graduellement par groupes. Des changements de détail restent visibles.
- Le profil Élevé remplace les arbres simples par 7 045 instances de douze modèles avec sélection à distance. Le vent et le souffle déforment le feuillage. Les ombres statiques et les collisions utilisent les géométries simplifiées.
- Sur ce profil, les façades réfléchissent le ciel, avec une variation par vitre et des stores simulés. Le miroir de la Swan couvre 75 % de la définition sur chaque axe. Les ombres de contact sont calculées à partir de la profondeur. Sous 85 % de résolution interne, le miroir repasse à 50 % par axe et les ombres de contact s’arrêtent. Sous 80 %, le moteur désactive aussi le MSAA. Les instruments restent en pleine définition.
- Au-dessus de 100 % en Élevé, le miroir passe à la pleine résolution interne. L’atlas central double la densité de texels par axe. Le sol utilise un filtrage anisotrope jusqu’à 8× selon les capacités du pilote. Le calcul de diffusion de la lumière échantillonne la carte d’ombres en 16 points le long du rayon dans la ville. La distance d’affichage de la végétation augmente. La touche **U** choisit un plafond de 125 % ou de 100 %.
- Les voitures et bateaux sont fixes. Le rendu repose sur OpenGL 3.3 et les shaders d’IKAROS. Dans la version 0.3.0, seul le ponton permettait de se poser. La [version 0.3.1](../v031/README.md) étend les posés aux surfaces urbaines adaptées. Le vent est synthétique. Il ne reproduit pas l’écoulement réel entre les immeubles.
- Les archives identifient la carte avec le champ JSON `map` et les passages avec `beacons`. Les anciens journaux sans carte ouvrent le Val d’Or. Le CSV garde les unités et colonnes antérieures.


## Mesures graphiques du 17 décembre 2026

Chaque essai parcourt un huit au ras de la Swan pendant 22 secondes, puis prend de la hauteur pendant 8 secondes. Le chargement et cinq vues de préchauffage précèdent le chronométrage. La fenêtre demande un intervalle de présentation nul. Le test attend la fin des commandes GL à chaque image et compte les appels de présentation. Le passage à la vue aérienne reste inclus. La physique interactive et les entrées ne sont pas chronométrées par cette caméra automatique.

### Mesures Radeon 780M sur le ThinkPad P14s

Tests lancés depuis le terminal CachyOS du pilote. Le rendu utilise le pilote radeonsi, Mesa 26.3.2, OpenGL 4.6 et une fenêtre de 1 920 × 1 200. Les deux premiers essais précèdent l’ajout des effets du profil Élevé. Les fichiers texte sont accompagnés des relevés CSV image par image. Les trois séries complètes retenues font 30 secondes chacune. La colonne « reprises » compte les redémarrages de la mesure après un changement de fenêtre ou de focus.

| Profil | Définition interne | Reprises | Moyenne | 1 % bas | Pire image | Images au-delà de 40 ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| [Équilibré à 85 %, essai 1](radeon-780m.txt) | 1 632 × 1 020 | 3 | 624,50 FPS | 326,01 FPS | 4,274 ms | 0 / 18 736 |
| [Équilibré à 85 %, essai 2](radeon-780m-bis.txt) | 1 632 × 1 020 | 1 | 625,63 FPS | 308,28 FPS | 9,375 ms | 0 / 18 769 |
| [Élevé à 100 %, MSAA 4×](radeon-780m-eleve.txt) | 1 920 × 1 200 | 1 | 224,00 FPS | 117,44 FPS | 17,594 ms | 0 / 6 720 |

En Élevé, le miroir mesure 1 440 × 900. Le passage au ras de la Swan atteint 250,41 FPS et le survol de la ville 151,32 FPS. Le pilote a confirmé un intervalle de présentation de zéro. Les résultats décrivent le débit du rendu. L’écran du portable affiche au maximum 60 rafraîchissements par seconde. Une image dépasse 16,67 ms, la première du [relevé complet](radeon-780m-eleve.csv). Le seuil de 40 ms est tenu sur ces trajets. Le résultat ne prédit pas la fluidité de chaque vol libre.

Le compteur OpenGL `GL_TIME_ELAPSED` autour des commandes de rendu mesure 3,545 ms en moyenne et 8,706 ms au maximum pour le profil Élevé. Le chronomètre de la boucle couvre aussi les événements, la présentation et la synchronisation. Les deux durées se recouvrent. Le 1 % bas est l’inverse de la moyenne des durées du centième le plus lent, arrondi au nombre d’images supérieur.

Au premier essai Élevé, le gestionnaire de fenêtres est passé de 956 × 1 161 à 1 920 × 1 200 après la capture témoin. Le programme a recommencé le chronométrage en pleine résolution. Depuis, le programme refait également les cinq vues de préchauffage et la capture à chaque reprise. Ce correctif concerne la préparation du test.

Pour vérifier les trois séries depuis la racine du dépôt, exécuter `python3 -B tools/analyse_perth.py docs/v03/radeon-*.csv`. Le script recalcule les indicateurs, contrôle les numéros d’image, le nombre de durées supérieures à 40 ms, la durée de l’essai et les chronomètres OpenGL lorsqu’ils sont présents.

### Rendu logiciel sur le CPU

Mesa llvmpipe, LLVM 23.1.7, OpenGL 4.6, SDL hors écran. Fenêtre de 849 × 530. Le matériel AMD n’est pas utilisé dans ces séries. Les fichiers CSV du même nom contiennent toutes les durées mesurées.

| Version du moteur | Définition interne | Moyenne | 1 % bas | Pire image | Images au-delà de 40 ms |
| --- | --- | ---: | ---: | ---: | ---: |
| [Premier essai Équilibré](llvmpipe-initial.txt) | 721 × 450 | 10,82 FPS | 7,19 FPS | 140,87 ms | 325 / 325 |
| [Filtrage à distance](llvmpipe-filtre.txt) | 721 × 450 | 17,44 FPS | 9,09 FPS | 114,21 ms | 318 / 524 |
| [Équilibré à 85 %, sommets indexés](llvmpipe-equilibre.txt) | 721 × 450 | 29,81 FPS | 15,57 FPS | 65,54 ms | 340 / 895 |
| [Éco à 67 %, essai 1](llvmpipe-eco1.txt) | 568 × 355 | 58,94 FPS | 28,04 FPS | 37,07 ms | 0 / 1 769 |
| [Éco à 67 %, essai 2](llvmpipe-eco2.txt) | 568 × 355 | 59,22 FPS | 27,25 FPS | 43,66 ms | 3 / 1 777 |

Le [contrôle logiciel du profil Élevé](llvmpipe-eleve.txt) après le correctif de préchauffage active le MSAA 4× et les compteurs GL. Il atteint 5,135 FPS à 849 × 530 sur CPU. Les 155 images dépassent toutes le seuil de 40 ms dans cette configuration.

Le profil Éco raccourcit la portée du reflet et limite les détails lointains. Le premier essai Éco satisfait le seuil strict sur le parcours. La répétition le dépasse sur trois images. Ces mesures n’établissent aucune garantie pour la Radeon 780M ni pour les autres secteurs. La définition du bureau et celle du rendu interne sont inscrites dans chaque rapport.

### Contrôles de livraison

- [Sept suites CTest et contrôle SDL](verification.txt). Le test géométrique parcourt 4 801 positions du huit et traverse volontairement la pile centrale à grande vitesse. Il vérifie le changement de carte, le posé, l’eau, les archives et le réglage dynamique de résolution.
- [Vols à 480 Hz sous AddressSanitizer et UndefinedBehaviorSanitizer](asan-ubsan.txt). Les trois vols automatiques, avec des réglages de vent de 0, 1,25 et 4 m/s, valident le huit complet et le retour. Le contrôle des fuites est désactivé car LeakSanitizer n’arrive pas à inspecter les processus de cette session.
- [Galerie OpenGL à 1 920 × 1 200](galerie-1920.txt). Les neuf vues incluent les trois profils, la FPV, le menu et deux paires à 100 et 125 %. Les sept vues antérieures gardent leur empreinte SHA-256 après ajout du suréchantillonnage. Le test injecte des événements SDL pour vérifier la bascule de la démonstration vers le vol manuel. Aucun retour haptique physique n’est mesuré.
- [Reconstruction depuis les couches locales](conversion.txt). Deux conversions successives ont produit les mêmes empreintes SHA-256.
  - `quay.ikp` donne `69b77f8bf4f7d357710ccc410089b5ff2698bf3ae552f8f4986b946e3cbf0bc6`.
  - `groves.ikg` donne `32497a3f476ad765a38f8e9c51cde39ebe3840f5db52b6878d7f9f0afa4bd7aa`.
  - `central.ikt` donne `1f348afa53b8607a549ac6b793ee3125de28586e2eb1febe6e08b6e2bd2209d9`.
