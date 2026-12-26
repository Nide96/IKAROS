# Du Pont Neuf aux Halles, les seuils du 1er

## Parcours à essayer

- **Place Dauphine**. Arriver du Pont Neuf par la rue Henri-Robert, puis prendre successivement les deux branches de la place jusqu’aux quais. La chaussée pavée, les caniveaux et les bordures suivent le profil du sol. Le terre-plein garde son sable et ses marronniers. Neuf bancs rejoignent les positions relevées. Leur orientation suit les rangées d’arbres.
- **Sainte-Opportune**. Venir de la rue de la Ferronnerie pour voir le fronton, les sept travées et les trois arches. Chaque voûte relie la rue des Innocents dans les deux sens. La baie est se situe dans l’immeuble voisin. Les huit bandes de balcons génériques qui traversaient le fronton s’interrompent au bord de la nouvelle façade. Le chemin en retrait des arbres et les fosses de plantation côté Innocents restent en place.
- **Village Saint-Honoré**. Passer sous l’imposte vitrée et l’enseigne verte du 91, entre les lanternes. La cour dessert les vitrines et les jardinières. Faire demi-tour au fond de la cour pour ressortir par le même porche. Le tracé se termine ici.
- **Passage de la Reine-de-Hongrie**. La liaison couverte entre deux cours existe désormais. Les accès privés sur rue restent fermés. Une porte à deux vantaux marque le côté Montmartre. La devanture « Le Macaron » reste à son emplacement côté Montorgueil. Cette façade ne restitue donc pas la porte du 17.
- **Place Maurice-Quentin**. Suivre la pente entre les deux garde-corps. La sonde mesure toujours trois écarts latéraux de 46 à 54 cm. Elle compare à deux mètres du centre les niveaux situés de part et d’autre des garde-corps. Les deux sens du cheminement central sont dégagés.
- **Grande-Truanderie, Petite-Truanderie et Lavandières-Sainte-Opportune**. Trois houppiers bas retrouvent un dégagement au-dessus des axes piétons. Les racines, les essences et les teintes restent inchangées. Les compléments de tronc sont solides.

## Relevés et interprétation

Les [tracés OpenStreetMap](https://www.openstreetmap.org/copyright) proviennent de l’extrait local, sous ODbL. Les coordonnées du [générateur](../../tools/paris_halles93.py) suivent les axes X et Z d’IKAROS. Les dalles [LiDAR HD de l’IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0, couvrent les colonnes 0651 et 0652 et les bandes 6861 à 6863. L’altitude locale vaut l’altitude IGN69 diminuée de 26,90 m. Les retours de classe 2 renseignent la pente et les seuils à ciel ouvert. Les retours de végétation guident les couronnes. Les données plus rares côté Petite-Truanderie ont été complétées d’après la rangée voisine.

| Site | Repères OSM | Interprétation |
| --- | --- | --- |
| Place Dauphine | Voies 53567908, 53567927, 53567928 et bancs 6400526960 à 6400526968 | Profil interpolé entre les stations du relevé. Raccord au tablier existant côté Pont Neuf. Largeur des bordures estimée. |
| Sainte-Opportune | Passage couvert 53684494, sortie 53684495, parcelles 53684458 et 53684459 | Les trois ouvertures et le fronton suivent la vue du sud. Les arcs de 3,86 m de largeur, les sous-faces, les fenêtres et la face nord sont interprétés sur les plans de murs du jeu. |
| Village Saint-Honoré | Voies 1115574359 à 1115574361 | L’entrée couverte rejoint la cour. La gamme de couleurs et l’organisation suivent les photos. Le contenu des commerces est interprété. |
| Reine-de-Hongrie | Tronçon couvert 1249425958, cours 176345053 et 1249425957, portails 681293969 et 681294092 | La porte ouest reprend librement le vocabulaire du portail photographié à l’est. La partie privée ne reçoit aucun parcours public. |
| Maurice-Quentin | Voie 1036607484, clôture 1300972698 | La largeur utile, la deuxième main courante et les montants sont estimés. |

Photos consultées sur Wikimedia Commons le 26 décembre 2026, utilisées comme références de forme. Aucune image embarquée.

- Chabe01, [rue Sainte-Opportune, 4 septembre 2026](https://commons.wikimedia.org/wiki/File:Rue_Sainte_Opportune_-_Paris_I_%28FR75%29_-_2026-09-04_-_1.jpg), CC BY-SA 4.0.
- Mbzt, [entrée du Village Saint-Honoré](https://commons.wikimedia.org/wiki/File:P1140120_Paris_Ier_rue_Saint-Honor%C3%A9_n%C2%B091_village_Saint-Honor%C3%A9_rwk.JPG) et [cour](https://commons.wikimedia.org/wiki/File:P1140122_Paris_Ier_village_Saint-Honor%C3%A9_rwk.JPG), 30 octobre 2012, CC BY 3.0.
- Chabe01, [porte du passage de la Reine-de-Hongrie, 16 juin 2021](https://commons.wikimedia.org/wiki/File:Porte_Acc%C3%A8s_Passage_Reine_Hongrie_-_Paris_I_%28FR75%29_-_2021-06-16_-_1.jpg) et Alexandre Moatti, [fronton du 17 rue Montorgueil, 15 juin 2014](https://commons.wikimedia.org/wiki/File:Reine_de_Hongrie.jpg), CC BY-SA 4.0.

## Contrôles CPU du lot isolé

La génération intermédiaire part de `garesnouveau.ikh`, avec 53 990 blocs. Elle produit 35 enregistrements dont 14 nouveaux blocs. Les tuiles de sol concernées sont 1712, 1838, 1839, 1904, 1905, 2093 et 2094. La fusion pour la carte de jeu doit conserver les prédécesseurs de ces tuiles. Le [masque des seuils](../../tools/paris_seuils_halles93.py) s’applique au fichier de voirie déjà corrigé par les chantiers précédents.

- La [sonde](../v88/releve.py) relève **148 points dans le 1er contre 161 auparavant**, avec ce seul lot appliqué à la carte v92. Cinq écarts de sol et huit contacts disparaissent. Aucun nouvel emplacement signalé. Les troncs des Innocents et les différences de niveau aux rampes restent réels.
- Place Dauphine, à pas de 11 cm sur les axes, l’écart maximal au profil interpolé passe de 62,5 à 1,7 cm au sud et de 42,4 à 2 cm au nord. Ce contrôle compare le maillage au profil de conception. La précision des données réelles est distincte.
- Le [test de traversée](../../tests/halles93.cpp) effectue 254 vérifications avec le volume du drone, dont les voûtes, les piédroits, les pentes et les troncs. Les contrôles antérieurs `halles92` et `reperes` réussissent aussi.
- Le [test de voirie](../../tests/test_paris_halles93.py) compare octet par octet les 890 triangles au contact du lit de Seine sur les deux tuiles de Dauphine. Il vérifie également les quatre itinéraires piétons et l’idempotence du masque. Sur la base v92, le traitement corrige 966 pixels de trois tuiles en conservant les deux canaux de décalage.
- Les vues CPU de comparaison contrôlent les volumes et les raccords. Les arbres instanciés et les matériaux du moteur ne sont pas représentés intégralement. Aucune mesure de fluidité ne découle de ces vues.
