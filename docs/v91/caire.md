# Du passage du Caire à la rue Saint-Denis

[Retour au bilan des quatre secteurs](README.md) · [Profil des vols](profils.csv)

## En vol libre

Le **départ 53** est sur la place du Caire. Entrer sous les trois reliefs, traverser le premier porche, puis prendre la fourche à droite. Continuer dans la galerie Saint-Denis jusqu’à la rue du même nom. Pour le retour, se retourner sur le trottoir puis garder la gauche à la fourche pour retrouver la place. À la place de cette bifurcation, on peut continuer vers la rue d’Alexandrie ou prendre la galerie Sainte-Foy. Cette dernière est distincte du [passage Sainte-Foy](../v89/foy.md) et de son escalier.

Les six débouchés comprennent celui de la place, celui d’Alexandrie, celui de Saint-Denis et trois côté rue du Caire. La somme des sept axes du modèle atteint 374,95 m, embranchements et recouvrements aux carrefours compris. Ce total ne représente pas la distance parcourue en ligne droite. Les vitrines sont fermées. On peut circuler devant, sans entrer dans les locaux.

## Fil de soie

Depuis ce départ, appuyer sur **F4** en vol libre. Le chronomètre du défi Sport démarre au premier anneau dans la galerie Saint-Denis, après la fourche. Les quatre portes de **69 cm de rayon** se répartissent sur **181 m**. La deuxième descend près des étoffes à gauche, la troisième remonte à droite sous la verrière. La dernière est dans le porche, avant le trottoir. La trajectoire inverse reste libre, le défi est chronométré uniquement vers Saint-Denis.

| Médaille | Simulation Sport | Seuil |
|---|---:|---:|
| Bronze | 17,2883 s | 17,3 s |
| Argent | 11,9352 s | 12,0 s |
| Or | 9,6504 s | 9,7 s |

La [calibration](../../tests/trial_times.cpp) emploie trois commandes de tangage différentes et arrondit les limites au dixième supérieur. Le [parcours](../../src/city_trials.hpp) est ajouté en fin de liste avec la clé `caire-v1` pour préserver les anciens records. Le lanceur et le vol libre utilisent le même identifiant de site. Les secteurs, le fantôme et le classement suivent les règles communes.

## Relevés

