# IKAROS · Crédits et licences des ressources

## Auteur et contributions

- **[Nide (Nide96)](https://github.com/Nide96) · Auteur et pilote d’essai**. Nide a imaginé IKAROS, choisi les terrains de vol, défini les défis de pilotage et mené les essais sur son ThinkPad. IKAROS est son quatrième défi avec **Astra 6.3**.
- **Codex (OpenAI) · Contributeur IA**. Sous la direction de Nide, Codex a contribué au code de simulation, à l’intégration des cartes de Perth et de Paris, aux moteurs de rendu OpenGL et Vulkan, aux tests automatisés et à la documentation bilingue.

## Licences

Le code original d’IKAROS est publié sous [licence MIT](LICENSE). Les données géographiques, modèles et photographies conservent leurs licences propres. Les crédits s’appliquent aussi aux cartes visibles dans les captures et les vidéos du projet.

## Paris 18ᵉ · 0.68.6

Le [viaduc de la ligne 2](tools/paris_ligne2/README.md) utilise les tracés © [contributeurs d’OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, et les altitudes du décor existant. Les stations et les rames, modélisées pour le jeu, sont interprétées. Les navettes n’utilisent pas les horaires du réseau.

## Paris 18ᵉ · 0.68.5 et 0.68.4

L’extension du boulevard Ornano au boulevard Ney reprend ces sources et l’inventaire [Les arbres de Paris](https://opendata.paris.fr/explore/dataset/les-arbres/) de la Ville de Paris (ODbL). Le plan dessiné du secteur nord est dérivé de ces relevés et d’OpenStreetMap. Les [accès au métro et les quais](tools/paris_ornano/README.md) sont des modèles originaux.

Les données de relief, de bâti et de végétation proviennent du [LiDAR HD de l’IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0. Tracés et repères © [contributeurs d’OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Les références visuelles, les sources municipales et les choix de restitution sont détaillés dans le [guide du 18ᵉ](tools/paris_nord18/README.md) et les notices de chaque couche. Les modèles et décors sont des interprétations pour le simulateur.

## Paris 20ᵉ · 0.68.3

Les tracés et points de repère proviennent des données © contributeurs [OpenStreetMap](https://www.openstreetmap.org/copyright) sous ODbL 1.0. Les profils et relevés reposent sur le LiDAR HD © IGN sous Licence Ouverte 2.0. Les motifs de la rue Dénoyez et les volumes funéraires sont des créations procédurales. Les guides documentent les observations et les choix de restitution pour [Notre-Dame-de-la-Croix](tools/paris_vingt/README.md), [Gambetta](tools/paris_vingt_gambetta/README.md), [le Père-Lachaise](tools/paris_vingt_lachaise/README.md) et [les voies du quartier](tools/paris_vingt_axes/README.md).

## Paris 12ᵉ · 0.68.2

Gare de Lyon, avenue Ledru-Rollin, Aligre et les axes du 12ᵉ utilisent la BD TOPO et les nuages LiDAR HD © IGN (Licence Ouverte 2.0), ainsi que les relevés © contributeurs d’OpenStreetMap (ODbL 1.0). Le [guide des sources et des choix de modélisation](tools/paris_douze/README.md) réunit les références et les notices des cinq calques.

## Paris 11ᵉ · 0.68.1

Les cinq surcouches du 11ᵉ utilisent le relief, les voies et les bâtiments de Paris Est, le LiDAR HD © IGN (Licence Ouverte 2.0), les relevés de la Ville de Paris et les données © [contributeurs d’OpenStreetMap](https://www.openstreetmap.org/copyright) (ODbL 1.0). Les sculptures, reliefs et commerces sont des interprétations. Les photographies de référence ne sont pas redistribuées. Les indications de provenance, les références visuelles et les limites de chaque lot figurent dans les notices suivantes.

- [Saint-Ambroise, Saint-Joseph-des-Nations et Sainte-Marguerite](tools/paris_onze_eglises/README.md)
- [Mairie du 11ᵉ, Léon-Blum et place du 8-Février-1962](tools/paris_onze_places/README.md)
- [Cirque d’Hiver, Bataclan et étages](tools/paris_onze/README.md)
- [Rues, commerces et boulevards](tools/paris_onze_axes/README.md)

## Paris Est 0.68

Les fichiers `belleville.ikh`, `belleville.iks`, `belleville.ikt` et `lointain.ikh` étendent le relief, les immeubles, les arbres et les textures de Paris. Les bordures de décor dépassent le périmètre de vol. Les hauteurs manquantes, les façades et une partie de la végétation sont interprétées pour le simulateur.

- © [IGN](https://geoservices.ign.fr/lidarhd), [Licence Ouverte 2.0](https://www.etalab.gouv.fr/licence-ouverte-open-licence/). Sol, hauteurs et intensité LiDAR HD. Orthophotographies pour les 24 dalles orientales. Pour les 60 autres dalles, les couleurs sont synthétisées à partir du relief, des retours laser et de l’occupation des sols.
- © [contributeurs d’OpenStreetMap](https://www.openstreetmap.org/copyright), [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). Bâtiments, voirie et occupation des sols.
- © [Ville de Paris](https://opendata.paris.fr/explore/dataset/les-arbres/), ODbL 1.0. Inventaire des arbres.

## Paris et radiocommandes 0.51 à 0.54

[Notes de version et captures](docs/after-050/README.md) · [English release notes](docs/after-050/README.en.md)

### Carte, terrain et végétation

- **© [contributeurs d’OpenStreetMap](https://www.openstreetmap.org/copyright)**, [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). Les tracés des quais, chemins, passages, voies ferrées et points de commerce ont été adaptés à la géométrie et aux collisions du simulateur. Exemples de contrôle au [pont Neuf, chemin nord](https://www.openstreetmap.org/way/53574167) et [chemin sud](https://www.openstreetmap.org/way/53574172), à [Legendre](https://www.openstreetmap.org/way/34857431), à [Cardinet](https://www.openstreetmap.org/way/34682113) et sur la [Petite Ceinture](https://www.openstreetmap.org/way/31093943).
- **© IGN, [LiDAR HD](https://geoservices.ign.fr/lidarhd)**, [Licence Ouverte 2.0](https://www.etalab.gouv.fr/licence-ouverte-open-licence/). Profils de sol, appuis visibles, hauteurs des tabliers, pentes et toitures en Lambert-93 et IGN69. Dalles de référence pour les quais et la Cité, 0649 à 0651 sur la rangée 6863. Montmartre, 0651_6866. Odéon, 0651_6862. Legendre et Cardinet, 0649_6866. Plantes et Didot, 0650_6859 et 0649_6859. Les parties masquées par les ponts et les immeubles sont interprétées à partir des accès et de photographies.
- **© Ville de Paris**, ODbL 1.0. [Les arbres](https://opendata.paris.fr/explore/assets/les-arbres/) pour le rapprochement des essences avec les arbres du jeu. [Autorisations de terrasses et étalages](https://opendata.paris.fr/explore/assets/terrasses-autorisations/) pour le repérage des terrasses. Les commerces, leurs articles et l’occupation des tables sont des créations du jeu.

### Références visuelles et historiques

Les liens ci-dessous renvoient à des documents de comparaison. Les illustrations des notes de version sont des captures d’IKAROS. Les nouvelles fresques des Tuileries, les enseignes et les intérieurs ont été dessinés pour le jeu. Les crédits antérieurs des textures et photographies intégrées restent applicables.

- **Quais et faune**. [Apur, aménagement des berges](https://50ans.apur.org/fr/home/2008-2017/paris-lamenagement-des-berges-de-seine-1340.html), [port de Solférino sur Wikimedia Commons](https://commons.wikimedia.org/wiki/Category:Port_de_Solf%C3%A9rino), [Visit Paris Region, port des Invalides](https://www.visitparisregion.com/en/rosa-bonheur-sur-seine) et [Time Out Paris, tunnel des Tuileries](https://www.timeout.fr/paris/actualites/depuis-cet-ete-le-tunnel-des-tuileries-entierement-est-recouvert-doeuvres-street-art-090822). Oiseaux.net pour les silhouettes et plumages du [colvert](https://www.oiseaux.net/oiseaux/canard.colvert.html) et de la [bernache du Canada](https://www.oiseaux.net/oiseaux/bernache.du.canada.html), complété par [Roman T. Brewka](https://birdsofnewyork.com/canada_goose/), [Birdfact](https://www.birdfact.com/articles/mallard-nesting) et le Cornell Lab of Ornithology.
- **Passages et façades**. Paris la douce pour [Dauphine](https://www.parisladouce.com/2017/11/paris-passage-dauphine-echappee.html), [Nevers](https://www.parisladouce.com/2018/02/paris-carrefour-curie-un-ensemble.html) et la [cour du Commerce](https://www.parisladouce.com/2016/11/paris-la-cour-du-commerce-saint-andre.html). [ImagesDéfense, Institut de France](https://imagesdefense.gouv.fr/fr/vue-aerienne-de-l-institut-de-france-et-du-pont-des-arts.html), [JLL, boulevard Haussmann](https://immobilier.jll.fr/location-bureaux/bureaux-a-louer-paris-75008-701517) et [rue Rambuteau sur Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Rue_Rambuteau_-_Paris_I_%28FR75%29_-_2023-05-07_-_1.jpg).
- **Monuments et rails**. [Théâtre de l’Odéon](https://www.theatre-odeon.eu/english), [ministère de la Culture, notice Mérimée PA75040011](https://pop.culture.gouv.fr/notice/merimee/PA75040011), [Monumentum, presbytère de Notre-Dame](https://monumentum.fr/monument-historique/pa75040011/paris-4e-arrondissement-presbytere-de-la-cathedrale-notre-dame-de-paris), [Apur, inventaire de la Petite Ceinture](https://www.apur.org/sites/default/files/documents/petite_ceinture_inventaire.pdf#page=46). Photographies de Mbzt sur Wikimedia Commons aux [Abbesses](https://commons.wikimedia.org/wiki/File:P1040858_Paris_XVIII_passage_des_Abbesses_rwk.jpg), à [Cardinet](https://commons.wikimedia.org/wiki/File:P1300368_Paris_17_voies_vues_depuis_pont_Cardinet_rwk.jpg) et depuis [Jean-Moulin](https://commons.wikimedia.org/wiki/File:P1380452_Paris_XIV_petite_ceinture_jean-Moulin_rwk.jpg).

### Commandes de vol et outils

- **Nide** a testé l’installation de la règle USB depuis le lanceur, la reconnexion, les manches et le vol sur sa DJI RC-N3 sous Linux. Les tests de non-régression Acro réutilisent les références [TII Racing](#physique-de-vol-acro--020). Les captures de l’interface utilisent des valeurs simulées.
- **Andrea Piani**, [djirc-mac](https://github.com/andreapianidev/djirc-mac/blob/main/docs/PROTOCOL.md) (MIT). Documentation du protocole et [captures publiques de RC-N3](https://github.com/andreapianidev/djirc-mac/tree/main/captures) relues hors ligne pour vérifier les cinq axes et les messages des boutons. Les fichiers CSV tiers ne sont pas distribués.
- **usatenko**, [DjiMini2RCasJoystick](https://github.com/usatenko/DjiMini2RCasJoystick) (Apache-2.0), [RCSimBridge](https://github.com/reliasdomi/RCSimBridge/blob/cce8961161eaa17a5dc410f0fae0e55b08d507ea/docs/COMPATIBILITY.md) et [Joy Bridge](https://github.com/nablaone/labs/blob/3d425a1ed0efd9b881d1e6eac4ebb7b224934be1/joy-bridge/ESP32_BT_BRIDGE.md) pour les échanges série et les observations sur les RC-N1 et RC-N2. Autres approches étudiées chez [KrysKernel](https://github.com/KrysKernel/DJI-RC-Nx-Simulator-Gamepad), [eraycn](https://github.com/eraycn/dji-rc-n3) et [gladiusxosmium](https://github.com/gladiusxosmium/DJI-RC-N3-Joystick_MACOS). Le jeu utilise son propre lecteur série et un joystick virtuel SDL interne.
- Pour les DJI FPV 2 et 3, [signalement SDL](https://github.com/libsdl-org/SDL/issues/16473) et [retour d’un utilisateur Debian](https://steamcommunity.com/app/410340/discussions/1/640179666902122415/) sur les noms et identifiants USB. La prise en charge est indépendante de DJI.
- **Arseny Kapoulkine**, [meshoptimizer v0.22](https://github.com/zeux/meshoptimizer/tree/v0.22), pour la simplification des maillages. Le [texte MIT](tools/third_party/meshoptimizer/meshoptimizer.h) accompagne les sources. Les données géographiques adaptées conservent leurs licences propres.

## Paris · Des Halles aux faubourgs

- Les [50 axes complémentaires](docs/v82/axes-canal.csv), les [contacts](docs/v82/contacts-canal.csv), les [bassins](tools/paris_bassins.py), les promenades du [9ᵉ](src/cadet_walks.hpp) et du [10ᵉ](src/canal_walks.hpp) s'appuient sur les données © [contributeurs d'OpenStreetMap](https://www.openstreetmap.org/copyright), sous ODbL 1.0. Le [pont Maria Pacôme](tools/paris_pacome.py) associe les contours OSM aux points de classe 17 du LiDAR HD IGN. Le [détail de la passerelle Arletty](tools/paris_canal_detail.py) reprend le modèle du canal des Récollets, ses points d'appui et les données de terrain IGN. [Méthode et limites](docs/v82/canal.md).
- [Relevé des rues](docs/v82/axes.csv), [contacts sur les axes](docs/v82/contacts.csv), [carte du centre au nord](docs/v82/Paris-Centre-Nord.html) et [positions des devantures](src/storefront_data.inc) © [contributeurs d'OpenStreetMap](https://www.openstreetmap.org/copyright). Les bases adaptées sont diffusées sous [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). [Sources et méthode](docs/v82/controle.md).
- Les [sept boutiques du Forum](tools/paris_forum.py), leurs enseignes fictives, les [articles en rayon](tools/paris_forum_detail.py) et les [parcours des clients](src/forum.hpp) sont des créations pour IKAROS. Les aménagements reprennent le sol et le repère du patio des Halles.

## Préparation des villes · 0.23

- © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), extraits distribués par [OpenStreetMap France](https://download.openstreetmap.fr/) et [BBBike](https://extract.bbbike.org/). Les bases adaptées du [mobilier](src/furniture_data.inc) et des [devantures](src/storefront_data.inc) sont disponibles sous [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). Les noms d’arrêts et les repères géographiques figurent dans les fichiers. Les enseignes commerciales et les intérieurs sont des créations du jeu.
- [OSM2World 0.4.0](https://osm2world.org/) · conversion externe de contrôle pour les formes et dimensions du [mobilier urbain](docs/v66/mobilier.md). Les maillages embarqués sont générés par IKAROS.
- [Eclipse SUMO](https://sumo.dlr.de/) · calcul hors ligne des [profils de freinage et de redémarrage](docs/v66/sumo.md) et des [deux circuits à feux coordonnés](docs/v69/README.md). Les données sont livrées dans `queues.ikq` et `corridor.ikc`. Le jeu ne distribue pas les exécutables de SUMO ou d’OSM2World.
- Perth · les [traversées écartées](tools/perth_freeways.csv) et les [parcours à pied déplacés](tools/perth_walks.csv) constituent des bases adaptées © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), sous [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/).
- [Open Sans](fonts/) · titres des abribus et [dessins de vitrines](tools/bake_storefronts.cpp) générés hors ligne. Les noms des établissements sont fictifs.
- **Richard Geldreich, Jr.** · [bc7enc](https://github.com/richgel999/bc7enc_rdo) · [licence MIT](tools/third_party/bc7enc/LICENSE). Encodage hors ligne des photographies de façades en BC7.
- **Arseny Kapoulkine** · [meshoptimizer 0.22](https://github.com/zeux/meshoptimizer/tree/v0.22) · [licence MIT](tools/third_party/meshoptimizer/meshoptimizer.h). Analyse et réordonnancement des triangles des détails urbains lors de la construction.

## Physique de vol Acro · 0.20

- **TII Racing** · [Race Against the Machine, v3.0.0](https://github.com/tii-racing/drone-racing-dataset/releases/tag/v3.0.0), données sous [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). IKAROS a filtré et transformé six vols pilotés pour étudier la [traînée](docs/v38/README.md) et douze autres pour comparer les [commandes radio et vitesses de rotation](docs/v39/README.md). Le graphique de la phase 2 inclut un extrait interpolé du gyroscope du vol 17p. La [phase 3](docs/v40/README.md) réutilise les 18 vols pour étudier la poussée et la réponse moteur. Son graphique contient 1,4 s d’accéléromètre filtré du vol 17p. Les enregistrements bruts ne sont pas distribués avec le jeu. Voir les articles de Michael Bosello et coll. sur [le jeu de données](https://doi.org/10.1109/LRA.2024.3371288) et [l’extension de course](https://doi.org/10.1109/LRA.2026.3653405).
- **RotorPy Authors** · [RotorPy](https://github.com/spencerfolk/rotorpy), MIT. Référence numérique hors ligne pour la traînée des rotors, le moment de lacet, la réponse moteur et la portance en translation.
- **hammerill et les contributeurs de libfpv** · [libfpv](https://github.com/hammerill/libfpv). Étude de l’effet de sol par rotor. Le [module de collision](https://github.com/hammerill/libfpv/tree/bc376906a0cb136f6ba246015f56c2f83bfaddd2/src/shared/world) sous double licence GPL-3.0-or-later ou MIT est compilé pour la comparaison séparée de la phase 1. Le [contrôle de phase 3](tools/flight20/check_drive.py) utilise une copie externe du [correctif 0011](https://github.com/hammerill/libfpv/blob/bc376906a0cb136f6ba246015f56c2f83bfaddd2/patches/simitl/0011-rotor-drag-advance-ratio-thrust.patch) pour compiler la fonction de perte de poussée dans un programme temporaire indépendant. Le jeu ne contient pas cette fonction. Aucun de ces projets externes n’est requis pour jouer.

## Paris · La Seine

| Source | Utilisation dans IKAROS | Licence |
|---|---|---|
| © IGN · [BD TOPO®](https://www.data.gouv.fr/datasets/bd-topo-r), [BD ORTHO®](https://www.data.gouv.fr/datasets/bd-ortho-r), LiDAR HD [terrain](https://www.data.gouv.fr/datasets/mnt-lidar-hd) et [hauteurs](https://www.data.gouv.fr/datasets/mnh-lidar-hd) | Terrain, emprises, hauteurs, voirie, hydrographie et vues aériennes. Les sens, largeurs et restrictions de la BD TOPO® servent à générer les [circuits routiers](tools/paris_traffic.py). Extraction du 18 décembre 2026, reprojection, simplification et découpage en secteurs. | [Licence Ouverte 2.0](https://www.etalab.gouv.fr/licence-ouverte-open-licence/) |
| © IGN · [Nuages de points LiDAR HD](https://www.data.gouv.fr/datasets/nuages-de-points-lidar-hd) | Cinq dalles de la mission 22LHDKE du 3 mars 2023, extraites le 19 décembre 2026. Contrôle des hauteurs et des projections sur les [monuments](docs/v17/README.md). Reconstruction hors ligne des toitures avec [Roofer 1.0.0](https://github.com/3DBAG/roofer/releases/tag/v1.0.0) de 3DBAG, puis [conversion et contrôle](tools/paris_lidar.py). | [Licence Ouverte 2.0](https://www.etalab.gouv.fr/licence-ouverte-open-licence/) |
| © Ville de Paris · Plan de voirie, [passages piétons](https://opendata.paris.fr/explore/dataset/plan-de-voirie-passages-pietons/) et [bordures](https://opendata.paris.fr/explore/dataset/plan-de-voirie-trottoirs/) | Extraits du 19 décembre 2026. Reprojection et simplification des tracés de Rivoli dans [le rendu de la chaussée](src/paris_render.hpp). | [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/) |
| © Immergis pour la Ville de Paris · [Panoramax IGN](https://panoramax.ign.fr/), [séquence 1](https://panoramax.ign.fr/api/collections/9fe7f3ab-14e3-4174-8731-b06e31d9577b) et [séquence 2](https://panoramax.ign.fr/api/collections/600d5cee-5328-4dd4-8838-5f27ef85aa59) | 70 panoramas du 8 mai 2025, extraits le 18 décembre 2026. Redressement, recadrage et recompression de 72 vues de façades. [Liste des clichés et projections](assets/paris/facades.json). | [Licence Ouverte 2.0](https://www.etalab.gouv.fr/licence-ouverte-open-licence/) |
| © Immergis pour la Ville de Paris · Panoramax IGN, 8 mai 2025 | Cinq clichés observés pour les [pans P01 à P07](docs/v141/references.csv) des rues Montorgueil, Montmartre et Rambuteau. Observations architecturales uniquement, sans import d’images. | [Licence Ouverte 2.0](https://alliance.numerique.gouv.fr/licence-ouverte-open-licence/) |
| © benoitdd · [Panoramax OSM France](https://explore.panoramax.fr/fr/index?focus=pic&pic=aead689e-fc46-4611-bf46-4a45069365da&seq=fb880ec0-ff78-4a8f-b000-42218c0bf7f7), 9 juin 2025 | [P08](docs/v141/references.csv) au 64 rue Rambuteau. Observation architecturale uniquement, sans import d’image. | [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/deed.fr) |
| © Ville de Paris · [Arbres](https://opendata.paris.fr/explore/assets/les-arbres/), [éclairage public](https://opendata.paris.fr/explore/assets/eclairage-public/), [terrasses et étalages](https://opendata.paris.fr/explore/assets/terrasses-autorisations/) | Extraits du 18 décembre 2026. Repérage et filtrage des arbres et lampadaires, rapprochement des terrasses et des façades. Les [guirlandes](src/paris_festival.hpp) utilisent les positions des lampadaires. | [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/) |
| © 2026 [Codriver / 9570-6198 Québec inc.](https://3d-assets.codriver.io/) | 33 modèles de monuments et de ponts en deux niveaux de détail. Reprojection, recalage, adaptation des matériaux, des volumes et des ornements, calcul d’occlusion et conversion en triangles. | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright) | Coordonnées, emprises et axes géographiques utilisés par les modèles Codriver. | [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/) |

La [reprise des toitures](docs/v63/toitures.md) exploite 115 dalles du LiDAR HD et 76 orthophotographies IGN. Les références du [faubourg Saint-Antoine, de la Nation et de la Bastille](docs/v63/paris-est.md) précisent les sources des relevés, les plantations et les photographies ayant guidé la modélisation.

La [notice de Paris](assets/paris/NOTICE.txt) détaille les monuments et les références des reconstructions. Les ensembles de la Concorde et de Bastille incluent aussi les fontaines de la Concorde et la colonne de Juillet. Les [modèles de la révision utilisée](https://github.com/codriver-io/codriver-3d-assets/tree/e9619339dd3d74d81cb87302e4692082e0c3dbff/public/models) sont identifiés par leurs [empreintes SHA-256](tools/paris.sha256). Comme le précise [Codriver](https://3d-assets.codriver.io/licenses), la licence des modèles couvre les contributions de leurs auteurs. Les éventuels droits sur les œuvres architecturales représentées et les marques restent distincts.

Les [reprises locales après la RC 0.22](docs/v63/reperes.md) s’appuient sur les empreintes des bâtiments de la BD TOPO® et les nuages de points LiDAR HD de l’IGN, sous Licence Ouverte 2.0. Les photos ont guidé le dessin des façades et des sculptures. Les modèles et les ornements sont propres au jeu.

## Perth · Elizabeth Quay

La scène géographique provient de [Perth Synthetic Reality v1.0.0](https://github.com/elcronos/perth-synthetic-reality/releases/tag/v1.0.0), par **elcronos** et les contributeurs du projet. Merci à **agileandy** pour la [contribution au mode conduite et à mapz](https://github.com/elcronos/perth-synthetic-reality/pull/1). IKAROS extrait les couches géographiques, découpe le maillage, rééchantillonne le sol et le ciel, simplifie la végétation et déduit des voies de circulation à partir des véhicules placés dans la scène.

- Les données cartographiques © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright) et la base géographique adaptée sont sous [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/).
- Les [bordures de voirie](https://www.arcgis.com/home/item.html?id=a5412ab1df0045df87b748f644831ed2) © City of Perth, adaptées pour estimer les largeurs de chaussée, sont sous [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- Les données [Microsoft Global ML Building Footprints](https://github.com/microsoft/GlobalMLBuildingFootprints) complètent les contours et hauteurs des bâtiments. Conserver le [texte de la CDLA Permissive 2.0](assets/perth/CDLA-Permissive-2.0.txt) avec ces données.
- Le relief modifié provient de [Copernicus WorldDEM-30](https://dataspace.copernicus.eu/explore-data/data-collections/copernicus-contributing-missions/collections-description/COP-DEM). La [notice de Perth](assets/perth/NOTICE.txt) reproduit la mention complète de DLR, Airbus Defence and Space, l’Union européenne et l’ESA.
  Les organismes chargés du programme Copernicus par la loi ou par délégation déclinent toute responsabilité quant à l’utilisation du Copernicus WorldDEM-30. Toute redistribution de ce relief doit respecter et transmettre les obligations de l’[article 6 de la licence Copernicus WorldDEM-30](https://documentation.dataspace.copernicus.eu/APIs/SentinelHub/Data/DEM/resources/license/License-COPDEM-30.pdf).

Le [manifeste d’origine](assets/perth/CREDITS.md) décrit aussi des éléments du projet amont absents du simulateur. Les [empreintes des entrées](tools/perth.sha256) recensent la sélection effectuée par IKAROS. La [licence MIT du projet amont](assets/perth/LICENSE-perth.txt) concerne son logiciel. La scène conserve les conditions des sources ci-dessus.

## Bases géographiques adaptées

Les bases adaptées sont mises à disposition sous [Open Database License 1.0](https://opendatacommons.org/licenses/odbl/1-0/). Les fichiers suivants permettent de les lire dans le moteur. Les outils de préparation documentent leurs transformations.

| Carte | Fichiers de la base adaptée | Préparation |
|---|---|---|
| [Paris](assets/paris/) | `seine.ikp`, `monuments.ikm`, `monuments.json`, `metro.iks`, `metro.iks.1`, `metro.iks.2`, `metro.iks.3`, `faubourg.iks`, `faubourg.ikt`, `faubourg.ikh`, `bastille.ikh`, `nation.ikh`, `ponts.ikh`, `champs.ikh`, `guichets.ikh`, `lamps.ikl`, `essences.ike`, `hiver.ikx`, `streets.iks`, `traffic.ikt`, `junctions.ikj`, `queues.ikq`, `corridor.ikc` | [Sources](tools/paris_fetch.py) · [Conversion](tools/paris_pack.py) · [Modèles](tools/paris_models.py) · [Façades](tools/paris_fronts.py) · [Carrefours](tools/traffic_controls.py) · [Circulation](docs/v66/sumo.md) |
| [Perth](assets/perth/) | `quay.ikp`, `bridge.ikv`, `metro.iks`, `groves.ikg`, `central.ikt`, `streets.iks`, `traffic.ikt`, `walks.ikt`, `junctions.ikj`, `queues.ikq`, `corridor.ikc` | [Sources](tools/perth_fetch.py) · [Conversion](tools/perth_pack.py) · [Secteurs](tools/perth_metro.py) · [Voirie](tools/perth_streets.py) · [Trajets simulés](tools/perth_traffic.py) · [Carrefours](tools/traffic_controls.py) · [Circulation](docs/v66/sumo.md) |

Pour partager une capture ou un film de ces villes, joindre les crédits de la carte concernée et un lien vers cette page et les données adaptées. Les [recommandations de la fondation OpenStreetMap](https://osmfoundation.org/wiki/Licence/Attribution_Guidelines) couvrent les jeux, les simulations et les vidéos.

## Drone, images et son

- Le drone IK04 a été modélisé pour IKAROS avec [Blender](https://www.blender.org/). Voir la [scène source](assets/IK04.blend), le [maillage](assets/IK04.mesh) et le [script de construction](tools/airframe.py).
- Le ciel urbain reprend [Industrial Sunset (Pure Sky)](https://polyhaven.com/a/industrial_sunset_puresky) de **Sergej Majboroda et Jarod Guest**, Poly Haven, [CC0](https://polyhaven.com/license), rééchantillonné pour le moteur.
- Les [sources de Rivoli](tools/materials/rivoli) proviennent de Poly Haven sous [CC0](https://polyhaven.com/license). [Concrete Floor](https://polyhaven.com/a/concrete_floor) d’**eye-candy.xyz** fournit le grain du dallage, [Oak Veneer 01](https://polyhaven.com/a/oak_veneer_01) de **Jenelle van Heerden** le fil du bois et [Sandstone Blocks 05](https://polyhaven.com/a/sandstone_blocks_05) de **Rob Tuytel** les aspérités de la pierre. IKAROS adapte les couleurs, les normales et la rugosité à la galerie. Ce sont des matériaux de référence génériques.
- Les planches de textures [sols](assets/perth/materials/ground.png) et [structures](assets/perth/materials/structures.png) ont été créées pour IKAROS avec la génération d’images d’OpenAI. Les shaders ajoutent du relief et des détails de surface.
- Le relief du Val d’Or et les [bruitages du simulateur](src/sound.hpp) sont procéduraux. Le moteur synthétise notamment les rotors, le vent, les chocs et l’eau.

## Musique et bruitages du jeu

Les huit pistes de vol adaptent des œuvres du domaine public. Le [générateur](tools/flight_scores.py) extrait les notes des fichiers MIDI que **The Mutopia Project** indique comme appartenant au domaine public. Les liens ci-dessous renvoient à chaque notice. Le [lecteur](src/flight_music.hpp) interprète les partitions avec des timbres électroniques et souligne certains accents par des percussions synthétisées. Aucun enregistrement ni échantillon sonore tiers n’est intégré.

| Compositeur et œuvre | Édition de référence | Contributeur Mutopia |
|---|---|---|
| Claude Debussy, [*Clair de lune*, Suite bergamasque, L. 75, III](https://www.mutopiaproject.org/cgibin/piece-info.cgi?id=1778) | E. Fromont, 1905 | Keith OHara |
| Felix Mendelssohn, [*Chant de gondolier vénitien*, op. 30, n° 6](https://www.mutopiaproject.org/cgibin/piece-info.cgi?id=1741) | Breitkopf & Härtel, 1874–1877 | Ryan Prince |
| Frédéric Chopin, [*Prélude en mi mineur*, op. 28, n° 4](https://www.mutopiaproject.org/cgibin/piece-info.cgi?id=468) | Peters, 1879 | Magnus Lewis-Smith |
| Johannes Brahms, [*Intermezzo en la majeur*, op. 118, n° 2](https://www.mutopiaproject.org/cgibin/piece-info.cgi?id=535) | N. Simrock, [première édition de 1893](https://imslp.org/wiki/6_Klavierst%C3%BCcke,_Op.118_(Brahms,_Johannes)#IMSLP23162) | Aron Fay |
| Antonio Vivaldi, [*L’estro armonico*, op. 3, concerto n° 6 en la mineur, RV 356, I. Allegro](https://www.mutopiaproject.org/cgibin/piece-info.cgi?id=2048) | Estienne Roger et Michel-Charles Le Cène, 1725–1743 | Felix Janda |
| Ludwig van Beethoven, [*Sonate pour piano n° 1*, op. 2, n° 1, IV. Prestissimo](https://www.mutopiaproject.org/cgibin/piece-info.cgi?id=1277) | Breitkopf & Härtel, 1862–1865 | Stelios Samelis |
| Frédéric Chopin, [*Étude en do mineur*, op. 10, n° 12](https://www.mutopiaproject.org/cgibin/piece-info.cgi?id=743) | Peters, éd. Herrmann Scholtz, réf. « 1900b » chez Mutopia | Roland Goretzki |
| Jean-Sébastien Bach, [*Le Clavier bien tempéré*, livre I, prélude en do mineur, BWV 847/1](https://www.mutopiaproject.org/cgibin/piece-info.cgi?id=550) | Breitkopf & Härtel, 1866 | Davide Castellone |

Le moteur produit aussi les [effets de vol](src/flight_foley.hpp) et les [ambiances des cartes](src/soundscape.hpp) par synthèse.

**Archives audio.** Les [premiers extraits du jeu](docs/v29/README.md) conservent l’ancienne adaptation au piano électrique du *Prélude en do majeur* de Bach, BWV 846/1, mesures 1 à 19. Ce morceau ne fait plus partie de la sélection en vol. Sources du domaine public · [manuscrit autographe de 1722, P 415](https://commons.wikimedia.org/wiki/File:Bach-wtc1-prelude1-ms.jpg) et [édition Franz Kroll, Bach-Gesellschaft, volume XIV](https://imslp.org/wiki/Prelude_and_Fugue_in_C_major,_BWV_846_(Bach,_Johann_Sebastian)#IMSLP2206), Breitkopf & Härtel, Leipzig, 1866, planche B.W. XIV, IMSLP 02206.

## Paris · Centre historique en 0.31

Merci aux équipes de l’IGN pour le LiDAR HD et les orthophotographies, à la Ville de Paris pour ses données ouvertes, aux contributeurs d’OpenStreetMap pour les emprises et les voies, ainsi qu’aux photographes de Panoramax et de Wikimedia Commons. Les relevés aident à placer les toits, les cours et les seuils. Les photographies, plans et vues de rue guident le dessin des détails, y compris les parties masquées depuis le ciel.

Les fiches des [Halles et de Châtelet](docs/v79/README.md), du [Marais](docs/v80/README.md) et de la [rive droite](docs/v81/README.md) précisent les sources, les auteurs disponibles et les limites de chaque restitution. Les licences des données sont rappelées dans la [notice de Paris](assets/paris/NOTICE.txt). Les images de la [galerie 0.31](docs/media/paris-031/README.md) sont des captures du jeu. Les photos de référence des nouveaux décors restent chez leurs auteurs.

## Paris · Horizon et terrasses

Le [catalogue des 200 lieux](tools/paris-200.csv) combine les contrôles de la carte et une sélection géolocalisée issue d’un extrait Geofabrik du 23 décembre 2026, © [les contributeurs d’OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Les détails de la [place du Tertre](docs/v63/reperes.md) utilisent les vues déjà référencées. Les [volumes lointains](docs/v70/README.md) et le terrain utilisent les relevés IGN de la [série des toitures](docs/v63/toitures.md), sous Licence Ouverte 2.0.

Les [sept silhouettes et les portails](docs/v73/sommets.md) de la phase 10 reprennent six dalles du même relevé LiDAR HD de l’IGN. Les [aménagements de la butte Montmartre](docs/v73/butte.md) utilisent également la dalle 0651_6866 et les emprises OpenStreetMap de l’extrait parisien. Les façades et sculptures sont des interprétations géométriques propres à IKAROS. Les photographies utilisées pour les proportions ne sont pas redistribuées. Les [51 aperçus du lanceur](docs/v73/README.md) sont des vues du simulateur. Les crédits de chaque carte s’appliquent à ses séquences.

## Paris · De Saint-Eustache aux passages couverts

[Véro-Dodat, Prado, Jacobins, Palais-Royal, Halles, Ménars et gares](docs/v93/README.md). Tracés, noms et emprises © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Altitudes, végétation et profils de couverture du [LiDAR HD IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0. Les fiches locales distinguent les mesures des interprétations et indiquent les photographies consultées. Ces photos ne sont pas redistribuées.
[Quais du Louvre, Canopée, Innocents et 10ᵉ](docs/v94/README.md). Tracés et mobilier © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Relief et végétation du [LiDAR HD IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0. Éclairage et cheminements interprétés.

[Halles, Tuileries, passages du Sentier et porches du 10ᵉ](docs/v92/README.md). La géométrie des quatre calques et la carte des interventions s’appuient sur les données © [les contributeurs d’OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, et le [LiDAR HD IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0. Les fiches de quartier détaillent les références visuelles, les altitudes mesurées et les parties interprétées. Les vues avant et après proviennent du jeu.

[Passage du Caire, port du Louvre, Canopée et place Raoul-Follereau](docs/v91/README.md) utilisent les tracés et emprises © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, et les altitudes du [LiDAR HD IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0. Les fiches de quartier indiquent les références photographiques et les parties interprétées, notamment les vitrines de confection et les reliefs d’Hathor. Aucune photographie de référence n’est incorporée à ces calques.

[Tuileries, Panoramas, Marais et rues du 10ᵉ](docs/v90/README.md) utilisent les voies, emprises et repères commerciaux © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, et les altitudes du [LiDAR HD IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0. Les photos de référence restent chez leurs auteurs. Les fiches décrivent les éléments restitués par interprétation.

[Palais-Royal, Sainte-Foy, Vendôme, Brady et rue d’Alsace](docs/v89/README.md) utilisent les axes, emprises et commerces © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, et les altitudes du [LiDAR HD IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0. Les fiches de quartier détaillent les photographies de référence, les calques et les interprétations. Aucune photographie de ces relevés n’est intégrée aux textures.

Les [galeries Vivienne et Colbert](docs/v88/README.md) utilisent les cheminements et les points d’intérêt © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, et le LiDAR HD IGN 0651_6864, Licence Ouverte 2.0. Les mosaïques, les verrières et l’évocation d’Eurydice sont des créations pour le simulateur. Les photographies de référence ne sont pas redistribuées.

Les [passages des Panoramas, Jouffroy et Verdeau](docs/v86/README.md) utilisent les tracés et points de commerce © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, et les retours du LiDAR HD IGN 0651_6864 sous Licence Ouverte 2.0. Les [boutiques](docs/v86/boutiques.md) et [verrières](docs/v86/verrieres.md) sont des modélisations originales. Les photos de référence ne sont pas redistribuées.

Les [galeries et les seuils des Halles](docs/v85/README.md) utilisent les dalles LiDAR HD IGN 0651_6863 et 0652_6863 et les orthophotographies IGN sous Licence Ouverte 2.0. Axes, commerces et emprises © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Les références photographiques et les choix d’interprétation sont documentés pour [les vitrines](docs/v85/boutiques.md), [le début de la rue Montmartre](docs/v85/montmartre.md), [Turbigo](docs/v85/turbigo.md) et [la porte du Louvre](docs/v85/bourse.md). Aucune de ces photos n’est embarquée.

## The First Flight · Cinématique de lancement 0.50

Le [film d’ouverture](docs/v116/CREDITS.md) est une création précalculée réalisée pour le projet avec ChatGPT. Le lecteur utilise le mix stéréo fourni avec le film ou les ambiances du simulateur quand la musique est coupée.

## Paris, entre ciel et verre · Film 0.40.0

Le [film de présentation](https://github.com/Nide96/IKAROS/releases/download/v0.40.0/IKAROS-Paris-Entre-ciel-et-verre.mp4) et son aperçu animé montrent des vols programmés dans IKAROS, rendus sous Vulkan sur une Radeon 780M. Le montage reprend les trois instrumentaux de *Paris à trois vitesses* et les sons de vol du simulateur. Les images utilisent les données de la carte de Paris, notamment celles de l’IGN, de la Ville de Paris et des contributeurs d’OpenStreetMap (ODbL), ainsi que les modèles et textures crédités sur cette page.

## Paris à trois vitesses · Film 0.30.0

Le [film et les captures](docs/media/paris-030/README.md) sont des vues du simulateur. Les trajectoires programmées passent par la physique de vol d’IKAROS. Les bruits de vol sont issus du jeu. Les trois morceaux instrumentaux ont été créés pour ce montage avec Sound d’OpenAI. Les crédits de la carte de Paris, des textures et des modèles s’appliquent aux images.

Les [toitures](docs/v63/toitures.md), le [faubourg Saint-Antoine](docs/v63/paris-est.md), les [ponts à Paris et Perth](docs/v76/README.md), les [Champs-Élysées](docs/v77/README.md) et les [guichets du Louvre](docs/v78/README.md) ont chacun une notice de reconstruction. Le relief et les hauteurs de Paris s’appuient sur le LiDAR HD de l’IGN. La BD ORTHO® guide notamment la couleur des toits. Les passages et la voirie s’appuient aussi sur les données des contributeurs d’OpenStreetMap et de la Ville de Paris. Les photos d’architecture utilisées comme références pour ces chantiers ne sont pas incluses dans le film.

## Paris → Perth · FPV Freestyle

**[Vol et galerie de la 0.20](docs/media/freestyle-020/README.md) · 2 min 38 s.** IKAROS simule la trajectoire, les moteurs et le vent. La séquence passe d’une carte à l’autre dans le ciel. Les images du film, de l’aperçu animé et des 16 captures reprennent les données de Paris et de Perth détaillées ci-dessus. Joindre les [crédits du film](docs/media/freestyle-020/CREDITS.txt) au partage.

## Paris à fleur de pierre · Film 0.21

Le [film et les captures](docs/media/paris-021/README.md) sont issus du moteur d’IKAROS. La bande originale *Parvis* a été composée et synthétisée pour ce montage, sans échantillons musicaux externes. Les plans sont programmés. Les images du film dérivent des données de Paris créditées ci-dessus.

Les [onze photographies](tools/paris_arc_sources.json) de Gary Todd, Cactus0625, Pinacotecus, Vassil, John Martinez Pavliga et Julian Lupyan ont servi au recalage, au relief et aux textures des deux grandes façades. La [vue de John Martinez Pavliga](https://commons.wikimedia.org/wiki/File:Arc_de_Triomphe%2C_Paris_7_August_2022_001.jpg) est sous [CC BY 2.0](https://creativecommons.org/licenses/by/2.0/). La [notice de Paris](assets/paris/NOTICE.txt) donne les sources et les transformations. Voir aussi la [méthode de reconstruction](docs/v54/README.md).

## Musique du film des trois cartes

**[Du Val d’Or à la tour Eiffel](docs/media/flight-019/README.md) · 2 min 58.** Le montage de la version 0.19.0-rc.1 associe une composition électronique originale et les moteurs synthétisés par IKAROS. Les [crédits du film et des 25 captures](docs/media/flight-019/CREDITS.txt) accompagnent la galerie.

### Visite originale de deux minutes

**Edvard Grieg, *Dans l’antre du roi de la montagne*, Peer Gynt, suite n° 1, op. 46, IV.** La [partition pour piano](https://imslp.org/wiki/Peer_Gynt_Suite_No.1,_Op.46_(Grieg,_Edvard)#IMSLP66080) de Grieg est celle de l’édition Peters de Leipzig, cotage 9563, vers 1910, pages 16 à 20, IMSLP 66080, domaine public.

Le [script de rendu](tools/grieg.py) adapte les 88 mesures aux deux minutes du film. Il réduit certaines voix intérieures, répartit les parties entre instruments synthétisés et cale le tempo sur les vols. Il ne contient aucun enregistrement tiers. Le jeu reste indépendant de cet export.

## Logiciels utilisés

La [variante expérimentale](docs/v23/README.md) utilise l’API graphique de [SDL 3](https://www.libsdl.org/) avec [Vulkan](https://www.vulkan.org/). Les shaders du projet sont compilés avec `glslc` de [Shaderc](https://github.com/google/shaderc) et vérifiés avec `spirv-val` de [SPIRV-Tools](https://github.com/KhronosGroup/SPIRV-Tools) si disponible. Les mesures sur la Radeon 780M utilisent le pilote RADV de [Mesa](https://www.mesa3d.org/). Les cartes et les ressources visuelles conservent les crédits ci-dessus.

La [compilation](CMakeLists.txt) utilise [SDL 3](https://www.libsdl.org/), [GLM](https://github.com/g-truc/glm), [libepoxy](https://github.com/anholt/libepoxy), OpenGL, EGL, [FreeType](https://freetype.org/), [libpng](https://www.libpng.org/pub/png/libpng.html), [libjpeg-turbo](https://libjpeg-turbo.org/), [zlib](https://zlib.net/), [libcurl](https://curl.se/libcurl/) et [json-c](https://github.com/json-c/json-c). Le dépôt inclut [Open Sans](fonts/OpenSans-OFL.txt) par The Open Sans Project Authors et [Fira Code](fonts/FiraCode-OFL.txt) par The Fira Code Project Authors, sous SIL Open Font License 1.1. Les paquets Linux incluent SDL3, libepoxy, FreeType, libpng, libjpeg-turbo, zlib, json-c, Brotli et une version statique de libcurl limitée à HTTP. Leurs notices et celle de GLM se trouvent dans `share/ikaros/licenses/`. Le système ou la plateforme Flatpak fournit le pilote graphique, EGL et les bibliothèques système. Les noms Xbox, PlayStation et DualSense identifient les manettes concernées. Ils n’impliquent aucune affiliation avec Microsoft ou Sony.

Les outils de préparation utilisent notamment Python, NumPy, SciPy, Pillow, Requests, Shapely, Rasterio, affine, pyproj et mapbox-earcut. [meshoptimizer v0.22](https://github.com/zeux/meshoptimizer/tree/v0.22), par Arseny Kapoulkine, sous MIT, sert à décoder les modèles lors de la préparation de Paris. [FFmpeg](https://ffmpeg.org/) assure l’encodage vidéo. Ces outils s’installent séparément.

## Paris sur rails · 0.73

Les tracés de Paris-Lyon s’appuient notamment sur les voies [5](https://www.openstreetmap.org/way/115915736), [7](https://www.openstreetmap.org/way/46931361), [9](https://www.openstreetmap.org/way/115880286) et [11](https://www.openstreetmap.org/way/115879152) du relevé local © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Les quais et voies ont été adaptés à la géométrie du simulateur. Les circulations sont fictives. Les modèles et parcours sont décrits dans [le guide](docs/rail73/README.md). Les références des façades du 11ᵉ sont détaillées dans [la notice du quartier](tools/paris_onze_axes/README.md).
