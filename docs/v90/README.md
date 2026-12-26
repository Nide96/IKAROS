# Du Louvre aux gares à hauteur de rue

[Gares](gares.md) · [Quais](quais.md) · [Sentier](sentier.md) · [Marais](marais.md) · [Bilan des stations](bilan.csv)

Pour une première visite, lancer `./jouer.sh --vulkan --extreme-110 --panoramas` depuis la racine du jeu. Rester à hauteur des vitrines et tourner à droite à la première galerie transversale. Revenir par la galerie des Variétés pour recroiser la nef. Les quatre galeries latérales s’ajoutent au parcours de vol libre. Le défi des Grands Boulevards garde son tracé.

## Ce qui a changé

| Secteur | Où regarder | Calque, nombre de nouveaux blocs |
|---|---|---|
| [1ᵉʳ · Quais](quais.md) | Le trottoir au-dessus de la trémie, les soutènements des Tuileries, l’allée du Bord de l’Eau et la rampe du port | `quais.ikh`, 5 |
| [2ᵉ · Panoramas](sentier.md) | Les galeries Montmartre, des Variétés, Feydeau et Saint-Marc, leurs six verrières et 37 vitrines. Deux croisements ouverts dans la nef | `sentier.ikh`, 39 |
| [3ᵉ · Marais](marais.md) | Les 17 porches, 63 marches et 11 devantures, dont la Maison de la Poésie et Pep’s. Le portail des Archives reste fermé | `marais.ikh`, 73 |
| [10ᵉ · Gares et canal](gares.md) | Les pentes de Saint-Vincent-de-Paul, les deux niveaux de la promenade Haendel et les porches de Goublier, de l’Industrie et de Dubail | `gares.ikh`, 17 |

La carte passe de 53 672 à **53 806 blocs**. Les corrections restent locales. Les pentes d’accès, les ouvertures et les parois principales servent au rendu et aux collisions. Les petites garnitures utilisent les distances de détail du moteur. Les formes masquées par les toits et la décoration des boutiques sont en partie interprétées. Les fiches donnent les références OSM, IGN et photographiques et précisent les limites par ouvrage. Aucune photographie de référence n’est copiée dans le jeu.

## Les 652 positions de départ

Les [alertes antérieures](../v89/alertes.csv) et le [nouveau relevé](alertes.csv) utilisent le même extrait OSM, la même [sonde](../v88/sonde.cpp) et les mêmes [critères](../v88/releve.py). Sur 48 826 positions, 474 sans cinq mesures de sol restent exclues. Une variation longitudinale de 30 cm sur deux mètres, un écart de 45 cm entre l’axe et un côté à deux mètres ou un contact du drone sur une corde de deux mètres à 1,80 m du sol suffisent à déclencher le signal. Une position compte une fois, même si plusieurs critères sont réunis.

| Secteur | Mesurées | Alertes avant | Levées | Nouvelles | Alertes après | Contacts avant | Contacts après |
|---|---:|---:|---:|---:|---:|---:|---:|
| 1ᵉʳ | 13 207 | 423 | 188 | 1 | 236 | 105 | 105 |
| 2ᵉ | 8 931 | 71 | 47 | 0 | 24 | 34 | 20 |
| 3ᵉ | 9 097 | 46 | 39 | 0 | 7 | 41 | 2 |
| 10ᵉ | 17 117 | 112 | 47 | 0 | 65 | 56 | 45 |
| **Total** | **48 352** | **652** | **321** | **1** | **332** | **236** | **172** |

Le [registre avant et après](bilan.csv) contient les 652 stations initiales et la nouvelle station sur la rampe. Les 332 signaux actuels comprennent 331 anciennes positions et cette seule apparition. Aucune nouvelle collision détectée. L’écart transversal de 66,6 cm au [Port du Louvre](quais.md) correspond au changement de niveau entre la rive basse et la rampe. Le seuil d’atterrissage de 10° reste dépassé localement sur la pente vers l’eau.

La [sonde complémentaire](sonde.cpp) cherche un bloc qui explique chaque contact. Elle retient le premier bloc compatible, ou le maillage résident s’il suffit à expliquer le contact. Il reste 96 contacts avec des structures, 63 avec des arbres, 11 avec des détails et 2 avec la géométrie résidente. Les 160 autres signaux portent uniquement sur le relief. Les colonnes `decalage_m` donnent la première corde libre testée à −0,50, +0,50, −1, +1, −1,50 et +1,50 m, en remontant à 1,80 m au-dessus du terrain local. Le signe positif suit le vecteur (−dz, dx) dans le repère du jeu. Le tiret indique qu’aucun décalage n’a été trouvé ou que l’axe est déjà libre. **117 contacts sur 172** ont une alternative locale. Deux mètres libres ne garantissent pas la traversée de toute la voie.

## Seuils et vitrines

Les premières captures Vulkan ont révélé des bretelles d’asphalte sur les trottoirs. Le [correctif du masque de voirie](../../tools/paris_seuils90.py) modifie 2 378 cellules de 14 dalles de `streets.iks`. Il atténue les marquages routiers près de neuf seuils et sur douze tronçons piétons. Les traces OSM, les voies de circulation et les composantes de position des murs et des arbres restent inchangées. Les anciens seuils de Brady, Béranger et Sainte-Foy sont retestés.

