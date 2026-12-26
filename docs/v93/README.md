# Paris · Véro-Dodat et le Prado

[Véro-Dodat](vero.md) · [Prado](prado.md) · [Bilan des stations](bilan.csv) · [Générateur de la carte](atlas.py)

## Essayer les passages

Depuis la racine, choisir l’un des deux départs. En vol libre, entrer par l’un ou l’autre porche. **F4** lance le défi du départ sélectionné. Les chronos se jouent dans le sens indiqué. Le lanceur permet également de choisir le parcours. La carte de Paris propose 55 départs et 14 défis.

| Départ | Défi | Sens du chrono | Bronze | Argent | Or |
|---|---|---|---:|---:|---:|
| [54 · Véro-Dodat](vero.md) | Damier | Du Bouloi à la rue Jean-Jacques-Rousseau | 7,4 s | 5,2 s | 4,3 s |
| [55 · Prado](prado.md) | L’Équerre | Du boulevard Saint-Denis à la rue du Faubourg-Saint-Denis | 14,0 s | 10,3 s | 8,7 s |

```sh
./jouer.sh --vulkan --extreme-110 --paris 54
./jouer.sh --vulkan --extreme-110 --paris 55
```

À Véro-Dodat, les trois verrières alternent avec les plafonds à caissons. Au Prado, les consoles polychromes conduisent au virage à gauche sous la coupole octogonale. Au retour, virer à droite. Les 36 travées vitrées de Véro-Dodat et les 50 du Prado ont des étalages visibles. Les magasins sont fermés et un même commerce peut occuper plusieurs travées.

Les [vols de Véro-Dodat](../../tests/vero93.cpp) et [du Prado](../../tests/prado93.cpp) simulent le drone à 480 Hz en Acro, trafic actif et vent coupé. Les allers-retours atteignent respectivement 177,30 m en 48 s et 253,24 m en 64 s. Le [contrôle Sport](../../tests/trial_times.cpp) rejoue les parcours chronométrés et le [contrôle des verrières](../../tests/test_paris_verrieres.py) recherche les faces de pierre et de zinc superposées aux extrémités. Les photos fixes ne permettent pas de conclure sur le scintillement en vol.

## Rues, trottoirs et monuments

| Calque | Interventions | Blocs remplacés | Blocs ajoutés |
|---|---|---:|---:|
| 121 · vero | [Galerie, rue du Bouloi, Potier, Perron, Nemours et Théâtre-Français](vero.md) et [Jacobins](jacobins.md) | 22 | 44 |
| 122 · prado | [Prado](prado.md), porches, rotonde, boutiques et trottoirs | 9 | 26 |
| 123 · saint | [Place Dauphine, Sainte-Opportune, Village Saint-Honoré, Reine-de-Hongrie et Maurice-Quentin](halles.md) | 21 | 14 |
| 124 · vincentbis | [Saint-Vincent-de-Paul, Lariboisière, Chapelle et Jaurès](vincent.md), [rue Ménars](inspection-2-3.md) | 15 | 14 |

La base après `garesnouveau.ikh` passe de 53 990 à **54 088 blocs**. La carte reprend la [méthode de la passe précédente](../v92/README.md). Les mailles de 12 m indiquent où des éléments ont changé. La surface de vol de 53,81 km² ne mesure pas la surface reconstruite. Les photos de référence, les dalles LiDAR HD IGN et les voies OpenStreetMap sont indiquées par lieu. Les dimensions sous toiture, les marchandises et les couleurs comportent une part d’interprétation.

## Contrôle différentiel sur CPU

Sur 48 826 stations, 48 352 offrent les cinq mesures de sol requises. Les 474 autres restent exclues. La [sonde](../v88/sonde.cpp) signale les variations de 30 cm dans l’axe, 45 cm en travers ou les contacts avec la coque à 1,80 m. Le [registre avant et après](bilan.csv) permet de retrouver les coordonnées et le bloc concerné. Aucune nouvelle position signalée.

