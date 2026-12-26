# Paris au ras des quais et sous les verrières

Relevé du 26 décembre 2026. [Bilan des stations](bilan.csv) · [Contrôles restants](alertes.csv)

## Où voler

| Secteur | Repères et contrôles |
|---|---|
| [Louvre et Tuileries](louvre.md) | Depuis le port du Louvre, remonter les marches vers le Carrousel ou le pont des Arts. Les trois volées comptent 91 marches au total. Le nombre de marches au Carrousel est estimé. Longer les garde-corps du quai Aimé-Césaire. |
| [Canopée](forum.md) | Au départ 21, suivre les deux ailes entre le jardin et le parvis Lescot. Douze promeneurs supplémentaires par aile suivent les courbes des vitrines et marquent des pauses. |
| [Châtelet et Innocents](innocents.md) | Six traversées raccordées au sol sans placage. Examiner les quinze grilles, les quatre arceaux et les sept bancs plantés à hauteur d’assise. |
| [Verdun, Boutron et Fabien](verdun.md) | Examiner les bandes à plots au sommet des marches, les grilles et les socles. À Fabien, suivre le passage sous la couronne recalée à partir du LiDAR. |
| Passages | Pour regarder le verre en contre-plongée, essayer Vivienne (50), Colbert (51), Caire (53), Véro-Dodat (54) et Prado (55). Les défis se lancent avec F4. |

## Registre

[Relevé actuel](alertes.csv) · [Même position avant et après](bilan.csv). La sonde reprend le périmètre des quatre arrondissements, avec 48 826 stations dont 474 incomplètes exclues. Les points sont espacés sur des axes OSM. Un contact désigne une intersection de la sonde avec la scène, y compris les arbres ou le mobilier.

| Arrondissement | Signaux | Dont contacts |
|---|---:|---:|
| 1ᵉʳ | 138 | 43 |
| 2ᵉ | 4 | 0 |
| 3ᵉ | 7 | 2 |
| 10ᵉ | 16 | 12 |
| Total | 165 | 57 |

Les deux alertes levées à Colonel-Fabien concernent le même arbre. Aucun nouveau signal. Les 108 autres écarts de niveau sans contact comprennent notamment les dénivelés entre berges et quais. Les 31 contacts sur les anciens tracés de la Canopée restent au registre. Pour les deux nouvelles promenades, le [contrôle transversal](forum_axes.cpp) reporte chaque point sur le trajet praticable et vérifie 186 balayages. L’écart latéral atteint 10,15 m.

## Verre et lumière

Le traitement cible huit calques de passages. Au décodage, seules les parties entièrement composées de verre de type 24 et de code 242 passent dans la [passe translucide](../../src/gpu/city.hpp). [Vulkan](../../src/gpu/renderer.hpp) les dessine après les surfaces opaques, les acteurs et le ciel. La profondeur reste testée, les pixels de verre conservent la profondeur du fond pour le filtre temporel et le mélange varie avec l’angle de vue. Les ferronneries conservent leurs arêtes et leurs ombres. Le repli OpenGL n’est pas modifié.

Le [calcul hors ligne](../../tools/arcade_light.hpp) répartit la lumière diffuse du ciel sur la surface projetée des vitres exposées et celle des luminaires sur leurs triangles émissifs. Embree teste les obstacles jusqu’à chaque source. Le poids dépend de la surface et de l’orientation. Les gains sont interprétés, sans mesure photométrique. Chaque fil traite des tranches distinctes de la grille. Les 25 volumes ont été recalculés. Après décompression, les valeurs changent dans neuf volumes de Paris, y compris le Louvre à proximité de Véro-Dodat. Perth et le Val d’Or conservent les mêmes valeurs.

## Reproduction

Dans l’environnement Python des générateurs parisiens, partir de la racine du jeu. Les trois fichiers intermédiaires prennent tous pour base les 54 088 blocs de la révision 93. Le [script d’assemblage](../../tools/paris_quartiers94.py) recale leurs indices selon l’ordre de chargement.

```sh
d=.work/reproduction94
mkdir -p "$d"
python3 tools/paris_louvre94.py --out "$d/louvre.ikh"
python3 tools/paris_innocents94.py --out "$d/innocents.ikh"
python3 tools/paris_verdun94.py --out "$d/verdun.ikh"
python3 tools/paris_quartiers94.py "$d/louvre.ikh" "$d/innocents.ikh" "$d/verdun.ikh" --out "$d/merged"
for name in louvrebis innocentsbis verdunbis; do
    cmp "$d/merged/$name.ikh" "assets/paris/$name.ikh"
done
```

La comparaison binaire valide les trois calques intégrés. Paris atteint 54 109 blocs et 127 calques. Après modification de la carte, suivre [la procédure de calcul](../v82/controle.md) en incluant aussi `alpine` si le code commun du calcul change. Pour reproduire la carte interactive, utiliser les scripts [vol.py](../v93/vol.py) puis [atlas.py](../v93/atlas.py) avec l’argument supplémentaire `--v94` après le dossier de travail. La surface de vol est inchangée, 53,81 km². Les zones de la carte indiquent des interventions, sans garantir une même densité de détail sur toute leur emprise.

