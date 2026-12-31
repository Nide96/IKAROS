# Gare de Lyon · le bâtiment des voyageurs

Depuis la place Louis-Armand, prendre comme repère les stores rayés du Train Bleu. La baie du milieu domine un passage ouvert. Voler à mi-hauteur de la porte, sous la pancarte « HALL 1 ». La rampe débouche sur le quai transversal. Un demi-tour dans la halle permet de voir le double escalier, ses volées courbes et les garde-corps. La salle de restaurant reste fermée. Deux autres entrées se trouvent près des extrémités de la façade.

Le passage central est aligné sur le cap 130°. Un départ à 2 m du sol, au point de carte (6 090,8 m, 1 360,6 m), laisse assez de marge pour avancer en GPS sans correction de hauteur par temps calme. Les coordonnées correspondantes sont (6 110,5 m, 1 337,4 m) vers la rue de Chalon et (6 071,1 m, 1 383,9 m) côté tour. Ces trois points appartiennent à l’enveloppe de la rue Van Gogh dans l’index de navigation du jeu.

Le calque `lyon.ikh` remplace la tour, le corps de bâtiment transversal, ses anciens balcons génériques et une souche de cheminée. Le fichier distinct `bercy.ikh` prolonge le modèle avec les halles, les quais, les trains et les voies. Les quatre cadrans affichent la même heure fixe, 10 h 09. Les chiffres bleus, le quatre écrit IIII, les 60 graduations, les aiguilles et le pourtour sculpté ont chacun leur géométrie. Les cadrans utilisent le matériau 0, indice 229. Les baies éclairées et les lettres dorées de la marquise utilisent l’indice 230.

## Relevé et interprétation

Les coordonnées locales de la carte utilisent le Lambert-93. On retranche 647 900 m à l’est et on soustrait le nord de 6 862 100 m pour obtenir l’axe sud. Dans le repère du générateur, l’origine est le centre du lanternon au point (6 078,30 m, 1 401,69 m). L’axe u suit la façade vers Bercy et l’axe v pointe vers le parvis. Les deux vecteurs (−0,646, 0,763) et (−0,763, −0,646) sont normalisés.

- L’emprise de référence provient de la BD TOPO IGN, bâtiment `BATIMENT0000000240741690`. La limite avec la grande halle `BATIMENT0000000240741455` rejoint les points (6 086,5 m, 1 414,1 m) et (6 142,1 m, 1 346,8 m).
- Les profils de toiture ont été relevés dans les dalles LiDAR HD IGN `LHD_FXX_0653_6861_PTS_LAMB93_IGN69.copc.laz` et `LHD_FXX_0654_6861_PTS_LAMB93_IGN69.copc.laz`. Les altitudes sont diminuées de 26,90 m pour travailler dans le repère du jeu. Le sol du parvis y est voisin de 11,7 m. La marquise se situe autour de 16,5 m, la corniche autour de 29,5 m, la pointe du lanternon autour de 72,2 m hors tige. Voir les [attributions des données géographiques](../../CREDITS.md).
- Le mobilier, les drapés, les figures, l’éclairage, les inscriptions, l’escalier, les trois couloirs et leur dégagement sont des interprétations pour le vol. Les rampes compensent l’écart entre le sol du jeu et les quais. Les panneaux ne donnent aucune information ferroviaire réelle.

Les photographies de référence ont servi à dessiner les éléments en trois dimensions. Aucune photographie n’est incluse dans les textures.

