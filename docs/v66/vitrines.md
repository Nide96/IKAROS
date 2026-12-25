# IKAROS 0.23 · Les commerces vus depuis la rue

À Paris, descendez à hauteur des auvents à Bastille ou le long des terrasses des Halles. À Perth, les vitrines sont particulièrement nombreuses dans le centre, près de Murray Street. Déplacez le drone latéralement pour voir les objets au premier plan passer devant l’arrière-boutique. La nuit, la chaleur de l’intérieur contraste avec les reflets de la rue.

| Secteur | Cafés | Restaurants | Boulangeries | Fleuristes | Librairies | Total | Tables ajoutées |
|---|---:|---:|---:|---:|---:|---:|---:|
| Les Halles et Saint-Eustache | 25 | 68 | 3 | 1 | 1 | 98 | 2 |
| Haussmann | 27 | 77 | 5 | 1 | 0 | 110 | 5 |
| Gare de l’Est | 6 | 34 | 3 | 0 | 1 | 44 | 0 |
| Bastille | 16 | 49 | 8 | 3 | 3 | 79 | 0 |
| Murray Street et centre | 47 | 67 | 5 | 1 | 5 | 125 | 5 |
| Riverside | 5 | 7 | 0 | 0 | 0 | 12 | 2 |
| Elizabeth Quay | 0 | 1 | 0 | 0 | 0 | 1 | 1 |
| **Ensemble** | **126** | **303** | **24** | **6** | **10** | **469** | **15** |

Les 15 nouvelles tables accueillent 30 clients. Leurs gestes et le service sont décrits avec les [promenades du quartier](promenades.md). Le nombre de vitrines mesure la couverture de cette couche de décor dans sept secteurs. Un point absent n’implique aucune conclusion sur l’activité commerciale réelle.

## De la carte au seuil

La [base adaptée](../../src/storefront_data.inc) est disponible sous [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/), © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright). Elle conserve les identifiants, secteurs et coordonnées des nœuds sources. Les deux fichiers PBF sont ceux du [mobilier urbain](mobilier.md), avec leurs dates et empreintes. Les commerces ont été extraits directement de ces données par [storefronts.py](../../tools/storefronts.py). Le mobilier et les commerces suivent des traitements distincts.

1. Filtrer les 756 points sélectionnés à Paris et 252 à Perth en fonction de l’accès et des chemins alentour. Les enseignes, couleurs, auvents, contenus des vitrines et tables relèvent de la direction artistique du jeu. Les conditions d’accès réelles peuvent avoir évolué.
2. Partir de la hauteur d’une voie voisine et rechercher le premier mur visible, à 8,5 m au maximum du point commercial. La [sonde](../../tools/storefront_probe.cpp) exige 4,70 m de façade continue à quatre hauteurs. Elle vérifie le sol sur onze colonnes, l’accès sur 3,62 m de profondeur et l’absence d’obstacle devant le vitrage. Cette recherche évite de prendre une corniche ou un balcon pour un trottoir.
3. Écarter les implantations gênant la circulation ou le mobilier. Ajouter une table lorsque la pente et le dégagement le permettent. Le contact avec le verre, le soubassement, les montants et la toile utilise le même repère que le dessin. Le drone passe sous l’auvent. Les boutiques ne sont pas visitables.

## Dessin et coût

Le [générateur de vitrines](../../tools/bake_storefronts.cpp) dessine le mobilier intérieur, les produits et les lettres en Open Sans. Les cinq couches RGBA de 608 × 608 pixels prennent environ 9,40 Mio avec leurs niveaux de filtrage. Les 80 titres disponibles tiennent dans les quatre canaux des mêmes bandes de lettrage. Chaque point choisit un titre dans la langue locale en maximisant la distance à sa précédente utilisation, jusqu’à 160 m. Le cadrage du menu varie par travées entières pour garder le texte lisible.

Le [maillage](../../src/storefront_render.hpp) est ajouté une fois au chargement, en réservant d’avance l’espace nécessaire. Le vitrage, les panneaux et la toile forment un préfixe commun. À moins de 57 m s’ajoutent les poignées, moulures et liserés. La passe de réflexion utilise la version simplifiée jusqu’à 97 m. La façade ajoutée reste dessinée jusqu’à 184 m. Le [matériau partagé](../../src/perth_surfaces.hpp) simule deux profondeurs par projection, limite le regard aux bords de la pièce et coupe les détails trop lointains.

## Reproduction locale

Depuis la racine, avec les deux cartes du jeu et les dépendances Python décrites dans le [guide du mobilier](mobilier.md), placer les deux PBF de référence dans le dossier `source`. La compilation et ces vérifications fonctionnent sur CPU.

```sh
source=.work/phase3-023/furniture
work=$(mktemp -d)
cmake --build build --target ikaros_shop_probe ikaros_storefronts storefront_test
python3 -B tools/storefronts.py --source "$source" --work "$work" --probe "$PWD/build/ikaros_shop_probe"
cmp "$work/storefront_data.inc" src/storefront_data.inc
build/ikaros_storefronts "$work/storefronts.png"
cmp "$work/storefronts.png" assets/perth/materials/storefronts.png
ctest --test-dir build -R '^(storefront|gpu_textures)$' --output-on-failure
```

Des versions différentes de FreeType ou de la bibliothèque PNG peuvent modifier les octets du dessin. Les contrôles portent aussi sur les masques de chaque nom, les triangles, la continuité des façades et du sol, les places assises, les niveaux de détail et les collisions.