Les [axes](../../tools/paris_caire_survey.py) proviennent du même extrait que les [Panoramas](../v90/sentier.md), © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Les lignes [29976836](https://www.openstreetmap.org/way/29976836), [54989472](https://www.openstreetmap.org/way/54989472) et [29920290](https://www.openstreetmap.org/way/29920290) donnent les trois galeries. Les voies 1381330699 à 1381330709 matérialisent les raccords aux rues. Les petites inflexions d’un même alignement sont simplifiées. Les portails suivent les six plans obliques mesurés dans les façades du jeu.

La [dalle LiDAR HD IGN](https://geoservices.ign.fr/lidarhd) 0652_6864, Licence Ouverte 2.0, fournit les [211 coupes](profils.csv) tous les deux mètres sur une bande de 1,30 m. Chaque ligne donne la médiane des retours de sol classés et les centiles 20, 65 et 90 de tous les retours, en mètres IGN69 moins 26,90 m. À 64 m dans la galerie Saint-Denis, le sol médian est à 9,98 m et le centile 90 à 18,10 m. À 170 m, ces valeurs atteignent 8,77 m et 16,83 m. À 6 m de la place, le centile 90 est à 32,03 m sans retour de sol classé. L’immeuble est conservé au-dessus du porche.

Le [générateur](../../tools/paris_caire.py) ouvre cinq verrières à deux pans sur 298,43 m cumulés. La largeur nominale des galeries est de 2,70 m. Les hauts retours des immeubles et les façades sur rue restent en place. La pente intérieure, les raccords de zinc, les hauteurs sous porche, le profil des fermes et le détail des appuis sont en partie interprétés. La galerie du Caire et celle de Saint-Denis conservent chacune un faîtage continu. Leurs tympans sont rentrés de 24 mm pour éviter le chevauchement avec les retours de zinc.

Le café du nœud 12816253712 est déplacé de 1,16 m le long du mur pour ne pas déborder sur le porche. Le [générateur des devantures](../../tools/storefronts.py) conserve son enseigne et le [contrôle](../../tests/storefront.cpp) vérifie le mur sur toute la baie par pas de 2 cm. La troisième porte du défi est décalée de 21 cm à droite de l’axe pour conserver une marge autour de l’anneau.

Le [masque de voirie](../../tools/paris_seuils91.py) ramène les bandes de bitume à la bordure des rues sur 1 501 cellules de deux dalles. Les canaux de position des murs et des arbres sont inchangés. Le sol de pierre et les deux bandes de rive sont intégrés aux triangles du terrain. Les volumes, seuils et vitrages alimentent les collisions. Le moteur réserve les marchandises et lettres en relief aux distances proches.

### Repères architecturaux et photographiques

- [Ville de Paris](https://www.paris.fr/pages/decouvrez-la-magie-des-galeries-et-des-passages-18889) et [Commission du Vieux Paris, séance du 7 mai 2024](https://cdn.paris.fr/paris/2024/06/04/seance-du-7-mai-2024-c4KB.pdf#page=10) pour la distribution des étages et la vue intérieure.
- [Passages et Galeries](https://passagesetgaleries.fr/passage-du-caire/) et [Paris je t’aime](https://parisjetaime.com/culture/passage-du-caire-p1587) pour les accès, le commerce de confection et les trois effigies d’Hathor. [Association Marais-Louvre](https://marais-louvre.fr/le-passage-du-caire-ombre-de-lui-meme) pour la largeur.
- [Façade et détails, Structurae](https://structurae.net/fr/ouvrages/immeuble-2-place-du-caire) et [fourche intérieure](https://www.linternaute.com/sortir/magazine/8956569-les-passages-couverts-parisiens-que-seuls-les-inities-connaissent/8956573-passage-du-caire). Dates de prise de vue non établies. Les trois masques, fenêtres jumelées, lettres, 146 travées, rouleaux, vêtements et pièces de tissu sont modélisés pour le jeu. Les enseignes de métier ne constituent pas un inventaire des occupants réels. Aucune photo n’est incorporée.

## Contrôles sur CPU

Le [test du Caire](../../tests/caire.cpp) décolle cinq fois du départ 53 et pilote en Acro avec la circulation active, sans vent. À chaque sortie, le drone traverse le seuil, fait demi-tour à l’extérieur puis revient jusqu’à la place. Les cinq vols utilisent les commandes normales, avec 189 120 pas physiques et 23 640 relevés. Ils totalisent 1 474,3 m en 394 secondes.

| Sortie | Distance aller-retour | Durée |
|---|---:|---:|
| Rue Saint-Denis | 443,2 m | 102 s |
| Rue d’Alexandrie | 177,8 m | 51 s |
| Rue du Caire par la galerie Sainte-Foy | 287,1 m | 83 s |
| Rue du Caire par le raccord ouest | 118,5 m | 47 s |
| Rue du Caire par le raccord est | 447,7 m | 111 s |

Les cinq tracés interactifs montrent la position et l’altitude du drone. Pour extraire les cinq vols à 60 mesures par seconde, passer les noms de fichier dans l’ordre du tableau.

```sh
d=.work/controle91
mkdir -p "$d"
build/caire_test "$d/denis.csv" "$d/alexandrie.csv" "$d/foy.csv" "$d/ouest.csv" "$d/est.csv"
```

Les sept tronçons font également l’objet de 378 balayages de coque dans les deux sens, à trois hauteurs et trois décalages latéraux. Le contrôle vérifie 4 476 appuis, 2 370 points sous les vitrages et 2 691 contacts latéraux. Les six alertes de structure initiales disparaissent.

Le [contrôle des tympans](../../tests/test_paris_verrieres.py) cherche les superpositions de pierre claire et de zinc dans les triangles livrés. Le [test de lumière](../../tests/gpu_local.cpp) compare la visibilité du ciel sous le verre et sous le premier porche. Ces tests ne mesurent pas le scintillement temporel.
