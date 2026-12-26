# Le Forum des Halles à hauteur de rue

Relevé du 26 décembre 2026 après le [centre nord](../v82/README.md) et le [canal Saint-Martin](../v82/canal.md).

## Vol libre depuis le jardin

```sh
./jouer.sh --vulkan --extreme-110 --paris 21
```

Entrer sous la Canopée depuis le jardin Nelson-Mandela. Les deux terrasses se trouvent aux angles côté jardin. Au niveau de la rue, chaque aile abrite quatre petites boutiques puis deux grandes le long du pan oblique. Les deux portes culturelles restent fermées. L’axe vers Pierre-Lescot, les escaliers et les passerelles restent libres.

| Secteur | Repères en allant vers Pierre-Lescot |
| --- | --- |
| Aile nord, à gauche | Café des Halles, Silhouette, Sillon, Élan, Thé des Cimes et Sillage |
| Aile sud, à droite | Sucre Fin, Trame, Page Libre, Cuir et Toile, Feuillages et P’tit Train |
| En contrebas, côté est | [Sept magasins du patio](../v82/Forum-des-Halles.html) de Papier 7 à Pli Pop, derrière les poteaux de la coursive |

Dix-neuf magasins ont un intérieur accessible. Seize vitrines fixes habillent les retours des ailes, les façades extérieures et les travées plus étroites. Douze clients suivent les nouveaux rayons, quatre autres prennent un café à deux des six tables. Les quinze personnages du patio et les vingt-huit promeneurs des coursives restent en place dans leurs secteurs respectifs.

## Repères et interprétation

- Les [relevés des Halles](../v57/halles.md) fixent la structure et les repères locaux. Le toit conserve la grille issue du LiDAR HD IGN. Les commerces s’appuient sur les poteaux existants et la pente du sol. Le [plan de la Ville de Paris](https://cdn.paris.fr/paris/2020/02/26/dd69320734da50ec548ac9023fafb002.pdf#page=4) du dossier de permis de 2010 donne l’organisation des ailes et la place des équipements culturels. Ce plan précède la construction.
- Les [photos de Sergio Grazia](https://divisare.com/projects/320214-berger-anziutti-sergio-grazia-la-canopee) et la [vue Panoramax IGN du 3 septembre 2025](https://panoramax.ign.fr/#pic=e7a14ea9-dd2c-46a6-a666-bb6cc0c60111) guident les alignements, le vitrage et le retrait des façades. Les [photos de la brasserie côté jardin](https://www.parisladouce.com/2017/05/mes-adresses-champeaux-une-brasserie.html) inspirent les terrasses. Aucune de ces photos n’est embarquée dans le nouveau calque.
- Le nombre, les largeurs et la profondeur des cellules, les enseignes, les rayons, les terrasses et les animations relèvent de la création. Le patio conserve la cote de simulation Y = 1,12 m. La galerie inférieure est une interprétation locale du Forum. Les autres niveaux souterrains ne sont pas reconstitués.

## Géométrie et collisions

Le [générateur](../../tools/paris_forum.py) remplace uniquement les dix triangles de cinq panneaux existants, identifiés par leurs extrémités et leurs cotes. Il échoue si le nombre de correspondances change. Dans le patio, les sept seuils passent de u = 55 à 63 m. Le sol se prolonge derrière l’ancienne paroi située à u = 59 m. Le retrait dégage quatre mètres de galerie couverte devant les commerces. La signalétique, les plafonds et le mobilier restent en dehors des axes de vol vérifiés.

Le [plan](../../tools/paris_forum_plan.py) et la [table des entrées](../../src/forum_doors.inc) partagent les mêmes axes. Les [rayons et vitrines](../../tools/paris_forum_commerces.py) et les [terrasses](../../tools/paris_forum_terrasse.py) réservent les petits objets aux distances proches. Les [clients](../../src/forum.hpp) utilisent la même horloge pour l’affichage et les collisions. Le volume de lumière indirecte du Forum comporte 59 × 17 × 109 sondes.

| Calque | Premier bloc ajouté | Blocs ajoutés |
| --- | ---: | ---: |
| forum.ikh | 52 875 | 31 |
| bassins.ikh | 52 906 | 12 |
| canaldetail.ikh | 52 918 | 4 |

La carte atteint 52 922 blocs. Le Forum remplace aussi quatre blocs de la structure. Les deux calques du canal ont été régénérés dans l’ordre. Leurs données géométriques restent identiques après prise en compte du décalage d’indices. Les 361 devantures de rue du chantier précédent sont comptées séparément.

## Reproduire et vérifier

Utiliser les [prérequis du centre nord](../v82/controle.md) à la racine du jeu. Le dossier temporaire permet de tester les trois calques sans écraser la carte jouable.

```sh
out=$(mktemp -d)
cp -a --reflink=auto assets/paris "$out/"
export PYTHONPATH="tools:${PYTHONPATH:-}"
python3 -B tools/paris_forum.py --source "$out/paris" --out "$out/paris/forum.ikh" --doors "$out/forum_doors.inc"
python3 -B tools/paris_bassins.py .work/phase3-023/furniture/paris.osm.pbf --source "$out/paris" --out "$out/paris/bassins.ikh"
python3 -B tools/paris_canal_detail.py --source "$out/paris" --out "$out/paris/canaldetail.ikh"
cmp src/forum_doors.inc "$out/forum_doors.inc"
for name in forum bassins canaldetail
do
    cmp "assets/paris/$name.ikh" "$out/paris/$name.ikh"
done
```

En cas d’intégration de nouvelles cotes, reconfigurer CMake et [recalculer la lumière de Paris et Perth](../v82/controle.md) avant de reconstruire les exécutables et de vérifier le manifeste.

```sh
ctest --test-dir build --output-on-failure -R '^(forum|forum_surface|halles|halles_social|chatelet|canal|canal_walks|canal_footbridge|cadet_walks|gpu_local|local_bake)$'
sha256sum --quiet -c packaging/linux/SHA256SUMS
```

Les [contrôles du patio et des clients](../../tests/forum.cpp) et les [contrôles de surface](../../tests/forum_surface.cpp) totalisent 2 062 balayages dans les deux sens, obstacles compris. Sur 120 secondes simulées, ils vérifient 12 960 positions du corps et du sol, 8 160 positions de sacs, 14 805 appuis au sol et 2 400 poses assises. La [visite de Châtelet](../v79/README.md) traverse la Canopée au-dessus du patio. L’examen des intérieurs en vol libre reste distinct.

## Vérification du 26 décembre 2026

Les 135 tests CTest et 171 tests Python ont réussi. Les 225 empreintes de distribution sont conformes. La régénération du calque et des entrées redonne des fichiers identiques octet pour octet. Un contrôle CPU complémentaire de 288 balayages sur les seize vitrines fermées a confirmé le contact dans les deux sens.

Le relais du ThinkPad a validé la visite sur AMD Radeon 780M Graphics (RADV PHOENIX). Les trois contrôles et le rapport identifient le même périphérique Vulkan. En plein écran 1 920 × 1 200, profil Moyen dynamique, MSAA 4× et TAA, les 7 200 images sont restées au premier plan. La trace de 120 s est identique à la référence physique CPU, dont 1 920 images dans le secteur Forum. Cette visite ne chronomètre pas le rendu. Le passage précédent a été écarté car la notice des données avait changé pendant le vol.
