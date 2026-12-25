# Paris en vol · Les toitures de la carte

Cette reprise concerne la géométrie locale après la RC 0.22. Elle inclut [l’extension Bastille–Nation](paris-est.md). Le jeu lit directement les bâtiments, les matériaux et les surfaces de collision. Il n’a besoin ni des nuages de points ni du logiciel de reconstruction au lancement.

## Ce qui a changé

Sur **100 577 emprises génériques** examinées, **91 124** ont une nouvelle couverture. Il s’agit d’emprises de bâtiments ou de parties de bâtiments. Les monuments modélisés séparément, les fronts spécifiques et les 4 081 emprises du relevé historique de Rivoli ne sont pas comptés une seconde fois.

| Centre de l’emprise | Couvertures reprises | Dont plats devenus pentus | Géométrie appariée conservée |
|---|---:|---:|---:|
| Disque de vol historique | 58 934 | 5 401 | 5 692 |
| Prolongement jouable à l’est | 2 799 | 342 | 245 |
| Décor au-delà de la limite de vol | 29 391 | 7 059 | 2 931 |
| Ensemble | 91 124 | 12 802 | 8 868 |

Le classement suit le centre de chaque polygone. Une toiture peut chevaucher la limite. À cette ventilation s’ajoutent **585** formes protégées ou sans correspondance géométrique sûre. Les 91 124 interventions comprennent des changements de hauteur, de ligne de faîtage et de terrasses. Elles couvrent 77 074 emprises dans les fichiers de la carte d’origine, 7 135 dans le prolongement urbain et 6 915 dans le fond de décor oriental. Ce second découpage suit les fichiers et dépasse la frontière jouable.

- 23 795 couvertures reprises avaient la même hauteur de corniche et de faîtage. Pour 12 802 d’entre elles, au moins 10 % de la surface projetée est maintenant inclinée de plus de 11° environ.
- 29 382 emprises passent de moins de 25 cm de relief à 75 cm ou plus, entre les centiles 10 et 90. Ce décompte inclut aussi les anciens plateaux à petite bordure. Il recoupe le précédent.
- 7 704 couvertures recalées gardent un relief inférieur à 25 cm pour moins de 50 cm observés. Les toits-terrasses ont leur place dans le paysage.
- 52 146 cheminées ont été recalées sur les versants. La position des fenêtres et les petites émergences restent interprétées.
- 5 875 toits déjà plats sont restés intacts, dont 3 683 centrés dans la zone de vol. Certains étaient corrects, d’autres manquaient de mesures exploitables. Un toit plat restant ne signale donc pas forcément une erreur.

Consulter le [bilan détaillé](toitures.json), les [39 secteurs métriques](toitures.csv) et les [motifs de conservation](perimetre.json). Chaque secteur regroupe les polygones par cellule Lambert-93 de 2 km. Ces cellules ne correspondent pas aux arrondissements.

## Du relevé au jeu

1. L’emprise est récupérée dans la [BD TOPO® de l’IGN](https://www.data.gouv.fr/datasets/bd-topo-r). Les arêtes orientées, la corniche, les ouvertures de cour et les blocs en place doivent correspondre. Les façades spéciales et les galeries déjà découpées sont réservées.
2. Les **115 dalles** [LiDAR HD de l’IGN](https://www.data.gouv.fr/datasets/nuages-de-points-lidar-hd) du lot KE du 6 juin 2025 sont vérifiées par leur empreinte et leurs coordonnées. Les données restent en Lambert-93 / IGN69. Les classes sol et bâtiment sont conservées. Les points « bâtiment » peuvent inclure des façades, d’où les contrôles à l’intérieur des contours. Voir la [description du produit IGN](https://geoservices.ign.fr/sites/default/files/2023-10/DC_LiDAR_HD_1-0_PTS.pdf#page=10).
3. [Roofer 1.0.0](https://github.com/3DBAG/roofer/releases/tag/v1.0.0) a fourni 87 676 reconstructions LoD 2.2 retenues, dont 2 295 réexaminées et 2 512 avec correction locale d’extrêmes. Sur 3 448 autres emprises, les mesures soutiennent un modèle plus simple, avec 1 407 terrasses, 1 302 faîtages, 617 monopentes et 122 noues.
4. Chaque candidat est comparé aux hauteurs du modèle précédent sur une grille de 1 m puis contrôlé avec les triangles en précision de jeu. Le second contrôle choisit un retour réel de hauteur médiane par case, à partir de 48 cm de côté. Il exclut les groupes trop dispersés. La couverture, l’aire, la distance au sol, les valeurs aberrantes et le relief mesuré sont vérifiés. Un volume dégradant l’écart moyen est rejeté.
5. Les 76 orthophotographies IGN à 50 cm orientent la couleur lorsqu’il existe assez de pixels exploitables. Les végétaux, les ombres fortes et les reflets saturés sont filtrés. Les joints de zinc suivent la pente. Chaque rangée de fenêtres doit tenir sur le pan complet. Les parties basses des souches sont prolongées sous la surface et les retours des pignons ferment les différences de niveau. Les ornements ne constituent pas un relevé individuel.
6. La reconstruction remplace la géométrie antérieure dans 28 201 blocs de la carte principale et 1 191 blocs déjà modifiés par des secteurs spécialisés. Les 858 bâtiments et 333 blocs de détails de `toits.ikh` exigent la correspondance exacte des identifiants, tailles et portées antérieurs. Les 52 364 numéros de blocs restent stables. La lumière indirecte précalculée a été reconstruite.

Les **44 893 193 sondages** retenus sur les emprises modifiées donnent un écart absolu vertical moyen de **3,07 m avant et 0,15 m après**. Les écarts supérieurs à 3 m passent de 16 173 098 à 229 743. Ce résultat mesure l’ajustement aux mêmes données que celles employées pour modéliser et sélectionner les toits. Il ne démontre ni une précision indépendante de 15 cm sur Paris ni une exactitude centimétrique des petits reliefs.

## Contrôles de rendu

Les 91 paires de captures partagent des cadrages, réglages, heures et lumières identiques. Les clichés sont des vues de contrôle fixes à pleine définition. Les passages ci-dessous constituent des mesures distinctes sur la Radeon 780M du ThinkPad, sous Wayland et RADV, avec Vulkan, profil Moyen dynamique, MSAA 4×, TAA et limite à 60 images/s. Le protocole chronomètre les intervalles de présentation côté application, limiteur compris. Il y a eu un passage de 30 secondes par axe.

| Trajet | Images | Moyenne | 1 % bas | 99ᵉ centile | Maximum |
|---|---:|---:|---:|---:|---:|
| Rivoli | 1 797 | 59,90 i/s | 57,70 i/s | 16,95 ms | 19,67 ms |
| Seine | 1 796 | 59,83 i/s | 54,16 i/s | 17,79 ms | 20,27 ms |

La scène et les reflets sont restés à 1 920 × 1 200. Un ajustement de qualité a été enregistré sur la Seine. L’essai initial OpenGL à 1 920 × 1 080 est exclu. La visite FPV des 63 lieux et de Nation a franchi ses 64 étapes sur écran en 50 848 images, sans chronométrage. Ces essais ne mesurent pas la fluidité de chaque quartier ni le profil maximal.

## Reproduire les fichiers

Voir [les outils de préparation](../../tools/paris_toits/README.md). Les fiches de contrôle et les empreintes des modèles sont versionnables. Les relevés bruts, les caches et les galeries complètes restent locaux.
