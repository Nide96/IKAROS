# 10ᵉ · Les porches et les trottoirs hauts

Au départ du square de Verdun, longer l’alignement d’arbres, puis monter les trois volées colorées de l’impasse Boutron. Passer à côté du lampadaire de chaque palier. Pour tester une entrée étroite, suivre la cité du Wauxhall. Le store qui barrait la baie à hauteur de tête s’arrête désormais au premier commerce. À l’autre bout du quartier, la rue Taylor permet de passer du niveau de la chaussée à celui des trottoirs sous la voûte.

## Les 54 stations du relevé précédent

La [sonde](../v88/sonde.cpp) balaie 2 m sur l’axe à 1,80 m du sol et lit également le terrain à 2 m de part et d’autre. Sur 17 547 positions, 17 117 ont les cinq lectures de terrain. Les 430 autres restent hors bilan. Le calque seul après Follereau fait passer les [54 alertes](../v91/alertes.csv) à 30, dont 21 contacts contre 38 auparavant. Aucun nouveau point ne dépasse les seuils.

| Rue et tronçon OSM étudié | Avant | Après | Intervention |
|---|---:|---:|---|
| Rue Francis-Jammes, [nord](https://www.openstreetmap.org/way/112705279) et [sud](https://www.openstreetmap.org/way/241759537) | 3 | 0 | Deux traversées sous le même ensemble, distinctes en largeur et altitude |
| [Boy-Zelenski](https://www.openstreetmap.org/way/688719921) | 2 | 0 | Porche entre les deux parties de la rue piétonne |
| [L/10](https://www.openstreetmap.org/way/112713347), [Commandant-Mortenol](https://www.openstreetmap.org/way/575284527), [Roland-Topor](https://www.openstreetmap.org/way/475453509) | 3 | 0 | Trois plafonds à poutres et continuité des revêtements piétons |
| Cour des Petites Écuries, [ouest](https://www.openstreetmap.org/way/111652417) et [est](https://www.openstreetmap.org/way/111652422) | 2 | 0 | Passage long de 43,64 m sur deux blocs. Côté opposé, ouverture limitée à 3,12 m pour préserver la devanture du fleuriste |
| Cités [de Chabrol](https://www.openstreetmap.org/way/111755373) et [du Wauxhall](https://www.openstreetmap.org/way/112622679) | 2 | 0 | Voûtes, socles de pierre et reprise conjointe de la toile et du lambrequin du Wauxhall |
| [Ferme Saint-Lazare](https://www.openstreetmap.org/way/111755374) et [Marché](https://www.openstreetmap.org/way/111764033) | 2 | 0 | Baies à claveaux, maintien du bâti supérieur et de la devanture voisine |
| [Taylor](https://www.openstreetmap.org/way/182573663), [Gabriel-Laumain](https://www.openstreetmap.org/way/69236725) et [passage des Marais](https://www.openstreetmap.org/way/112631446) | 3 | 0 | Chaussées sous voûte, caniveaux et bordures relevées de 8,5 cm |
| [Rue d’Hauteville](https://www.openstreetmap.org/way/938050899) | 2 | 0 | Pente sur 17 m, tracé et matériaux de la chaussée conservés |
| [Boulevard Saint-Martin](https://www.openstreetmap.org/way/78548952) | 5 | 0 | Escalier de 15 marches, mains courantes, continuité et dévers du trottoir haut sur 56 m |
| Impasse Boutron | 3 | 3 | Trois volées refaites et décalées, trois lampadaires conservés sur les paliers |
| Avenue et square de Verdun | 4 | 4 | Pavage et deux fosses d’arbres sur l’avenue. Trois arbres et un lampadaire restent détectés, dont un arbre sur le square |
| Bossuet, Camus, Colonel-Fabien, Jemmapes et Raoul-Follereau | 7 | 7 | Sept contacts avec des arbres, respectivement 1, 1, 2, 1 et 2 |
| Dunkerque et Brady | 2 | 2 | Deux lampadaires dont celui du boulevard à l’écart de la trajectoire du [défi Brady](../v89/brady.md) |
| Franz-Liszt, Prado et Jemmapes | 5 | 5 | Deux contacts sur l’ensemble de Saint-Vincent-de-Paul, deux entrées du Prado et un bloc riverain du quai, à revoir |
| Rue d’Alsace, Raoul-Follereau et Monseigneur-Rodhain | 4 | 4 | Bord du [palier](../v89/brady.md), support de la [passerelle](../v91/raoul.md) et deux points près de la rampe de stationnement |
| Fénelon, Bossuet et Maubeuge | 3 | 3 | Deux raccords de pente près de [Saint-Vincent-de-Paul](../v90/gares.md) et une rupture transversale rue de Maubeuge à mesurer |
| Boulevard de la Chapelle | 2 | 2 | Abords des ponts [ouest](https://www.openstreetmap.org/way/13987719) et [est](https://www.openstreetmap.org/way/31297649). Les dalles IGN 6866 ne sont pas disponibles ici. Distinguer le tablier du terrain avant de modifier les têtes de pont |
| **Total** | **54** | **30** | **17 contacts et 7 écarts de terrain sortent du relevé** |

Parmi les 21 contacts restants, une corde de 2 m est libre à 50 cm de l’axe pour treize points et à 1 m pour trois autres. Ces seize contacts se répartissent entre dix arbres et six lampadaires. Les cinq contacts sur le bâti ne se dégagent pas par une translation de 1,50 m, par pas de 50 cm. Le contrôle porte sur chaque corde indépendamment.

## Mesures et interprétations

Les quinze ouvertures correspondent toutes à un tronçon OSM explicitement couvert, associé aux intersections avec les façades du jeu et aux profils de toiture IGN. Les dimensions libres intérieures, le rythme des baies, les teintes, les plaques et les luminaires sont interprétés. Le sol sous les bâtiments est interpolé entre les seuils. L’axe de la longue traversée des Petites Écuries est rectifié. Les boutiques existantes restent en place. Aucune circulation nouvelle.

Le [générateur](../../tools/paris_gares92.py) reprend les données © contributeurs OpenStreetMap, ODbL 1.0, de l’extrait du [diagnostic](../v88/releve.py), et le LiDAR HD IGN, Licence Ouverte 2.0. Les profils échantillonnent tous les échos par bandes de 1,10 × 1 m sur le tracé et jusqu’à 5 m de chaque côté. Le 13ᵉ et le 87ᵉ centiles sont exportés en mètres IGN69 moins 26,90 m. Les retours au-dessus d’une voûte mesurent le toit.

- **Boutron** · Les trois axes [bas](https://www.openstreetmap.org/way/62791925), [médian](https://www.openstreetmap.org/way/1328421401) et [haut](https://www.openstreetmap.org/way/1328421399) portent chacun le même compte de 32 marches. Le 13ᵉ centile donne 16,76, 18,54, 20,35 et 21,98 m aux stations 0, 5, 15 et 28 m. La dénivellation et les emprises 1421024692, 1421024693 et 1421024691 conduisent à retenir 32 marches au total, réparties en 11, 11 et 10. Les paliers, hauteurs et largeurs sont ajustés. Les contremarches suivent le [motif arc-en-ciel](https://commons.wikimedia.org/wiki/File:Escalier_arc-en-ciel,_impasse_Boutron,_Paris.jpg). Les deux bancs existants restent en haut de la montée, voir la [vue du 14 août 2026](https://commons.wikimedia.org/wiki/File:Impasse_Boutron_-_Paris_X_(FR75)_-_2026-08-14_-_2.jpg).
- **Saint-Martin** · Le profil passe de 11,55 à 13,50 m entre les stations −4 et 0 m, puis atteint 14,79 m à 50 m. Les quinze marches suivent le compte OSM. Les deux autres chaussées ne sont pas remontées à la cote du trottoir haut.
- **Autres repères** · [Rue Taylor](https://www.aufildescouleurs.com/magazine/visites-privees/787-lhotel-taylor-a-paris-un-boutique-hotel-sur-le-theme-de-la-nature), [rue Francis-Jammes](https://fr.wikipedia.org/wiki/Rue_Francis-Jammes), [rue Gabriel-Laumain](https://fr.wikipedia.org/wiki/Rue_Gabriel-Laumain), [passage du Marché](https://fr.wikipedia.org/wiki/Passage_du_March%C3%A9) et [passage des Marais](https://fr.wikipedia.org/wiki/Passage_des_Marais). Références consultées le 26 décembre 2026, sans reproduction des photos.

## Contrôle local

Le [test CPU](../../tests/gares92.cpp) contrôle 338 appuis, 330 balayages et 282 contacts. Sous chacun des quinze porches, la coque traverse dans les deux sens à 36 cm, 1,80 m et 2,52 m sur l’axe et à 65 cm de chaque côté. Les balayages de Verdun contournent les troncs et les lampadaires. Les 47 marches portent le drone et les mains courantes arrêtent la coque. Ces vérifications statiques ne mesurent ni la fluidité ni le scintillement. Les tests de Gares, Raoul-Follereau, des commerces et du mobilier passent également sur le calque isolé.

Depuis la racine, la commande suivante produit le calque isolé et les 6 479 mesures du CSV voisin. Le paramètre de relevé est facultatif. Le générateur vérifie les empreintes des quatorze blocs de bâti et des deux blocs du store, puis reprend le terrain existant sur vingt tuiles.

```sh
python3 tools/paris_gares92.py --out .work/gares92/gares92.ikh --survey .work/paris100/lidar
```

**Priorité suivante** · Relever l’angle, la verrière et les deux porches du Prado avant de poser boutiques et plafond. Contrôler ensuite les marches et les deux contacts du bloc 49828 devant Saint-Vincent-de-Paul et le bâtiment 13595 quai de Jemmapes. La sonde seule ne justifie pas une coupe.
