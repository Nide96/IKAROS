# Paris · Périmètre des travaux et contrôle des rues

[Registre des positions](bilan.csv)

Dans la carte, saisir « Étienne-Marcel », puis choisir le carrefour. Pour isoler le travail de cette passe, conserver uniquement « Derniers travaux ». Cliquer sur un point de contrôle pour comparer les dénivelés et les contacts avant et après. Les présélections permettent aussi de remonter du Louvre aux gares par les Halles et les passages couverts.

## Comment lire le périmètre

Le contour jaune représente **53,81 km² de zone de vol** en projection horizontale. Le disque principal de 4 km de rayon rejoint les couloirs de Nation et du canal Saint-Martin. Le calcul prend l’union des surfaces pour compter une seule fois les recouvrements. Les 2 079 sommets du contour et les 53 départs ont été contrôlés par [la même fonction que le moteur](../../src/paris.hpp). Les constructions, restrictions d’altitude et volumes de collision à l’intérieur de la zone ne sont pas déduits de ce chiffre.

Le menu des décollages localise les 53 positions de départ et affiche la commande du jeu. L’export GeoJSON en longitude et latitude WGS84 donne les deux enveloppes, les 53 points et les centres des mailles des quatre derniers chantiers. Les mailles représentent des interventions successives et ne sont pas des limites de parcelle.

Le contour bleu clair suit l’enveloppe extérieure du terrain. L’archive initiale couvre un carré de 8 192 m de côté. Deux bandes attenantes de 2 048 m sur 2 816 m prolongent le terrain à l’est. L’ensemble représente environ **78,6 km²**. Cette enveloppe comprend les surfaces d’eau et les quartiers de qualité variable. Elle ne mesure ni la surface retravaillée à la main ni les limites de vol.

- Les limites des 20 arrondissements, la voirie, les espaces verts et les cours d’eau viennent de l’extrait local OpenStreetMap. Les contours sont simplifiés pour l’affichage. La recherche porte sur les repères, les voies du relevé et 5 907 noms de voies présents dans l’emprise. La sélection surligne les tronçons portant ce nom. Certains noms peuvent désigner plusieurs tronçons sans continuité entre eux.
- Les points blancs situent des lieux de référence. Les 200 entrées du [répertoire parisien](../../tools/paris-200.csv) sont complétées par des repères locaux. Leur présence n’implique aucune validation du bâtiment ou de ses abords.
- Le [calcul des empreintes](empreintes.py) suit les 120 calques IKH dans l’ordre du [moteur](../../src/metro.hpp). Pour chaque bloc, il compare les triangles à la version précédente, indépendamment de leur ordre. Les triangles nouveaux ou modifiés sont représentés par leur centre et les arbres par leur implantation. Une maille de 12 m est retenue une seule fois par calque. Les symboles sont agrandis sur la vue générale. Le système conserve la trace des versions successives. Il ne chiffre pas un taux d’achèvement.
- Les familles distinguent les extensions Faubourg et Vincennes, la reprise générale des toitures, les autres travaux locaux et les quatre derniers calques. Une suppression pure, les modèles résidents de la ville de départ, les textures seules et les corrections d’animation ne sont pas cartographiés. Un quartier peu coloré peut donc déjà être jouable.

## Les quatre chantiers

| Calque | Secteur et intervention | Remplacements | Ajouts |
|---|---|---:|---:|
| centrepieton | [Halles et Palais-Royal](halles.md) · raccord Étienne-Marcel et Montmartre, quatre passages piétons, rampe de Navarre, quinze arbres des Innocents et deux passages sous immeuble | 9 | 6 |
| berges | [Louvre et Tuileries](berges.md) · quai sous le Carrousel, promenade et trottoirs, tunnel Lemonnier sur 170 m couverts | 17 | 9 |
| sentierbis | [Sentier et Marais](sentier.md) · Ponceau, Lemoine, porches et bordures, seuil des Archives, environs du Maure | 28 | 43 |
| garesnouveau | [10ᵉ](gares.md) · quinze porches, Wauxhall, Verdun, Boutron et trottoir haut de Saint-Martin | 36 | 45 |

Les quatre calques ont pour origine les **53 887 blocs** de la [passe précédente](../v91/README.md). L’assemblage fait passer le total à **53 990**. La carte et les collisions utilisent les mêmes blocs. Les défis antérieurs, la version publique et les commandes restent inchangés.

## Contrôle différentiel sur CPU

La [sonde](../v88/sonde.cpp) reprend 48 826 stations, dont 48 352 exploitables. Les 474 relevés incomplets restent exclus. Une variation d’au moins 30 cm dans l’axe, 45 cm en travers ou un contact de la coque à 1,80 m déclenche une alerte. Ces critères peuvent retenir des éléments parfaitement légitimes comme les bords de quai.