| Arrondissement | Avant | Levées | Après | Contacts avant | Contacts après |
|---|---:|---:|---:|---:|---:|
| 1ᵉʳ | 161 | 23 | 138 | 58 | 43 |
| 2ᵉ | 6 | 2 | 4 | 2 | 0 |
| 3ᵉ | 7 | 0 | 7 | 2 | 2 |
| 10ᵉ | 30 | 12 | 18 | 21 | 14 |
| **Total** | **204** | **37** | **167** | **83** | **59** |

Les [167 positions restantes](alertes.csv) comprennent 108 écarts de niveau sans contact et 59 contacts, dont 30 structures, 17 arbres, 11 détails et un élément résident. Le premier groupe à revoir est celui des 64 stations du port du Louvre et du quai Aimé-Césaire. Contrôler séparément le quai haut et le chemin de berge. La Canopée en compte 31 et la place Marguerite-de-Navarre 17. Vérifier les marches, murs et boutiques avant de déplacer un obstacle. Dans les 2ᵉ et 3ᵉ, les [onze alertes conservées](inspection-2-3.md) correspondent aux marches, au réverbère et au portail.

## Reproduire les calques

Les quatre générateurs travaillent sur la même base. L’assembleur vérifie les conflits de remplacement et réindexe les ajouts. La comparaison suivante se fait dans un dossier de travail. Elle vérifie aussi qu’une nouvelle application du masque de voirie ne modifie aucun octet.

```sh
set -eu
py=python3
export PYTHONPATH="tools${PYTHONPATH:+:$PYTHONPATH}"
d=.work/vero93/export
mkdir -p "$d"
for nom in vero prado93 halles93
do
 "$py" "tools/paris_$nom.py" --out "$d/$nom.ikh"
done
"$py" tools/paris_vincent93.py "$d/vincent93.ikh"
"$py" tools/paris_quartiers93.py "$d/vero.ikh" "$d/prado93.ikh" "$d/halles93.ikh" "$d/vincent93.ikh" --out "$d/assemblage"
for nom in vero prado saint vincentbis
do
 cmp "$d/assemblage/$nom.ikh" "assets/paris/$nom.ikh"
done
"$py" tools/paris_seuils93.py assets/paris/streets.iks --out "$d/streets.iks"
cmp "$d/streets.iks" assets/paris/streets.iks
```

Après installation, reconfigurer CMake et reconstruire `ikaros_local_light`. Recalculer Paris et Perth puis vérifier le manifeste suivant la [procédure](../v82/controle.md). Pour [rejouer la comparaison](controle.py), employer deux exemplaires de la [sonde de contacts](../v90/sonde.cpp), l’un compilé avec les 120 calques précédents et l’autre avec les 124 calques actuels.

## Vérification en jeu

Le rapport du relais confirme la **Radeon 780M Graphics (RADV PHOENIX)** pour les trois cartes sous Wayland et Vulkan, profil Extrême 110 %, TAA actif, hors écran. Les aperçus du lanceur durent trois secondes à 20 images par seconde. Cette cadence est celle de l’encodage. Aucun benchmark de fluidité sur ces passages.

La série a été réalisée à 54 087 blocs. Elle montre les deux défis en entraînement, avec leurs portes, le fantôme et le bilan. Les temps sont de 5,140 s pour Damier et de 10,212 s pour L’Équerre. Les vues en jeu et les deux clips du lanceur précèdent l’ajustement du bandeau de la rue du Bouloi et le relèvement du feuillage rue Ménars. Le comparateur de géométrie CPU utilise les 54 088 blocs définitifs. La planche de Ménars montre l’arbre de chaque côté et en survol.

La comparaison initiale porte sur 67 cadrages, dont 61 avec comparaison CPU à position identique. Pour examiner le porche corrigé, choisir le départ 54. Contrôler en vol les ombres et la luminosité des vitrines sous les verrières.

Sur la carte définitive, les **172 tests CTest et 190 tests Python** ont réussi. Les 269 empreintes du [manifeste](../../packaging/linux/SHA256SUMS) concordent. Les 24 fichiers d’éclairage de Paris et Perth ont été recalculés avec la révision finale. Les quatre calques régénérés sont identiques aux fichiers installés.