La vitrine du nœud 8983913417 est décalée de 80 cm le long du mur rue Saint-Marc. Celle du nœud 6959636228 est décalée de 70 cm près du passage de l’Ancre. Le [générateur](../../tools/storefronts.py) garde leurs nœuds et leurs catégories. L’index du jeu utilise les nouveaux centres. Les deux positions du [plan Centre-Nord](../v82/Paris-Centre-Nord.html) sont à jour. Le [test des devantures](../../tests/storefront.cpp) contrôle ces deux façades tous les 2 cm sur 4,56 m de large, y compris les appuis du seuil et les contacts à trois hauteurs. Le jeu garde 692 devantures indexées à Paris et 138 à Perth. Les vitrines propres aux galeries sont modélisées à part.

## Priorités suivantes

1. **Port du Louvre et Canopée.** Séparer tabliers, terrain et murs avant toute intervention sur les 68 positions du port. Recaler les deux axes de 2016 de la Canopée sur les accès et les niveaux des commerces. Leurs 31 contacts ne justifient pas de supprimer les boutiques.
2. **Galeries du Caire.** Relever les six contacts et la hauteur des deux niveaux depuis les rues. Le passage Sainte-Foy garde ses treize marches.
3. **Place Raoul-Follereau.** Examiner le chemin métallique et les accès de la dalle avant les voies hautes du canal et le passage du Prado.
4. **Marais.** Contrôler en vol au ras des marches du Maure puis aux portes des Archives. Distinguer une difficulté de pilotage d’une erreur de géométrie.

## Reproduire les calques

Les quatre générateurs partent du même état après `templecour.ikh`. L’[assemblage](../../tools/paris_quartiers90.py) décale les nouveaux indices et refuse les reprises concurrentes d’un bloc. Le fichier `marais.ikh` isolé ne doit pas être copié directement sur la carte assemblée.

```sh
py=python3
export PYTHONPATH="tools${PYTHONPATH:+:$PYTHONPATH}"
osm=.work/phase3-023/furniture/paris.osm.pbf
d=.work/controle90
mkdir -p "$d"
for nom in gares quais sentier marais
do
  "$py" "tools/paris_${nom}90.py" --out "$d/$nom.ikh"
done
"$py" tools/paris_quartiers90.py "$d/gares.ikh" "$d/quais.ikh" "$d/sentier.ikh" "$d/marais.ikh" --out "$d/assemblage"
"$py" tools/paris_seuils90.py assets/paris/streets.iks --out "$d/streets.iks"
for nom in gares quais sentier marais
do
  cmp "$d/assemblage/$nom.ikh" "assets/paris/$nom.ikh"
done
cmp "$d/streets.iks" assets/paris/streets.iks
```

Le [contrôle différentiel](controle.py) utilise deux exécutables de `docs/v90/sonde.cpp`, compilés avec les en-têtes avant et après les quatre ajouts. La première version du chargeur s’arrête au calque 108 et la seconde au 112. Les 108 premiers calques restent identiques. La sonde rééchantillonne les coordonnées non arrondies et refuse tout désaccord avec les deux CSV.

```sh
g++ -std=c++20 -O2 -Isrc docs/v88/sonde.cpp -lz -o "$d/terrain"
"$py" docs/v88/releve.py "$osm" "$d/terrain" "$d/alertes.csv" "$d/axes.json"
cmp "$d/alertes.csv" docs/v90/alertes.csv
g++ -std=c++20 -O2 -Isrc docs/v90/sonde.cpp -lz -o "$d/apres"
g++ -std=c++20 -O2 -I.work/gares90/base docs/v90/sonde.cpp -lz -o "$d/avant"
"$py" docs/v90/controle.py "$osm" "$d/avant" "$d/apres" "$d/bilan.csv"
cmp "$d/bilan.csv" docs/v90/bilan.csv
```

Le répertoire `.work/gares90/base` est une copie de travail locale des en-têtes antérieurs. Après une modification de carte ou de devantures, reconfigurer CMake et [recalculer les sondes de lumière](../v82/controle.md) à partir des ressources définitives. Le moteur, les trois cartes, les défis existants, la physique à 480 Hz et les commandes de vol sont conservés.

## Validation locale du 26 décembre 2026

Les 158 tests CTest et 185 tests Python ont réussi. Les 251 empreintes du manifeste ont été vérifiées après recalcul de l’éclairage Embree de Paris et de Perth. La génération reproduit à l’octet près les quatre calques assemblés, le masque de voirie et les deux CSV de contrôle.

La première passe de repérage et la passe définitive utilisent la Radeon 780M sous Vulkan, en Extrême 110 % avec TAA hors écran. La seconde couvre les trois départs, 200 lieux parisiens et 168 vues de détail. Le comparateur propose 27 cadrages et dix paires Vulkan dans « Trottoirs ». À la Maison de la Poésie, les deux captures Vulkan étaient identiques. Seule la comparaison géométrique y est proposée en plus du rendu final. Ces contrôles ne mesurent ni la fluidité en vol ni le scintillement en mouvement.
