# Paris en vol rasant · 26 décembre 2026

[Registre des 385 points](registre.csv) · [Bilan des stations](bilan.csv) · [Générateur de la carte](atlas.py) · [Comparaison des vues](comparer.py)

Les quatre secteurs se chargent ensemble dans `ruesfin.ikh`, calque 131 de Paris, après `sept.ikh`. Le nouveau fichier reprend 51 blocs et en ajoute 12. Paris atteint 54 314 blocs. La version publique, les 55 départs, les défis et les commandes de vol restent inchangés.

## Ce que le pilote peut essayer

- **[5ᵉ](rive.md)** · Longer le port de Montebello sous le pont au Double en restant sur le quai. Suivre ensuite la Tournelle et Saint-Bernard. Au Chat-qui-Pêche et dans l’impasse Bouvart, les façades ont reculé localement. Le fond de l’impasse reste fermé.
- **[1ᵉʳ](centre.md)** · Passer entre les arbres aux Feuillants et au marché Saint-Honoré puis suivre les raccords Jules-Supervielle et Rambuteau aux Halles. Les vitrines et les dénivelés du Forum restent en place.
- **[2ᵉ, 3ᵉ, 9ᵉ et 10ᵉ](nord.md)** · Vérifier les premières branches à Chaptal, Choron et Albert-Camus puis les candélabres de Scribe, du Grenier-Saint-Lazare, de Dunkerque et de Brady. Les quatre profils de Sainte-Foy dans le 2ᵉ atteignent les bords des marches. Aucun changement dans le 2ᵉ sur cette passe.
- **[7ᵉ](quais.md)** · Descendre le long de la promenade Loridan-Ivens, passer au port de la Bourdonnais et tester la chaussée et la berge du pont Alexandre III sur leurs niveaux propres.

## Signaux sur les mêmes axes

[Registre de départ](../v99/registre.csv) · [Comparaison par station](bilan.csv) · [Registre final](registre.csv) · [Sortie des sondes](controle.txt)

| Secteur | Avant | Levés | Après | Dont contacts après |
|---|---:|---:|---:|---:|
| 1ᵉʳ | 138 | 6 | 132 | 39 |
| 2ᵉ | 4 | 0 | 4 | 0 |
| 3ᵉ | 7 | 1 | 6 | 1 |
| 5ᵉ | 160 | 130 | 30 | 3 |
| 7ᵉ | 44 | 18 | 26 | 13 |
| 9ᵉ | 16 | 11 | 5 | 4 |
| 10ᵉ | 16 | 3 | 13 | 9 |
| Total | 385 | 169 | 216 | 69 |

Le relevé reprend 107 066 stations, dont 478 exclues car incomplètes. Aucun nouveau signal. Les trois seuils de la [méthode précédente](../v99/README.md) sont inchangés. Le nombre de contacts statiques passe de 111 à 69. Une station peut détecter le même obstacle que sa voisine.

La carte annote chaque station. Son filtre distingue quatre cas.

- 128 mesures de relief dépassent seulement le seuil latéral de 45 cm à deux mètres du centre.
- 19 mesures dépassent le seuil de 30 cm dans le sens du trajet sur deux mètres, avec ou sans écart latéral.
- Pour 47 contacts, la [sonde](../v90/sonde.cpp) trouve un segment libre de deux mètres en se décalant de 0,5 à 1,5 m de côté. Le déplacement latéral lui-même et la suite du trajet ne sont pas garantis.
- Pour 22 contacts, la sonde ne trouve aucun segment libre à ces décalages. Six se trouvent sur les anciens axes de la Canopée, trois sur Alexandre III, trois à Port-Royal, un à Iéna et un à Bellefond. Huit autres points demandent de vérifier les accès avant toute ouverture dans le bâti. Quatre se trouvent aux Invalides, deux au passage E/9, un au passage F/7 et un dans la ruelle de la Roche.

Pour la Canopée, utiliser les deux cheminements du [Forum](../v94/forum.md). La sonde de terrain lit la rue basse sous un tablier. Les [tests du 5ᵉ](../../tests/cinq98.cpp), du [7ᵉ](../../tests/sept99.cpp) et du [pont Alexandre III](../../tests/reperes.cpp) vérifient les étages séparément.

