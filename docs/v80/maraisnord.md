# Du marché des Enfants-Rouges aux jardins de Carnavalet

Le [parcours de quatre minutes](README.md) longe le 39 rue de Bretagne et aborde l’hôtel Salé depuis son jardin avant de redescendre dans sa cour. À Carnavalet, il entre sous le portail de la rue de Sévigné, passe à côté du bronze de Louis XIV puis remonte au-dessus du corps de logis pour plonger vers les parterres. En vol libre, on peut traverser les galeries dans les deux sens et aller voir la fontaine du jardin nord.

## Du relevé à la géométrie

La [dalle LiDAR HD de l’IGN](https://geoservices.ign.fr/lidarhd) `LHD_FXX_0653_6863_PTS_LAMB93_IGN69.copc.laz` est diffusée sous [Licence Ouverte 2.0](https://www.etalab.gouv.fr/licence-ouverte-open-licence/). Le [script de relevé](../../tools/paris_maraisnord_survey.py) oriente 27 fenêtres selon les axes des trois sites. Les valeurs sont exprimées en mètres dans le repère du jeu. On soustrait 647 900 à l’est Lambert-93, on retranche le nord à 6 862 100 pour obtenir Z, et on enlève 26,90 à l’altitude IGN69 pour obtenir Y.

Les [mesures conservées](../../tools/paris_maraisnord.json) donnent 26 267 observations cumulées dans ces fenêtres. Le sol utilise la médiane des retours classés 2. Pour le bâti, les fenêtres de classe 6 isolent les pans de toit et les faîtages, avec le centile indiqué dans le script. Les observations ne couvrent pas les retours verticaux de toutes les corniches ni les décors sculptés. La précision numérique des cotes ne mesure donc pas la fidélité de la scène complète.

| Secteur | Fenêtres | Observations | Quelques cotes Y retenues |
| --- | ---: | ---: | --- |
| Hôtel Salé | 10 | 10 568 | Entrée 8,94 · cour 9,77 · jardin 9,48 · galerie 15,78 · faîtage 33,24 |
| Musée Carnavalet | 13 | 13 692 | Entrée 7,55 · jardins 8,07 et 8,22 · galerie 17,59 · comble arrière 26,26 |
| Rue de Bretagne | 4 | 2 007 | Seuil 9,06 · pavés 9,11 · égout du toit 15,67 |

Les emprises et les positions des deux grandes sculptures de Carnavalet proviennent des données © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), sous ODbL. [Louis XIV](https://www.openstreetmap.org/node/2358798690) et la [Victoire](https://www.openstreetmap.org/node/10314657321) ont chacun leur socle. Les personnages sont des interprétations géométriques. La porte cochère et les portiques comportent des ouvertures dans le volume qui sert aussi aux collisions.

## Références visuelles

- **Hôtel Salé.** La [vue de la cour publiée par la Ville](https://www.paris.fr/evenements/visite-guidee-de-l-hotel-sale-pour-les-journees-europeennes-du-patrimoine-123099) et les [photographies du musée Picasso](https://www.museepicassoparis.fr/fr/hotel-sale/) ont servi au dessin du fronton, des baies, des œils-de-bœuf et des ailes. Pour la façade arrière, le repère est la photographie de l’existant dans [ArchiCréé du 16 juin 2026](https://archicree.com/2026/06/16/picasso-2030-concours-architectural-un-musee-revele-un-jardin-retrouve/), par Voyez-Vous, Vinciane Lebrun. Les projets futurs ne sont pas intégrés. [Panoramax, pyrog, 26 avril 2025](https://panoramax.openstreetmap.fr/api/pictures/f6e1ef6c-81f1-4bcc-81d6-4991ebdad021/sd.jpg) sert de repère côté rue.
- **Carnavalet.** Le [plan-guide 2026 du musée](https://www.carnavalet.paris.fr/sites/default/files/2026-08/plan_guide_carnavalet_2026_vweb_1.pdf) situe les cours et les galeries. Les [photographies de visite de 2026](https://www.lescarnetsdigor.fr/post/exposition-madame-de-sevigne-musee-carnavalet-paris-2026), la [vue du portail de la rue de Sévigné](https://www.imagesdubeaudumonde.com/article-la-pauvrete-s-expose-au-coeur-de-paris-99334067.html) et la [photographie des jardins du musée](https://www.carnavalet.paris.fr/le-musee/une-fontaine-wallace-dans-les-jardins) guident les proportions et les motifs. Les quatre parterres ont des broderies de buis et des touches de couleur. Leur dessin, leur floraison et les sculptures des niches restent stylisés.
- **Fontaine Wallace.** La fiche 450081001 du [jeu de données des fontaines à boire de la Ville](https://opendata.paris.fr/explore/dataset/fontaines-a-boire/) place le modèle à cariatides à 2,362243904° E et 48,857551113° N. On retrouve X 5 306,81 et Z −35,02 dans IKAROS. Les 77 retours du sol donnent une assise à Y 7,98. Les portées du LiDAR ne permettent pas de reconstituer les quatre figurines. La forme reprend la photographie du musée et le gabarit de 2,70 m du [dossier Eau de Paris, page 8](https://www.eaudeparis.fr/sites/default/files/2022-08/DP_ExpoWallace_01.pdf#page=8). Le filet d’eau est fixe.
- **Marché des Enfants-Rouges.** Le [panorama IGN de la rue de Bretagne du 29 juillet 2025](https://panoramax.ign.fr/api/pictures/9888b61e-d396-4f8d-80dc-12acbdf7a91d/sd.jpg) et la [vue antérieure du portail](https://www.maraisvisites.com/marche-des-enfants-rouges.htm) précisent la grille et les alignements. Au 25 décembre 2026, la [Ville de Paris](https://www.paris.fr/lieux/marche-couvert-des-enfants-rouges-5461) signale une fermeture du marché couvert après l’incendie d’octobre ainsi que le déplacement de quatre commerces devant l’entrée. Les étals évoquent les deux primeurs, la fleuriste et la fromagère. Leur mobilier est interprété. La halle au-delà de la grille reste le volume antérieur de la carte. Sa toiture ne décrit pas l’état du sinistre.

Les photographies restent chez leurs auteurs. Elles servent à interpréter les formes et les matériaux. Les [façades et jardins](../../tools/paris_marais_hotels.py) et les [étals](../../tools/paris_marais_marche.py) sont construits dans le moteur, sans texture découpée dans les photos ni photogrammétrie des statues.

## Intégration et vérification

Le [générateur](../../tools/paris_maraisnord.py) retire 1 674 triangles de bâti générique dans 12 blocs et recoupe quatre dalles de sol, après les calques du sud et des rues. Il exige que les trois sommets de chaque face à retirer soient dans l’emprise choisie. Le bloc 48309 contient deux candélabres de voirie dont les 96 triangles sont conservés. Le nu arrière de Carnavalet a été décalé de 40 cm pour laisser passer leurs lanternes.

Le calque `maraisnord.ikh` se pose après les 52 735 blocs précédents. Ses 45 enregistrements comprennent 29 nouveaux blocs. Sur les 65 230 triangles d’architecture et de détail produits pour les trois sites, 3 994 relèvent des volumes de collision. Les ornements les plus fins sont limités à 58 ou 132 m. Les côtés des haies utilisent le matériau de buis taillé, qui projette la texture sur les faces verticales.

Les commandes ci-dessous écrivent les copies sous `.work`. Le Python de génération utilise NumPy, Shapely 2.1 ou ultérieur et, pour mesurer la dalle, laspy et lazrs. Renseigner `LIDAR` avec le dossier des dalles. Pour reconstruire depuis les mesures archivées, commencer à la commande de génération du calque et omettre `--survey` et son argument.

```sh
mkdir -p .work/controle-marais
python3 tools/paris_maraisnord_survey.py "$LIDAR" --out .work/controle-marais/nord.json
cmp tools/paris_maraisnord.json .work/controle-marais/nord.json
python3 tools/paris_maraisnord.py --survey .work/controle-marais/nord.json --out .work/controle-marais/nord.ikh
cmp assets/paris/maraisnord.ikh .work/controle-marais/nord.ikh
cmake --build build --parallel 4 --target maraisnord_test paris_assets_test
ctest --test-dir build -R '^(maraisnord|paris_assets)$' --output-on-failure
```

Le [contrôle CPU](../../tests/maraisnord.cpp) vérifie notamment les deux sens de passage, les murs, les linteaux, le socle de la statue, la fontaine, les côtés des haies et la fermeture du marché. Empreinte SHA-256 du calque de 1 406 102 octets sur cette version, `f1e7c87552045b711b5475c81260ac84e22d3be1e367c310258af6aafe42354c`.
