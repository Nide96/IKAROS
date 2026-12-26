# Des Halles aux faubourgs

[Carte interactive des 56 axes](Paris-Centre-Nord.html) · [Animation du patio](Forum-des-Halles.html) · [Seconde étape vers le canal](canal.md) · [Méthode et contrôles](controle.md) · [Chantier précédent](../v81/README.md)

Le chantier part du jardin Nelson-Mandela. Au sud de Saint-Eustache, le Forum reçoit ses premières boutiques accessibles. Au nord, les devantures suivent la rue Montmartre, la rue Montorgueil et les rues adjacentes vers République, les Grands Boulevards et les deux faubourgs. Ce premier relevé s'arrête aux abords de la rue de Paradis et de la gare de l'Est.

La [seconde carte](Canal-Saint-Martin.html) reprend 50 axes du 9ᵉ et du 10ᵉ. Elle montre les promenades de 312 passants et le départ 44 face à la passerelle Arletty. Les deux étapes ajoutent **361 devantures de rue** au total.

## À essayer dans le jeu

Depuis la [reprise du Forum](../v83/README.md), douze boutiques ouvrent sur les deux ailes au niveau de la rue. Les sept magasins décrits ci-dessous sont en retrait sous la coursive du patio.

```sh
./jouer.sh --vulkan --medium --paris 21
```

Depuis le jardin, passer sous la Canopée, descendre au niveau inférieur du patio et longer le côté est, vers la rue Pierre-Lescot. La librairie **Papier 7** est au nord de l'alignement. Observer un client pendant quinze à vingt secondes. Il entre, se tourne vers un rayon, marque une pause devant la caisse et ressort. Certains sortent leur téléphone, d'autres ont un sac en main. Le drone et les passants se partagent les mêmes ouvertures.

| Du nord au sud | À chercher dans les rayons |
| --- | --- |
| Papier 7 | Livres aux dos colorés |
| Filourse | Vêtements |
| Pied Vif | Baskets |
| Pixelune | Ordinateurs portables |
| Brin de Rue | Plantes en pot |
| Halo 9 | Luminaires |
| Pli Pop | Sacs |

Ces noms et ces aménagements sont fictifs. Chaque boutique a son entrée, deux présentoirs latéraux, des vitrines et un comptoir. Sept clients parcourent les magasins, huit personnes longent la devanture et vingt-huit autres animent les niveaux supérieurs. Les **43 nouveaux personnages** utilisent l'horloge de simulation. Le passage en caisse est joué par les gestes. Les sacs restent portés pendant la boucle.

La [vue animée](Forum-des-Halles.html) rejoue 24 secondes calculées par le jeu pour les quinze personnages du bas. Choisir une boutique et glisser le curseur pour examiner une entrée. La visite automatique `./jouer.sh --vulkan --visite-chatelet` survole le patio. Utiliser le vol libre pour entrer dans les magasins.

## Ce qui a changé dans les rues

**226 devantures supplémentaires** sur des murs existants, dont 163 restaurants, 44 cafés, 11 boulangeries, 6 fleuristes et 2 librairies. Les deux nouvelles terrasses du 10ᵉ ajoutent quatre clients assis. La table parisienne passe de 331 à 557 devantures et de 7 à 9 tables. Ces commerces extérieurs se regardent depuis la rue. Les magasins accessibles du Forum sont comptés séparément.

| Secteur | Axes | Linéaire étudié | Devantures ajoutées | Segments à vérifier en priorité |
| --- | ---: | ---: | ---: | ---: |
| Montmartre et Sentier | 12 | 4 640 m | 57 | 0 |
| Montorgueil et Grand-Cerf | 11 | 2 616 m | 27 | 5 |
| Réaumur vers République | 10 | 7 973 m | 35 | 0 |
| Grands Boulevards vers le 9ᵉ | 11 | 3 266 m | 61 | 25 |
| Portes et faubourgs vers le 10ᵉ | 12 | 6 159 m | 46 | 11 |
| **Total** | **56** | **24 654 m** | **226** | **41** |

Chaque devanture appartient à un seul secteur. Sur la carte, le compteur de chaque rue inclut tous les commerces à moins de 20 m de son axe. Une devanture d'angle peut donc apparaître dans deux rues. Exemple, la rue Montmartre passe de 0 à 15 et la rue Montorgueil de 4 à 14. Sur les 56 axes, 40 gagnent au moins une devanture dans ce rayon et 13 restent sans vitrine spécialisée. Ces chiffres excluent les textures de fond et les monuments.

