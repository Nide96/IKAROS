# IKAROS 0.61-dev · Les façades de Paris

## Où voler

Dans **Ma rue**, appuie sur **N**. Cherche le **boulevard Pereire** (79 ajouts), la **rue Legendre** (72) ou la **rue Jouffroy d’Abbans** (59). Vole de biais à hauteur des étages pour observer le relief des appuis, des encadrements et des garde-corps. La recherche t’amène sur la voie. Les façades peuvent se trouver plus loin dans la rue.

Le [catalogue](facades.csv) donne le milieu de chaque pan en longitude et latitude. Les 10 000 premières lignes reprennent la 0.60. Les identifiants 10 001 à 21 021 couvrent les ajouts. Les libellés proviennent de la voie proche et peuvent différer de la recherche dans le jeu, surtout aux carrefours.

## Ce qui change

La sélection parcourt le maillage de base et les couches qui le remplacent, sans quota par quartier. Elle retient un pan de façade par bâtiment ordinaire compatible avec le générateur. Le pan doit donner sur une voie nommée, présenter trois à sept travées et avoir un dégagement suffisant. Les monuments protégés, les pans obstrués et le fond de carte lointain sont exclus. Les entrées, les boutiques et les toits conservent leur géométrie.

Le catalogue compte 394 570 baies sur 2 916 voies. Sur les 11 021 façades ajoutées, 2 988 proviennent des couches de correction de la ville. La sélection croise les données de la BD TOPO IGN avec les géométries du jeu. Les métadonnées locales de Panoramax suggèrent des vues candidates pour 135 ajouts. Les reliefs sont procéduraux et aucune photographie supplémentaire n’est distribuée. Voir les [crédits](../../CREDITS.md).

La carte comporte des façades dans les vingt arrondissements et les communes voisines. Les limites de vol restent inchangées. Le milieu de 17 468 pans se trouve à l’intérieur, dont 8 057 ajouts. Dans le 20ᵉ, seuls 3 pans sur 261 remplissent ce critère. La présence d’un pan dans le catalogue ne garantit ni sa visibilité ni un accès direct en vol.

## Construire et vérifier

CMake vérifie et réassemble les 32 fragments de l’archive. Les [ancrages](../../tools/paris_carte.csv) sont fournis pour la régénérer. Le moteur charge les 42 092 pages à la demande. Les 20 050 pages précédentes conservent le même index et les mêmes données compressées. Chaque nouvel emplacement possède deux pages de relief, à 132 m et à 58 m de portée nominale. Le chargement regroupe les pages par tuiles. Le rendu et les collisions utilisent la même géométrie de proximité. Le jeu fonctionne hors ligne, sans DuckDB.

Pour contrôler l’archive sur CPU après la configuration CMake, lancer ces commandes depuis la racine des sources.

```bash
set -e
python3 -B tools/paris_ornements.py
PYTHONPATH="$PWD/tools" python3 -B -m unittest discover -s tests -p test_paris_serie.py
python3 -B tools/check_paris_modenatures.py
tmp=$(mktemp)
python3 -B tools/paris_modenatures.py "$tmp"
cmp "$tmp" assets/paris/modenatures.ikd
rm -f -- "$tmp"
```

La génération de référence utilise Python 3.14.10, NumPy 2.6.0 et zlib 1.3.1.zlib-ng. Une autre bibliothèque de compression peut produire des octets différents. La compilation à partir des fragments ne dépend pas de cet environnement. Pour modifier volontairement les données, exécuter `python3 -B tools/paris_modenatures.py assets/paris/modenatures.ikd --parts`, reconfigurer CMake, reconstruire l’outil d’éclairage et recalculer la lumière locale avant de renouveler le manifeste de distribution.

## In English

Open **My street** and press **N**. Look for Boulevard Pereire, Rue Legendre or Rue Jouffroy d’Abbans. Fly at upper-floor height at a shallow angle to see window surrounds and railings.

The [catalogue](facades.csv) lists 21,021 façades on 2,916 streets. IDs 10,001 through 21,021 are new. The selection covers compatible street fronts, at most one per building, using both the base geometry and the final replacement layers. It preserves protected sites. Details are procedural. No new photographs are included.

The flight boundary is unchanged. It contains the midpoints of 17,468 fronts including 8,057 additions. Some parts of the map remain largely out of reach, particularly the 20th arrondissement. CMake verifies and joins 32 fragments. The engine streams nearby geometry from disk and uses it for both rendering and contact. No database or network connection is required in flight.
