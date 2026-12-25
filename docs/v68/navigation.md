# IKAROS 0.23 · À pied jusqu’à la terrasse

Près de la fontaine des Innocents et sur la promenade d’Elizabeth Quay, une personne peut rejoindre l’une des deux places en bout de rangée. Le trajet long longe les trois tables. Le client arrive par le côté de la chaise, puis emprunte le même passage en sens inverse à son départ. Les deux options de chaque ville commencent au même endroit.

## Quatre trajets intégrés

Le [générateur](../../tools/phase5_navigation.cpp) calcule les parcours sur processeur avec [Recast Navigation 1.6.0](https://github.com/recastnavigation/recastnavigation/releases/tag/v1.6.0). Le jeu lit les [185 points de passage](../../src/terrace_paths.inc) et leur distance cumulée. La [scène de la terrasse](../../src/terrace_arrivals.hpp) choisit la place et règle l’allure. Le moteur, les contacts et les relectures fonctionnent sans Recast ni accès au réseau.

| Terrasse | Place | Longueur jusqu’au siège | Points | Distance minimale à une autre chaise |
|---|---|---:|---:|---:|
| Innocents | Première table | 7,087 m | 37 | 1,560 m |
| Innocents | Troisième table | 14,910 m | 66 | 0,879 m |
| Elizabeth Quay | Première table | 4,486 m | 27 | 1,560 m |
| Elizabeth Quay | Troisième table | 11,973 m | 55 | 0,882 m |

Les distances aux chaises sont mesurées entre l’axe du trajet et le centre de l’assise, en projection horizontale. Les longueurs incluent le dernier segment latéral de 84 cm. Le geste pour s’asseoir peut déplacer légèrement le corps vers l’avant pendant le transfert.

## Du sol à la chaise

Chaque zone couvre **10 × 18 m** dans le repère de la table centrale. Sur une grille de 8 cm, le générateur sonde les surfaces de collision de [Paris](../../assets/paris/NOTICE.txt) et de [Perth](../../assets/perth/NOTICE.txt) avec `perthMap(paris).below` et `intersects`. Il écarte les toits, l’eau, les obstacles, les surfaces sans appui et les hauteurs à plus de 25 cm de celle de la table centrale. Il réserve les [tables et les six sièges](../../src/terrace.hpp), y compris les places libres, ainsi que les emprises du [mobilier urbain](../v66/mobilier.md).

L’outil ajoute les cellules retenues à Recast par tranches verticales de 1 cm. Il limite les marches à 5 cm, retire une bande de 40 cm le long des obstacles, puis calcule les régions et leurs polygones. Sur 28 125 cellules par ville, Paris en conserve 20 251 avant ce retrait et Perth 27 156. Le maillage final compte respectivement 102 et 63 polygones.

[DetourCrowd](https://recastnav.com/classdtCrowd.html) guide un piéton de 34 cm de rayon, par pas de 50 ms, vers un point à 1,68 m du siège. Le générateur retient une position après chaque déplacement supérieur à 24 cm, arrondit le dernier virage sur 16 intervalles et reprend la hauteur du sol du jeu. L’avant-dernier point est à côté de la chaise. Le dernier est exactement au centre de l’assise. La [transition du personnage](../../src/terrace_arrivals.hpp) prend alors le relais. Ce périmètre reste à l’écart des portes et des passages piétons.

## Essai à contre-sens

Le premier essai à vitesse identique a bloqué deux marcheurs face à face sur le trajet long parisien. Après 30 s, il restait environ 7,5 m à chacun. Le générateur applique désormais une priorité. Si la distance totale restant à parcourir diminue de moins de 12 cm en une seconde, que les marcheurs sont à moins de 1,90 m l’un de l’autre et qu’il reste plus de 2 m au total, celui qui sort vise un point libre décalé de 1,05 m. Il reprend sa destination depuis sa position courante après le passage de l’autre.

Les **huit croisements** suivants ont abouti. La personne qui entre avance à 1,31 m/s au maximum. Chaque colonne indique la plus petite distance entre les centres des deux marcheurs.

| Trajet | Retour à 1,31 m/s | Retour à 1,08 m/s |
|---|---:|---:|
| Innocents court | 1,515 m | 1,625 m |
| Innocents long | 1,426 m | 1,528 m |
| Elizabeth Quay court | 1,502 m | 1,603 m |
| Elizabeth Quay long | 1,397 m | 1,636 m |

La priorité est intervenue une seule fois, sur le trajet long parisien à vitesse identique. Ce croisement s’est terminé en 17,5 s. Le générateur refuse un déplacement de 8 cm ou plus en un pas de 50 ms, une arrivée à plus de 8 cm de la cible, un chemin partiel ou un délai dépassant 30 s. Les croisements servent à éprouver les passages hors ligne. **Seule la marche individuelle alimente le jeu.** En cas d’échec, le script s’arrête et les parcours déjà intégrés restent disponibles. La navigation dynamique généralisée à la ville sort du périmètre de cet essai.

## Contrôles sur processeur

Le [test des trajets](../../tests/terrace_paths.cpp) compare les quatre parcours au sol sur **2 058 points** espacés de 2 cm au plus. L’écart vertical maximal atteint 3,512 mm à Paris et 0 mm à Perth. Le test vérifie les obstacles avec un rayon horizontal de 36 cm, contrôle les meubles sur la partie marchée et vérifie que le transfert final rejoint le siège par le côté.

Pendant 120 s par ville au soleil puis sous la pluie, toutes les 50 ms, le test mesure la distance entre chaque passant proche et le point le plus proche de l’un ou l’autre trajet. Il examine les deux parcours entiers, indépendamment de la place effectivement choisie à cet instant. Sur 68 876 positions relevées, le minimum horizontal atteint **4,155 m à Paris** et **2,164 m à Perth**. Les cyclistes, les chiens et les véhicules disposent de contrôles séparés. Ces vérifications fonctionnelles sur CPU ne mesurent ni la fluidité ni le rendu graphique.

## Reproduire les calculs

Depuis la racine du dépôt, le contrôle des parcours intégrés utilise uniquement les dépendances habituelles du jeu.

~~~sh
cmake --build build --target terrace_paths_test
ctest --test-dir build --output-on-failure -R '^terrace_paths$'
~~~

Pour refaire la génération, télécharger une fois les sources de [Recast, Detour et DetourCrowd](https://github.com/recastnavigation/recastnavigation/tree/v1.6.0) de Mikko Mononen et des contributeurs du projet, sous [licence zlib](https://github.com/recastnavigation/recastnavigation/blob/v1.6.0/License.txt). Le [script](../../tools/phase5_navigation.sh) vérifie l’empreinte SHA-256 avant extraction. Il utilise CMake, Ninja, un compilateur C++20, GLM et zlib. Toute la préparation se fait dans le dossier de travail, sans installation système.

~~~sh
d=.work/phase5-023/navigation
mkdir -p "$d"
curl --fail --location --show-error \
  https://codeload.github.com/recastnavigation/recastnavigation/tar.gz/refs/tags/v1.6.0 \
  --output "$d/recast-v1.6.0.tar.gz"
bash tools/phase5_navigation.sh
~~~

Les exécutions suivantes de `bash tools/phase5_navigation.sh` fonctionnent hors ligne. Le script compare le fichier produit à l’exemplaire intégré et rejoue les contrôles. Les relevés se trouvent dans `generation.log` et `check.log` sous le même dossier de travail. Avec GCC 16.2.1, deux générations ont reproduit les quatre parcours octet pour octet.

| Fichier | SHA-256 |
|---|---|
| Archive amont v1.6.0 | `d48ca0121962fa0639502c0f56c4e3ae72f98e55d88727225444f500775c0074` |
| `src/terrace_paths.inc` | `9f30f504f971049a6a698d5e9b202fa65412bf738f011cbafc6685288e6e799d` |