## Suite du chantier, dans l'ordre de vol

1. **Boucle témoin des Halles.** Partir rue Montorgueil, rejoindre la rue Montmartre par Mandar et revenir par Bachaumont. Vérifier les 16 alertes partielles de Bachaumont au ras du sol avant d'ajouter auvents et étals. Tester ici les façades d'époque. Prolonger vers le Mail, Cléry et les Jeûneurs. Respecter les accès privés du passage de la Reine-de-Hongrie.
2. **De Marie-Stuart à Palestro.** Relever séparément le Grand-Cerf et le Bourg-l'Abbé. La rue Saint-Denis sépare les deux passages. Recaler les deux seuils et les verrières avant de découper les volumes communs. Vérifier les deux sens de vol et les croisements de piétons.
3. **Réaumur, Sébastopol, Turbigo et République.** Reprendre d'abord le carrefour Réaumur-Sébastopol sans modifier les files de véhicules existantes. Rejoindre Notre-Dame-de-Nazareth puis la rue du Temple. Vérifier le raccord avec la rue de Bretagne et conserver les aménagements du Marais et de République.
4. **Vers le 9ᵉ.** Remonter de la galerie Montmartre aux Panoramas, puis Jouffroy et Verdeau. Mesurer la pente et les marches. Garder les coupures à ciel ouvert du boulevard Montmartre et de la rue de la Grange-Batelière. Prolonger par le faubourg Montmartre, Cadet, Richer et le faubourg Poissonnière.
5. **Vers le 10ᵉ.** Depuis Bonne-Nouvelle et les deux portes, suivre les faubourgs Saint-Denis et Saint-Martin. Distinguer la partie couverte de Brady, le boulevard de Strasbourg et la partie est. Contrôler Château-d'Eau avec le trafic actif, puis Paradis et la gare de l'Est.

Les **41 alertes maximales** sont concentrées dans sept passages ou galeries. Elles existaient avant les ajouts. La prochaine étape concerne les seuils et les volumes au-dessus de ces voies. Ouvrir un raccourci à travers un bâtiment à partir du seul tracé au sol créerait des tunnels fictifs.

## Quels outils garder

| Outil ou donnée | Décision pour le prochain îlot |
| --- | --- |
| [Emprises bâties de l'APUR](https://www.apur.org/fr/open-data-cartes/open-data/emprises-baties-paris-metropole-une-lecture-tissu-urbain) | Tester d'abord la boucle Mandar et Bachaumont. Croiser l'emprise et l'époque avec le bâti existant. En cas de correspondance ambiguë, garder la façade actuelle et contrôler la rue sur photo. |
| [OSM Building Grammar](https://github.com/p-schulz/osm_building_grammar) | Comparer sur cet îlot le rythme des travées, les balcons et les toits aux dix profils du [générateur maison](../../tools/paris_fronts.py). Conserver le modèle qui tient le budget de triangles et le contrôle visuel. |
| [CloudCompare](https://www.cloudcompare.org/) | Mesurer les distances entre les points IGN et le maillage sur les sols et toits observés. Masquer les zones sans retour. Vérifier les intérieurs des passages avec des vues au sol. |
| [Végétation APUR](https://www.apur.org/fr/open-data-cartes/open-data/hauteur-vegetation-metropole-grand-paris-donnees-raster) | Tester les cours absentes de l'inventaire municipal. Écarter les houppiers déjà représentés et contrôler les débords sur les verrières. |
| [Material Maker](https://github.com/RodZill4/material-maker) | Préparer hors ligne un petit atlas partagé de pierre, zinc et pavés, à comparer en vol rasant. |
| [MPFB](https://github.com/makehumancommunity/mpfb2) | Différer l'ajout de modèles. Le Forum réutilise le squelette et les collisions des passants existants. Évaluer ensuite les silhouettes, leur coût et les licences des vêtements. |

Ces pistes restent des essais à mener. Aucun de ces outils n'est nécessaire pour jouer. Pour valider chaque îlot, refaire le relevé CPU, parcourir les passages dans les deux sens avec les contacts actifs, comparer les vues de trottoir puis mesurer le trajet sur la Radeon 780M.

Sources du relevé et des positions commerciales © [contributeurs d'OpenStreetMap](https://www.openstreetmap.org/copyright), sous [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). Repères architecturaux pour les prochains travaux, [galeries et passages de Paris](https://www.paris.fr/pages/decouvrez-la-magie-des-galeries-et-des-passages-18889).
