# Paris à hauteur de vitrine · Passage Brady et trois autres secteurs

[Passage Brady](brady.md) · [Mesures](mesures.csv) · [Points à contrôler](alertes.csv)

## Vol libre et chrono

```sh
./jouer.sh --vulkan --extreme-110 --paris 52
```

Le drone décolle côté faubourg Saint-Denis. En vol libre, traverse la verrière et ressors boulevard de Strasbourg. La suite à ciel ouvert reprend après le passage piéton décalé vers le sud. Les deux parties et la liaison ont été traversées dans les deux sens en un seul vol Acro simulé, autonomie illimitée. La [fiche Brady](brady.md) détaille les repères et la trajectoire.

**Route des épices** se lance avec **F4** depuis ce départ ou **X** sur la carte du lanceur. Le défi fait 101 m sous couverture. Le chronomètre s’arrête avant le boulevard. Le vol Acro de contrôle décrit plus bas est indépendant du défi. Le jeu compte désormais 11 défis à Paris et deux à Perth. Les numéros des départs et les records antérieurs sont conservés.

## Quatre secteurs, quatre calques

| Secteur et fiche | Ce qu’on peut vérifier en vol | Calque et blocs ajoutés |
|---|---|---|
| [1ᵉʳ · Palais-Royal](royal.md) | Depuis les départs 28 et 29, passer derrière les piles des galeries, longer les 172 travées du jardin puis retrouver la cour par Chartres. | `courroyale.ikh` · 22 |
| [2ᵉ · Bonne-Nouvelle et Sainte-Foy](foy.md) | Portique, clocher et baies de Notre-Dame-de-Bonne-Nouvelle, escaliers du boulevard, trois cours et portillon étroit de Sainte-Foy. Cinq piétons suivent le nouveau profil de la voie 29991865. | `saintefoy.ikh` · 14 |
| [3ᵉ · Vendôme, Temple et Arts et Métiers](temple.md) | Les deux verrières et 24 vitrines de Vendôme, les marches côté République, les caniveaux et ouvertures du square du Temple et le seuil du 60 rue Réaumur. | `templecour.ikh` · 30 |
| [10ᵉ · Brady et rue d’Alsace](brady.md) | 50 travées de boutique sous couverture et 8 côté rue, porches, verrière et volées d’escalier devant la gare de l’Est. | `brady.ikh` · 42 |

Les ateliers et les commerces des nouveaux passages restent fermés. Les aménagements du Forum et les autres cartes sont conservés. Les hauteurs des ouvertures masquées, certaines marches et les décors sont des interprétations. À Vendôme, un flanc du berceau s’écarte de 95 cm du relevé. Les fiches donnent les références OSM, IGN et photographiques par secteur.

## Contrôle de la voirie

Le [relevé précédent](../v88/priorites.md) et les [nouvelles alertes](alertes.csv) emploient le même extrait OSM, le même échantillonnage et la même sonde de terrain. Sur 48 826 positions, 474 sont écartées faute de cinq retours de sol. Les 48 352 autres servent de base commune. Le contrôle de contact suit une corde de 2 m à 1,80 m du sol dans les deux sens. La sonde relève aussi une variation longitudinale d’au moins 30 cm ou un écart latéral d’au moins 45 cm.

| Secteur | Positions exploitables | Contacts avant | Contacts après | Alertes avant | Alertes après |
|---|---:|---:|---:|---:|---:|
| 1ᵉʳ | 13 207 | 166 | 105 | 484 | 423 |
| 2ᵉ | 8 931 | 53 | 34 | 90 | 71 |
| 3ᵉ | 9 097 | 48 | 41 | 55 | 46 |
| 10ᵉ | 17 117 | 88 | 56 | 151 | 112 |
| **Total** | **48 352** | **355** | **236** | **780** | **652** |

Les 119 contacts levés incluent 32 points de Brady, 19 de Sainte-Foy et sept de Vendôme. Aucune nouvelle position signalée, ni nouveau contact dans cette comparaison par identifiant de voie et coordonnées. Les contrôles détaillés du Palais-Royal incluent trois chemins supplémentaires. Leurs résultats ne s’ajoutent donc pas à ce tableau. Une station peut cumuler relief et contact. Plusieurs stations peuvent concerner le même mur, un escalier ou un quai parfaitement réel.

Les captures à hauteur de trottoir ont révélé du bitume jusqu’aux porches. Le [correctif du masque de voirie](../../tools/paris_seuils89.py) reprend 229 cellules de quatre dalles de `streets.iks` aux quatre seuils de Brady, rue Béranger et côté Saint-Denis à Sainte-Foy. Il conserve les vecteurs de la chaussée et les arbres, sans ajout de travail par image. Le [test de bordure](../../tests/test_paris_seuils89.py) vérifie séparément les accès piétons et la chaussée qui les longe. Le correctif ne modifie ni les collisions ni le relevé ci-dessus.