## Contrôles et reproduction

Le [test rues100](../../tests/rues100.cpp) balaie les [28 axes](axes.txt) avec le gabarit du drone dans les deux sens, à trois hauteurs et trois décalages, puis contrôle cinq appuis au sol. Les 509 contrôles statiques passent. Sur la ligne centrale nominale, 14 axes rencontraient un obstacle [avant](profils-avant.txt), aucun [après](profils-apres.txt). Chaque colonne de ces profils est décalée de 10 cm par rapport à la précédente. Le point marque un trajet libre dans les deux sens. Aucun de ces balayages n’inclut les piétons mobiles.

Les scripts reprennent les données OpenStreetMap des campagnes précédentes, © contributeurs OpenStreetMap, ODbL 1.0, les mesures IGN LiDAR HD sous Licence Ouverte 2.0 et les profils du moteur. Les raccords et les déplacements de mobilier sont des choix de modélisation. Voir les fiches par secteur pour les limites.

Depuis la racine, dans l’environnement de préparation de Paris, avec le même extrait OSM que la [campagne précédente](../v99/README.md), générer le calque dans un dossier de travail. Le test du registre charge la carte intégrée. Seule la génération de l’album requiert les captures privées des deux exécutions du relais.

```sh
w=.work/rues100
mkdir -p "$w"
python3 tools/paris_rues100.py --out "$w/ruesfin.ikh"
cmp "$w/ruesfin.ikh" assets/paris/ruesfin.ikh
PYTHONPATH=tools python3 docs/v100/maillage.py
python3 docs/v100/verifier.py "$osm"
osm="$osm" python3 docs/v92/fond.py "$w"
PYTHONPATH=tools python3 docs/v92/empreintes.py "$w"
c++ -O2 -std=c++20 -DNDEBUG -Isrc docs/v92/departs.cpp -o "$w/departs" -lglm -lz -lSDL3
python3 docs/v100/atlas.py "$w"
```

### Lecture des images

L’album contient 30 cadrages identiques avant et après, puis 12 vues complémentaires. La légende précise l’intervention ou le point à surveiller. Les vues des pylônes d’Alexandre III, de l’allée Elsa-Triolet et de la place Raoul-Follereau servent notamment à contrôler les obstacles conservés.

Au port de Montebello, le passage sous la culée est dégagé. Depuis la Seine, la maçonnerie garde par endroits un bord en dents de scie, déjà visible sur le relevé précédent. Les rives au droit de la passerelle Debilly et au port Saint-Bernard restent anguleuses. Une reprise des parements devra préserver la ligne d’eau et les différences de niveau. Sur 30 dalles de terrain contrôlées, les 6 204 triangles qui atteignent le niveau de la Seine sont identiques octet pour octet. Les deux blocs de façade déplacés dans le 5ᵉ ne présentent aucune face retournée.

Les rapports matériels confirment AMD Radeon 780M Graphics, RADV PHOENIX, Wayland et Vulkan, profil Extrême 110 %, rendu interne 2 112 × 1 320, TAA et MSAA 4×. Les images sont hors écran. La cadence d’encodage des séquences du relais ne mesure pas les performances en vol.

Pour reconstruire l’album avec les captures locales du relais, conserver les répertoires `quartiers-paris-1798290528530` et `quartiers-paris-1798291810114` ainsi que leurs rapports, puis exécuter `python3 docs/v100/comparer.py quartiers-paris-1798291810114`. Les fichiers HTML livrés s’ouvrent directement hors ligne.

### Vérifications locales

Les 180 tests CTest et 191 tests Python réussissent. Les 25 fichiers d’éclairage local reconstruits sont identiques dans les ressources et le dossier de compilation. Les 276 entrées du manifeste Linux sont vérifiées. La génération de `ruesfin.ikh` reproduit le SHA-256 `a612f22cebaa4a7070144a84ed679ac57bd75bd9120fd3098d1f673443410866`.