- [Parvis et tour, SNCF Connect](https://www.sncf-connect.com/article/paris-que-faire-autour-de-la-gare-de-lyon), [vue aérienne de Roger Henrard, musée Carnavalet](https://www.parismuseescollections.paris.fr/fr/musee-carnavalet/oeuvres/vue-aerienne-de-paris-la-gare-de-lyon-la-rue-de-bercy-et-le-boulevard) et [façade, Structurae](https://structurae.net/en/structures/gare-de-lyon).
- [Détail du cadran, Wikimedia Commons](https://commons.wikimedia.org/wiki/File:The_ultimate_Belle_Epoque_clock,_Gare_de_Lyon,_Paris,_26_Sept._2009.jpg), [livret du conseil de quartier Aligre Gare de Lyon, p. 15](https://cdn.paris.fr/paris/2025/09/12/cq-agdl-livret-compression-Pdv5.pdf#page=15) et [groupes sculptés, EUtouring](https://www.eutouring.com/images_gare_de_lyon.html).
- [Rénovation des verrières et vue du Train Bleu, SNCF Gares & Connexions](https://www.garesetconnexions.sncf/fr/actualites/renovation-verrieres-paris-austerlitz-gare-lyon) et [escalier, Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Paris-Gare_de_Lyon_DSC_1401_(49652625737).jpg).

Les douze affiches des trois passages sont des compositions originales en aplats géométriques. Les titres « Nice », « Annecy » et « Alpes », ainsi que les silhouettes de navires, de montagnes et de végétation, évoquent les anciennes affiches de tourisme ferroviaire. Les références de palette et de mise en page comprennent [un exemple pour Nice](https://www.dpvintageposters.com/posters/paris-lyon-mediterranee-plm-original-french-travel-poster-nice_11673) et [un autre pour le lac d’Annecy](https://www.elbe.paris/en/vintage-travel-posters/3273-vintage-travel-poster-lac-annecy-plm-francois-hugo-alesi-circa-1900.html).

Le parvis reprend le principe de l’[îlot frais de 2018, Ville de Paris, p. 44](https://a06-v7.apps.paris.fr/a06/jsp/site/plugins/odjcp/DoDownload.jsp?id_entite=48157&id_type_entite=6#page=44), dont [une photographie montre les bancs et les lames ajourées](https://www.themayor.eu/en/a/view/cooling-benches-to-help-people-beat-the-heat-in-paris-1178). L’implantation représente une évocation de cet aménagement saisonnier. Les quinze nouveaux arbres en bacs, les jardinières et les bancs sont placés en dehors des voies de circulation et du chemin des voyageurs. Les bandes de dallage épousent la pente du maillage de la place.

## Construction et contrôle

Depuis la racine de l’application, avec les modules de `tools` accessibles à Python, NumPy, SciPy et Shapely dans l’environnement de construction local.

```sh
source ../env.sh
"$py" -B tools/paris_douze_lyon/build.py --check
```

L’option `--check` reconstruit en mémoire la géométrie et compare tous les enregistrements à ceux du calque installé, après décompression. Pour créer un autre exemplaire, utiliser `--output ../lyon/essai.ikh` sans `--check`. Le point de départ commun est l’index après `voltaire.ikh`. Les identifiants 7958, 16082, 16083, 21739, 25325, 28910, 32494, 42558 et 44441 remplacent des contenus existants. La sélection par emprise retire quatorze arbres placés à tort sous la verrière et conserve les quinze plantations extérieures des deux blocs concernés. L’index du moteur écarte en outre les deux pages 32342 et 32343 de modénatures anciennes.

Le contrôle examine les normales, les triangles dégénérés ou dupliqués et la présence des quatre disques centrés à 48,91 m. Il refuse toute boîte englobante d’un nouveau triangle du calque qui empiéterait sur les trois volumes ci-dessous. Les valeurs sont exprimées en mètres.

| Passage | Centre u | Demi-largeur vérifiée | Intervalle v | Intervalle vertical |
| --- | ---: | ---: | ---: | ---: |
| Rue de Chalon | −69,86 | 2,59 | −28 à +17 | 12,51 à 15,36 |
| Train Bleu | −39,42 | 2,59 | −28 à +17 | 12,51 à 15,36 |
| Horloge | −8,90 | 2,59 | −28 à +17 | 12,51 à 15,36 |

Ce contrôle géométrique local est distinct du test de collision dans la carte assemblée et du rendu matériel.
