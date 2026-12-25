# Les voyageurs des Halles et du Châtelet

À la porte Marguerite-de-Navarre, suivre les voyageurs dans les deux couloirs ouest. Ils descendent les marches, tournent sur le palier bas et remontent dans la file voisine. Les deux couloirs est restent dégagés pour le passage du drone. Dans le Forum, regarder les deux escaliers au nord et au sud du patio, puis la passerelle au-dessus de celui-ci.

## Population et trajets

| Secteur | Personnes ajoutées | Ce qu’on peut observer |
| --- | ---: | --- |
| Porte Marguerite-de-Navarre | 10 | Six personnes sur les deux volées et quatre sur la place. Des voyageurs s’arrêtent, échangent des gestes ou consultent leur téléphone. |
| Canopée et Forum | 33 | Seize personnes en montée et descente, neuf sur la passerelle, huit au niveau bas. |
| Rue Pierre-Lescot | 12 | Couples et voyageurs seuls, à distance de la porte et du mobilier. |
| Rue de la Ferronnerie | 20 | Promenade, changements d’allure et regards vers les vitrines. |
| Rue Sainte-Opportune | 10 | Traversée dans les deux sens entre les boutiques. |
| Rue Saint-Denis | 12 | Tronçon sud vers Rivoli. Le tronçon plus au nord reste dégagé pour la desserte. |
| Place du Châtelet | 10 | Promeneurs et arrêts devant le théâtre, à l’ouest de la fontaine du Palmier. |

Ces 107 personnes s’ajoutent aux groupes déjà présents autour des Innocents et du Palmier, aux terrasses et aux visiteurs de la Canopée. Leurs horaires sont fictifs. Les onze circuits sont locaux et fermés. Une personne ne traverse pas toute la ville. Les marches restent fixes et le mouvement des pieds suit leur espacement. Seule la partie visible de l’entrée de la gare est parcourue, sans simulation des quais souterrains.

Les parcours partagent leur horloge avec le moteur de collision. Les compagnons échangent des regards et alternent les gestes. Quand le drone approche, leur réaction prend le dessus. L’équipe de calcul des voyageurs prépare les silhouettes dans une portée constante de 150 m pour ces circuits. Le niveau de détail change la finesse des personnes tout en conservant les mêmes identités. La limite de distance et le filtrage derrière la caméra restent actifs.

## Calage et limites

Les axes extérieurs s’appuient sur les tracés © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, notamment les voies [53672214](https://www.openstreetmap.org/way/53672214), [180354621](https://www.openstreetmap.org/way/180354621), [352839552](https://www.openstreetmap.org/way/352839552), [53585862](https://www.openstreetmap.org/way/53585862) et [4263250](https://www.openstreetmap.org/way/4263250). Les extrémités ont été raccourcies pour éviter les effets de bord près des obstacles et des croisements.

Le contrôle extérieur utilise les points de sol de classe 2 du [LiDAR HD de l’IGN](https://geoservices.ign.fr/lidarhd), dalle 0652_6863, Lambert-93 et IGN69, Licence Ouverte 2.0. Les coordonnées du jeu sont X = Est − 647 900, Z = 6 862 100 − Nord et Y = altitude − 26,9 m. Sur chacun des six axes extérieurs, des mesures espacées d’environ 10 cm ont été rapprochées du point de sol le plus proche dans un rayon horizontal de 70 cm. Les 3 167 stations avaient une correspondance. Les écarts médians signés entre point IGN et sol du jeu allaient de −7 à +6 cm selon le tronçon lors de ce calage. Plusieurs stations peuvent partager le même point. Ce contrôle n’établit pas une précision absolue pour chaque pavé.

Les surfaces de collision fixent la hauteur des pieds. Sous la couverture, les points de sol aériens sont trop rares pour restituer les différents niveaux. Les dimensions des volées viennent de [la Canopée](../../tools/paris_canopee.py) et de [la porte Marguerite-de-Navarre](../../tools/paris_navarre.py). Les extrémités des circuits permettent une rotation complète sans faire disparaître un voyageur au bord d’une marche.

Les photographies de repérage proviennent d’Immergis pour la Ville de Paris, via Panoramax IGN, [Licence Ouverte 2.0](https://www.etalab.gouv.fr/licence-ouverte-open-licence/). Elles servent à placer les trajets. Les images et les personnes photographiées ne sont pas reproduites dans le jeu.

| Prise de vue | Repère utilisé |
| --- | --- |
| [Porte Marguerite-de-Navarre, 14 août 2025](https://panoramax.ign.fr/api/pictures/e40eb5af-8ef5-44da-80ce-18665e931237/sd.jpg) | Largeur des travées, orientation des flux et attente devant l’entrée. |
| [Porte Lescot](https://panoramax.ign.fr/api/pictures/6b27271d-566d-405d-ac76-8b207256fe25/sd.jpg) et [angle nord](https://panoramax.ign.fr/api/pictures/abf7c6d4-bd18-4eb8-a1aa-edb36caed93f/sd.jpg), 8 mai 2025 | Débouché sur la rue, espaces entre le mobilier et les files de piétons. |
| [Place du Châtelet, 8 mai 2025](https://panoramax.ign.fr/api/pictures/ad91f66f-0cdf-42e2-999a-62d12480e6ec/sd.jpg) | Espace piéton devant le théâtre et séparation des circulations. |

## Contrôles fonctionnels

Après compilation de la cible `halles_social_test`, lancer `ctest --test-dir build -R '^halles_social$' --output-on-failure`. Le test CPU rejoue deux minutes par pas de 100 ms. Il vérifie la continuité, les échanges entre partenaires, le contact avec chaque corps au départ, les appuis sur les marches, le dégagement par rapport aux murs et au mobilier et la stabilité de la population entre niveaux de détail. Il ne mesure pas les performances graphiques.
