# IKAROS · Crédits et licences des ressources

**[Nide (Nide96)](https://github.com/Nide96)** a conçu le projet, défini les défis de pilotage et mené les essais en vol. Le simulateur est son quatrième challenge avec **Astra 6.3**. Il a été développé avec l’aide de **Codex** d’OpenAI.

Le code original d’IKAROS est publié sous [licence MIT](LICENSE). Les données géographiques, modèles et photographies conservent leurs licences propres. Les crédits s’appliquent aussi aux cartes visibles dans les captures et les vidéos du projet.

## Paris · La Seine

| Source | Utilisation dans IKAROS | Licence |
|---|---|---|
| © IGN · [BD TOPO®](https://www.data.gouv.fr/datasets/bd-topo-r), [BD ORTHO®](https://www.data.gouv.fr/datasets/bd-ortho-r), LiDAR HD [terrain](https://www.data.gouv.fr/datasets/mnt-lidar-hd) et [hauteurs](https://www.data.gouv.fr/datasets/mnh-lidar-hd) | Terrain, emprises, hauteurs, voirie, hydrographie et vues aériennes. Extraction du 18 décembre 2026, reprojection, simplification et découpage en secteurs. | [Licence Ouverte 2.0](https://www.etalab.gouv.fr/licence-ouverte-open-licence/) |
| © IGN · [Nuages de points LiDAR HD](https://www.data.gouv.fr/datasets/nuages-de-points-lidar-hd) | Cinq dalles de la mission 22LHDKE du 3 mars 2023, extraites le 19 décembre 2026. Reconstruction hors ligne des toitures avec [Roofer 1.0.0](https://github.com/3DBAG/roofer/releases/tag/v1.0.0) de 3DBAG, puis [conversion et contrôle](tools/paris_lidar.py). | [Licence Ouverte 2.0](https://www.etalab.gouv.fr/licence-ouverte-open-licence/) |
| © Ville de Paris · Plan de voirie, [passages piétons](https://opendata.paris.fr/explore/dataset/plan-de-voirie-passages-pietons/) et [bordures](https://opendata.paris.fr/explore/dataset/plan-de-voirie-trottoirs/) | Extraits du 19 décembre 2026. Reprojection et simplification des tracés de Rivoli dans [le rendu de la chaussée](src/paris_render.hpp). | [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/) |
| © Immergis pour la Ville de Paris · [Panoramax IGN](https://panoramax.ign.fr/), [séquence 1](https://panoramax.ign.fr/api/collections/9fe7f3ab-14e3-4174-8731-b06e31d9577b) et [séquence 2](https://panoramax.ign.fr/api/collections/600d5cee-5328-4dd4-8838-5f27ef85aa59) | 70 panoramas du 8 mai 2025, extraits le 18 décembre 2026. Redressement, recadrage et recompression de 72 vues de façades. [Liste des clichés et projections](assets/paris/facades.json). | [Licence Ouverte 2.0](https://www.etalab.gouv.fr/licence-ouverte-open-licence/) |
| © Ville de Paris · [Arbres](https://opendata.paris.fr/explore/assets/les-arbres/), [éclairage public](https://opendata.paris.fr/explore/assets/eclairage-public/), [terrasses et étalages](https://opendata.paris.fr/explore/assets/terrasses-autorisations/) | Extraits du 18 décembre 2026. Repérage et filtrage des arbres et lampadaires, rapprochement des terrasses et des façades. | [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/) |
| © 2026 [Codriver / 9570-6198 Québec inc.](https://3d-assets.codriver.io/) | 33 modèles de monuments et de ponts en deux niveaux de détail. Décodage, changement de repère, ajustement au relief, adaptation des matériaux et conversion en triangles. | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright) | Coordonnées, emprises et axes géographiques utilisés par les modèles Codriver. | [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/) |

La [notice de Paris](assets/paris/NOTICE.txt) détaille les monuments et les références des reconstructions. Les ensembles de la Concorde et de Bastille incluent aussi les fontaines de la Concorde et la colonne de Juillet. Les [modèles de la révision utilisée](https://github.com/codriver-io/codriver-3d-assets/tree/e9619339dd3d74d81cb87302e4692082e0c3dbff/public/models) sont identifiés par leurs [empreintes SHA-256](tools/paris.sha256). Comme le précise [Codriver](https://3d-assets.codriver.io/licenses), la licence des modèles couvre les contributions de leurs auteurs. Les éventuels droits sur les œuvres architecturales représentées et les marques restent distincts.

## Perth · Elizabeth Quay

La scène géographique provient de [Perth Synthetic Reality v1.0.0](https://github.com/elcronos/perth-synthetic-reality/releases/tag/v1.0.0), par **elcronos** et les contributeurs du projet. Merci à **agileandy** pour la [contribution au mode conduite et à mapz](https://github.com/elcronos/perth-synthetic-reality/pull/1). IKAROS extrait les couches géographiques, découpe le maillage, rééchantillonne le sol et le ciel, simplifie la végétation et déduit des voies de circulation à partir des véhicules placés dans la scène.

- Les données cartographiques © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright) et la base géographique adaptée sont sous [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/).
- Les [bordures de voirie](https://www.arcgis.com/home/item.html?id=a5412ab1df0045df87b748f644831ed2) © City of Perth, adaptées pour estimer les largeurs de chaussée, sont sous [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- Les données [Microsoft Global ML Building Footprints](https://github.com/microsoft/GlobalMLBuildingFootprints) complètent les contours et hauteurs des bâtiments. Conserver le [texte de la CDLA Permissive 2.0](assets/perth/CDLA-Permissive-2.0.txt) avec ces données.
- Le relief modifié provient de [Copernicus WorldDEM-30](https://dataspace.copernicus.eu/explore-data/data-collections/copernicus-contributing-missions/collections-description/COP-DEM). La [notice de Perth](assets/perth/NOTICE.txt) reproduit la mention complète de DLR, Airbus Defence and Space, l’Union européenne et l’ESA.

Le [manifeste d’origine](assets/perth/CREDITS.md) décrit aussi des éléments du projet amont absents du simulateur. Les [empreintes des entrées](tools/perth.sha256) recensent la sélection effectuée par IKAROS. La [licence MIT du projet amont](assets/perth/LICENSE-perth.txt) concerne son logiciel. La scène conserve les conditions des sources ci-dessus.

## Bases géographiques adaptées

Les bases adaptées sont mises à disposition sous [Open Database License 1.0](https://opendatacommons.org/licenses/odbl/1-0/). Les fichiers suivants permettent de les lire dans le moteur. Les outils de préparation documentent leurs transformations.

| Carte | Fichiers de la base adaptée | Préparation |
|---|---|---|
| [Paris](assets/paris/) | `seine.ikp`, `metro.iks`, `metro.iks.1`, `metro.iks.2`, `lamps.ikl`, `streets.iks` | [Sources](tools/paris_fetch.py) · [Conversion](tools/paris_pack.py) · [Modèles](tools/paris_models.py) · [Façades](tools/paris_fronts.py) |
| [Perth](assets/perth/) | `quay.ikp`, `metro.iks`, `groves.ikg`, `central.ikt`, `streets.iks` | [Sources](tools/perth_fetch.py) · [Conversion](tools/perth_pack.py) · [Secteurs](tools/perth_metro.py) · [Voirie](tools/perth_streets.py) |

Pour partager une capture ou un film de ces villes, joindre les crédits de la carte concernée et un lien vers cette page et les données adaptées. Les [recommandations de la fondation OpenStreetMap](https://osmfoundation.org/wiki/Licence/Attribution_Guidelines) couvrent les jeux, les simulations et les vidéos.

## Drone, images et son

- Le drone IK04 a été modélisé pour IKAROS avec [Blender](https://www.blender.org/). Voir la [scène source](assets/IK04.blend), le [maillage](assets/IK04.mesh) et le [script de construction](tools/airframe.py).
- Le ciel urbain reprend [Industrial Sunset (Pure Sky)](https://polyhaven.com/a/industrial_sunset_puresky) de **Sergej Majboroda et Jarod Guest**, Poly Haven, [CC0](https://polyhaven.com/license), rééchantillonné pour le moteur.
- Les planches de textures [sols](assets/perth/materials/ground.png) et [structures](assets/perth/materials/structures.png) ont été créées pour IKAROS avec la génération d’images d’OpenAI. Les shaders ajoutent du relief et des détails de surface.
- Le relief du Val d’Or et les [bruitages du simulateur](src/sound.hpp) sont procéduraux. Le moteur synthétise notamment les rotors, le vent, les chocs et l’eau.

## Musique du film des trois cartes

**Edvard Grieg, *Dans l’antre du roi de la montagne*, Peer Gynt, suite n° 1, op. 46, IV.** La [partition pour piano](https://imslp.org/wiki/Peer_Gynt_Suite_No.1,_Op.46_(Grieg,_Edvard)#IMSLP66080) de Grieg est celle de l’édition Peters de Leipzig, cotage 9563, vers 1910, pages 16 à 20, IMSLP 66080, domaine public.

Le [script de rendu](tools/grieg.py) adapte les 88 mesures aux deux minutes du film. Il réduit certaines voix intérieures, répartit les parties entre instruments synthétisés et cale le tempo sur les vols. Il ne contient aucun enregistrement tiers. Le jeu reste indépendant de cet export.

## Logiciels utilisés

La [compilation](CMakeLists.txt) utilise [SDL 3](https://www.libsdl.org/), [GLM](https://github.com/g-truc/glm), [libepoxy](https://github.com/anholt/libepoxy), OpenGL, EGL, [FreeType](https://freetype.org/), [libpng](https://www.libpng.org/pub/png/libpng.html), [libjpeg-turbo](https://libjpeg-turbo.org/), [zlib](https://zlib.net/), [libcurl](https://curl.se/libcurl/) et [json-c](https://github.com/json-c/json-c). Le dépôt inclut [Open Sans](fonts/OpenSans-OFL.txt) par The Open Sans Project Authors et [Fira Code](fonts/FiraCode-OFL.txt) par The Fira Code Project Authors, sous SIL Open Font License 1.1. Les paquets Linux incluent SDL3, libepoxy, FreeType, libpng, libjpeg-turbo, zlib, json-c, Brotli et une version statique de libcurl limitée à HTTP. Leurs notices et celle de GLM se trouvent dans `share/ikaros/licenses/`. Le système ou la plateforme Flatpak fournit le pilote graphique, EGL et les bibliothèques système. Les noms Xbox, PlayStation et DualSense identifient les manettes concernées. Ils n’impliquent aucune affiliation avec Microsoft ou Sony.

Les outils de préparation utilisent notamment Python, NumPy, SciPy, Pillow, Requests, Shapely, Rasterio, affine, pyproj et mapbox-earcut. [meshoptimizer v0.22](https://github.com/zeux/meshoptimizer/tree/v0.22), par Arseny Kapoulkine, sous MIT, sert à décoder les modèles lors de la préparation de Paris. [FFmpeg](https://ffmpeg.org/) assure l’encodage vidéo. Ces outils s’installent séparément.