## Contrôle en mouvement sur Radeon

[Résultats détaillés](verre.csv) · [Script de mesure](scintillement.py).

Les [64 cadrages](../../src/gpu/quarter_views.txt) comprennent sept extrémités de verrières, 26 vues des passages, cinq vues du Forum et 26 vues de voirie. L’album compare aussi les surfaces géométriques avant et après sur CPU. Les vues des passages de la révision 93 permettent une comparaison visuelle à même cadrage. Elles cumulent les changements de verre, de lumière et, au portail du Bouloi, de lettrage. Pour isoler le verre, les rotations utilisent toutes le nouvel éclairage.

Le profil de contrôle `--quartiers-paris` est réservé au jeu de vues hors écran. Le rapport identifie AMD Radeon 780M Graphics (RADV PHOENIX), Vulkan, Extrême 110 %, TAA et MSAA 4×. Résolution interne de 2 112 × 1 320 pixels et sortie de 1 920 × 1 200. Les 23 zones de lumière de Paris sont actives. Les deux séquences de départ de 60 images concernent les sites 54 et 55. Leur cadence de lecture ne mesure pas la fluidité du jeu.

La caméra reste au même point, en hauteur, et tourne de 0,065° par image autour de son axe vertical local. Champ vertical de 77°. Pour chaque méthode, le jeu réinitialise l’historique puis prépare douze images en mouvement avant d’enregistrer seize PNG. Les sept paires couvrent 224 images en mouvement. Les transformations utilisent le même temps de simulation et le même sens de rotation.

Pour chaque pixel du rectangle central de 1 600 × 950 pixels, on retrouve le même rayon dans les images précédente et suivante par projection perspective et interpolation bilinéaire. L’indicateur est l’écart absolu entre la luminance de l’image centrale et la moyenne des deux voisines recalées, sur une échelle de 0 à 255. Il est moyenné sur quatorze triplets par méthode. Il reste sensible aux arêtes, aux reflets et à l’échantillonnage temporel. Un résultat nul sur toutes les trajectoires n’est pas garanti. La comparaison porte sur les originaux, avant réduction pour l’album.

| Extrémité | Masque | Mélange continu | Baisse |
|---|---:|---:|---:|
| Vivienne | 1,293 | 0,452 | 65,1 % |
| Colbert | 2,663 | 0,644 | 75,8 % |
| Grand-Cerf | 0,849 | 0,298 | 64,9 % |
| Véro-Dodat | 0,978 | 0,440 | 55,0 % |
| Prado | 0,982 | 0,625 | 36,3 % |
| Caire | 1,082 | 0,430 | 60,3 % |
| Bourg-l’Abbé | 1,219 | 0,597 | 51,0 % |
| Ensemble | 1,295 | 0,498 | 61,6 % |

Les écarts supérieurs à huit niveaux passent de 2,52 % à 0,51 % des pixels échantillonnés. Le Prado conserve la plus forte proportion de ces écarts. La rotation n’évalue ni la variation de distance en translation, ni le basculement des niveaux de détail en vol rapide.

Pour reproduire les captures sur le ThinkPad, suivre [les consignes du relais](../v16/relais-780m.md). Une fois la campagne terminée, utiliser `python3 docs/v94/scintillement.py captures/quartiers-paris-HORODATAGE` dans l’environnement Python avec NumPy et Pillow. Pour l’album, [vues.py](vues.py) attend le dossier des rendus de géométrie avec ses sous-dossiers `old` et `new`, puis le dossier des aperçus 93 et celui des captures 94. Le code de comparaison est autonome et n’effectue aucune requête réseau.

### Vérifications des rendus

- Deux contrôles sur le ThinkPad après recalage des deux boucles piétonnes des Innocents. Les deux séries de 224 PNG en rotation sont identiques octet par octet. Les deux clips du lanceur sont à jour dans `assets/previews`.
- L’album utilise la seconde série. Pour regarder les détails du verre, sélectionner la première rubrique, puis **Détail sans perte**. Le rectangle de 384 × 240 pixels commence à (768, 150) dans les PNG d’origine. La loupe utilise un encodage WebP sans perte et agrandit les pixels sans interpolation.
- Les contrôles de collision se font sur CPU. La première série a décelé deux interférences de la foule avec les bancs des Innocents. Les [trajets corrigés](innocents.md) conservent le relief et la population.
- Après recompilation de toutes les cibles, 176 tests CTest et 191 tests Python réussissent. Les 43 fichiers SPIR-V passent `spirv-val` et les 272 empreintes de `packaging/linux/SHA256SUMS` sont conformes. Aucun chronométrage en plein écran sur ces trajets.