### Prochains contrôles de terrain

1. **1ᵉʳ** · Séparer les rampes et les niveaux des quais Aimé-Césaire et des Tuileries et du port du Louvre. Vérifier les guichets puis les débouchés latéraux du Palais-Royal.
2. **2ᵉ** · Reprendre le passage du Caire et les galeries Montmartre et des Variétés. Préserver la nef principale des Panoramas. Ses écarts latéraux tombent près des vitrines.
3. **3ᵉ** · Contrôler le Maure et l’Ancre puis les liaisons entre République, le square et le prieuré. Deux lampadaires et un arbre expliquent trois contacts des parcours secondaires.
4. **10ᵉ** · Revoir les façades des gares, les niveaux de la rue Georg Friedrich Haendel, les abords de Saint-Vincent-de-Paul et le bord est du passage piéton de Brady. Les 430 stations sans couverture complète à l’est du secteur demandent une vérification distincte.

## Reconstruction et contrôles

Repartir des 53 564 blocs après `vivienne.ikh`. Les quatre scripts peuvent tourner séparément. Le [script d’assemblage](../../tools/paris_quartiers89.py) vérifie les remplacements communs et ne réindexe que les ajouts. La carte finale comprend 108 calques et 53 672 blocs. Les quatre calques ont été régénérés puis comparés octet par octet. Utiliser un dossier de travail vide et Python avec les dépendances des générateurs parisiens.

```sh
d=.work/rejouer89
mkdir -p "$d"
for name in brady royal89 foy89 temple89
do
  python3 "tools/paris_${name}.py" --out "$d/$name.ikh"
done
python3 tools/paris_quartiers89.py "$d/brady.ikh" "$d/royal89.ikh" "$d/foy89.ikh" "$d/temple89.ikh" --out "$d/pack"
python3 tools/paris_seuils89.py assets/paris/streets.iks --out "$d/streets.iks"
python3 tools/paris_brady_survey.py .work/paris100/lidar > "$d/mesures.csv"
```

Pour intégrer de nouveaux résultats, contrôler le contenu puis installer les quatre fichiers et le masque ensemble. Reconfigurer CMake, reconstruire `montorgueil_walks_test` puis rééchantillonner le sol avec `python3 tools/paris_montorgueil_walks.py build/montorgueil_walks_test`. Recalculer la lumière de Paris et Perth, puis suivre la [procédure des caches et du manifeste](../v82/controle.md). Révisions lumière de cette carte, Paris `471fcf5b`, Perth `80db949f` et Val d’Or `fb8b3e5c`. Deux volumes supplémentaires couvrent les nefs de Brady et Vendôme.

```sh
c++ -std=c++20 -O2 -Isrc docs/v88/sonde.cpp -lz -o "$d/sonde"
python3 docs/v88/releve.py .work/phase3-023/furniture/paris.osm.pbf "$d/sonde" "$d/alertes.csv" "$d/axes.json"
cmp "$d/alertes.csv" docs/v89/alertes.csv
ctest --test-dir build --output-on-failure --parallel 8
python3 -m unittest discover -s tests -p 'test_*.py'
sha256sum --quiet -c packaging/linux/SHA256SUMS
```

## Résultats locaux du 26 décembre 2026

Les **154 tests CTest** et **183 tests Python** passent. Les contrôles de rendu sur CPU incluent les archives de triangles, les raccords du terrain et les sondes d’éclairage. Le test Brady reproduit une trace de 7 710 positions à 60 Hz. Les 61 680 pas de physique à 480 Hz couvrent un aller-retour continu en Acro. Les 348 balayages de coque sont un contrôle géométrique supplémentaire. Le test du lanceur décode les 60 séquences des trois cartes sur un écran SDL factice.

L’album local sépare les comparaisons de géométrie sur CPU, les captures Vulkan et les vues du lanceur. La commande « Seuil » sur les trois porches de Brady compare les rendus Vulkan avant et après correction du masque. Les 247 empreintes du manifeste incluent le nouveau film du départ 52, les quatre calques et les deux nouveaux volumes lumineux. Aucune modification du numéro de version.

Le rapport de capture confirme sur les trois cartes AMD Radeon 780M Graphics, RADV PHOENIX, Vulkan sous Wayland, Extrême 110 % hors écran. La passe finale inclut les corrections du trottoir, de la balustrade et des marcheurs et fournit le film de Brady. Les aperçus et les vues fixes ne donnent ni fréquence d’affichage en vol ni P99.
