# 10ᵉ · De Saint-Vincent-de-Paul à la Chapelle et à Jaurès

Le [relevé de la v92](../v92/alertes.csv) signalait 30 points dans le 10ᵉ. En ajoutant ce seul calque après `garesnouveau.ikh`, les dix signalements traités ci-dessous disparaissent. Aucun nouveau point ne franchit les seuils sur ce périmètre. Les 20 autres restent détectés, dont deux au Prado traité [séparément](prado.md). Sur 17 547 positions, la [sonde](../v88/sonde.cpp) en exclut toujours 430 faute des cinq lectures de sol.

| Secteur | Points | Modifications |
|---|---:|---|
| [Place Franz-Liszt](https://www.openstreetmap.org/way/29700179) | 2 | Les deux murs latéraux traversaient le palier haut. Les retours encadrent désormais la traversée. Les volées, le porche, les tours et les ornements du bloc 49828 restent en place. |
| [Rue Fénelon](https://www.openstreetmap.org/way/29700407) et [rue Bossuet](https://www.openstreetmap.org/way/52245761) | 2 | Respectivement 22 et 21 marches avec paliers, bordures et mains courantes sur les deux côtés. |
| [Rue de Maubeuge](https://www.openstreetmap.org/way/4039657) | 1 | Le trottoir suit le [mur de Lariboisière](https://www.openstreetmap.org/way/24026124) sur 52 m. Deux lampadaires retrouvent ce niveau. L’un d’eux était posé au fond de la fouille. |
| [Quai de Jemmapes](https://www.openstreetmap.org/way/98900893) | 1 | La [station Jaurès](https://www.openstreetmap.org/way/784328603) était un bloc plein jusqu’au sol. Trois travées sur piles dégagent le quai sous le plancher métallique. Le toit et la fente longitudinale des voies sont conservés. |
| Boulevard de la Chapelle, [Nord](https://www.openstreetmap.org/way/13987719) et [Est](https://www.openstreetmap.org/way/31297649) | 2 | Deux tabliers portent les chaussées et les trottoirs au-dessus des voies ferrées. Les poutres en treillis de la ligne 2 passent au-dessus du boulevard. Seules les culées modifient le terrain. |
| [Bossuet](https://www.openstreetmap.org/way/29700182) et [Jemmapes](https://www.openstreetmap.org/way/1293813649) | 2 | Deux troncs placés au sommet projeté de leur feuillage barraient les axes. Les arbres rejoignent les alignements voisins avec leur silhouette, taille et teinte. Les nouvelles positions sont estimées. |

## Mesures et interprétation

Les axes et comptes de marches proviennent de l’extrait local © contributeurs OpenStreetMap, ODbL 1.0. Les hauteurs suivent le LiDAR HD IGN, Licence Ouverte 2.0, dalles 0652 et 0653 des rangées 6864 à 6866. Les deux dalles 6866 sont dans le corpus local de toitures. Le repère du jeu prend X = est Lambert-93 − 647 900, Z = 6 862 100 − nord Lambert-93 et Y = IGN69 − 26,90 m.

- **Parvis.** Sur l’axe piéton, les retours au sol sont compris autour de 25,30 à 25,43 m. Le raccord rejoint la dalle existante à 25,66 m. Les volées latérales descendent de 25,15 à 21,88 m et de 25,04 à 21,90 m. Le nombre de marches est renseigné dans OSM. Les girons sont répartis régulièrement dans chaque emprise.
- **Ponts.** Le 35ᵉ centile des échos dans des fenêtres de 4 × 2,8 m sur les chaussées distingue le tablier du fond des tranchées. Les retours de classe 17 confirment les ouvrages. À dix mètres des culées ouest, le terrain seul descend à 24,50 et 18,00 m, les chaussées sud sont à 31,36 et 26,52 m. La crête des treillis suit l’enveloppe haute, proche de 45 m au Nord et 40,6 m à l’Est. La charpente, les piles, les teintes et le dessin des garde-corps sont interprétés. Le modèle couvre les franchissements, sans prolonger la ligne de métro sur tout le boulevard.
- **Jaurès.** Le quai passe de 24,52 à 24 m. Les retours du toit atteignent 38,35 m, la partie centrale descend à 33 m. Les saillies de l’emprise OSM situent les piles. La sous-face à 30,77 m et les poutres à 30,48 m sont estimées. La correction concerne la moitié sud de la station au-dessus du quai.
- **Arbres.** Les deux positions sur demi-cellules ne correspondent pas aux pieds recensés dans `essences.ike`. La rangée conservée et les échos du sol et du feuillage ont guidé le choix des points (4 599,65, −2 446,51) et (5 431,46, −1 826,90). Le sol de ce dernier est à 13,30 m sur le quai haut. Les échos aériens ne déterminent pas seuls un pied de tronc.

Références photographiques consultées le 26 décembre 2026 pour les silhouettes et matières, sans reproduction des clichés dans le jeu. [Saint-Vincent-de-Paul, Ville de Paris](https://www.paris.fr/pages/a-l-eglise-sant-vincent-de-paul-l-adoration-des-bergers-et-la-visitation-retrouvent-leurs-couleurs-24284), [station Jaurès, Structurae](https://structurae.net/en/structures/jaures-metro-station-metro-line-2), [viaduc du boulevard de la Chapelle, Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Viaduc_Ligne_2_M%C3%A9tro_Boulevard_Chapelle_Paris_14.jpg).

## Reproduction et contrôle CPU

Le [générateur](../../tools/paris_vincent93.py) vérifie les empreintes des cinq blocs hors sol modifiés. Il reprend neuf tuiles de terrain, puis ajoute treize blocs à la base de 53 990. Le contrôle complémentaire de [la rue Ménars](inspection-2-3.md) remplace aussi un groupe d’arbres et ajoute un quatorzième bloc pour le fût. Une intégration après d’autres quartiers doit réindexer les seuls ajouts et vérifier les blocs communs.

```sh
python3 tools/paris_vincent93.py .work/vincent93/vincent93.ikh
```

Le [masque des rues](../../tools/paris_seuils_vincent93.py) efface les bandes routières sur les rues piétonnes et les escaliers. Sur l’atlas de départ, 1 342 cellules changent dans la tuile 217. Une deuxième application produit les mêmes octets.

Le [test](../../tests/vincent93.cpp) vérifie 1 208 appuis, 2 358 balayages et 20 contacts, tous réussis sur le calque isolé. Il contrôle notamment les 43 marches, la traversée du parvis et du quai dans les deux sens, les quatre bandes longitudinales sur chaque pont et la circulation sous les ouvrages. Les tests `gares90`, `gares92` et `reperes` réussissent aussi. Les 16 paires de vues Embree comparent la géométrie seule. Cette méthode ne mesure pas les performances sur Radeon et ne vérifie pas le scintillement en mouvement.