| Arrondissement | Avant | Levées | Apparues | Après | Contacts avant | Contacts après |
|---|---:|---:|---:|---:|---:|---:|
| 1ᵉʳ | 215 | 56 | 2 | 161 | 102 | 58 |
| 2ᵉ | 18 | 12 | 0 | 6 | 14 | 2 |
| 3ᵉ | 7 | 0 | 0 | 7 | 2 | 2 |
| 10ᵉ | 54 | 24 | 0 | 30 | 45 | 21 |
| **Total** | **294** | **92** | **2** | **204** | **156** | **83** |

Le [registre](bilan.csv) contient les 294 positions d’origine et les deux profils apparus au bord de la rampe de Navarre. Aucun contact supplémentaire. Les [204 alertes actuelles](alertes.csv) comprennent 121 écarts de niveau sans contact et 83 contacts, dont 47 structures, 24 arbres, 11 détails et un élément résident. Les résultats décrivent les axes de la sonde, pas un nombre de rues défectueuses.

### Où reprendre

1. **1ᵉʳ** · Étudier les douze contacts de structure hors Canopée. Les premiers groupes sont Village Saint-Honoré, galerie du Théâtre-Français, Nemours et Jacobins. Mesurer aussi Véro-Dodat, Potier et la Reine-de-Hongrie avant toute ouverture. Confronter les quatre dénivelés de la place Dauphine aux bordures. La Canopée garde ses 31 contacts sur les anciens axes qui traversent des boutiques, avec deux itinéraires déjà vérifiés à côté. Les 65 alertes des berges sont détaillées dans [la fiche du Louvre](berges.md).
2. **10ᵉ** · Vérifier le coude et les deux entrées du Prado, les marches devant Saint-Vincent-de-Paul et le quai de Jemmapes. Le relevé du 10ᵉ distingue les arbres, les lampadaires et le bâti.
3. **2ᵉ et 3ᵉ** · Garder les escaliers, les arbres et les accès fermés identifiés. Revoir en vol le haut des verrières du Ponceau et les transitions des caniveaux. Une vue fixe ne suffit pas pour juger du scintillement en mouvement.

## Reproduction locale

Depuis la racine du projet, en utilisant le même environnement que pour le Caire. La comparaison binaire s’effectue dans un répertoire séparé.

```sh
py=python3
export PYTHONPATH="tools${PYTHONPATH:+:$PYTHONPATH}"
osm=.work/phase3-023/furniture/paris.osm.pbf
d=.work/halles92/export
mkdir -p "$d"
for nom in halles92 berges92 sentier92 gares92
do
 "$py" "tools/paris_$nom.py" --out "$d/$nom.ikh"
done
"$py" tools/paris_quartiers92.py "$d/halles92.ikh" "$d/berges92.ikh" "$d/sentier92.ikh" "$d/gares92.ikh" --out "$d/assemblage"
for nom in centrepieton berges sentierbis garesnouveau
do
 cmp "$d/assemblage/$nom.ikh" "assets/paris/$nom.ikh"
done
"$py" tools/paris_seuils_sentier92.py assets/paris/streets.iks --out "$d/streets.iks"
cmp "$d/streets.iks" assets/paris/streets.iks
```

Reconfigurer CMake et recalculer la lumière des deux villes après la mise en place des données, selon la [procédure](../v82/controle.md). Pour rejouer la sonde, les en-têtes antérieurs conservés localement dans `.work/halles92/base` s’arrêtent au calque 116.

```sh
g++ -std=c++20 -O1 -Isrc docs/v88/sonde.cpp -lz -o "$d/terrain"
g++ -std=c++20 -O1 -I.work/halles92/base docs/v90/sonde.cpp -lz -o "$d/avant"
g++ -std=c++20 -O1 -Isrc docs/v90/sonde.cpp -lz -o "$d/apres"
"$py" docs/v88/releve.py "$osm" "$d/terrain" "$d/alertes.csv" "$d/axes.json"
cmp "$d/alertes.csv" docs/v92/alertes.csv
"$py" docs/v92/controle.py "$osm" "$d/avant" "$d/apres" "$d/bilan.csv"
cmp "$d/bilan.csv" docs/v92/bilan.csv
```

La carte utilise Pycairo avec le Python système pour la planche et le gabarit HTML. Les scripts de relevé et de calcul des limites utilisent l’environnement de préparation de Paris.

```sh
"$py" docs/v92/fond.py "$d"
"$py" docs/v92/empreintes.py "$d"
mkdir -p captures/paris92
g++ -std=c++20 -O1 -Isrc docs/v92/departs.cpp -lz -o "$d/departs"
"$py" docs/v92/vol.py "$d"
python3 docs/v92/atlas.py "$d"
```

Sources cartographiques © [les contributeurs d’OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, et [LiDAR HD IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0. Les fiches de quartier détaillent les autres sources, les mesures et les interprétations. La carte est autonome et ne demande aucune tuile en ligne.
