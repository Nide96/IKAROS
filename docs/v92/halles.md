# Des trottoirs d’Étienne-Marcel aux deux passages de Palais-Royal

## Le carrefour de la capture

Depuis le nord de la rue Montmartre, regarder vers le pan coupé. Deux anciens rubans de trottoir se terminaient en pointe dans la chaussée et le pavage changeait brutalement au droit des stores. Le [générateur](../../tools/paris_halles92.py) reprend le sol sur les tuiles 1647 et 1648. Il délimite la chaussée par les points de bordure, réserve un caniveau, dessine les arrondis et prolonge le revêtement de la rue piétonne. Les quatre passages piétons et les extrémités podotactiles font partie du terrain découpé. Cette intervention garde les altitudes de la rue, les façades, les stores, les piétons et les axes de circulation.

Les extrémités des traversées proviennent d’OpenStreetMap [1050648273](https://www.openstreetmap.org/way/1050648273), [1050674713](https://www.openstreetmap.org/way/1050674713), [1054401419](https://www.openstreetmap.org/way/1054401419) et [1144037198](https://www.openstreetmap.org/way/1144037198). L’arrondi intermédiaire, le dessin des raccords au-delà des points relevés, les matériaux et la largeur de la peinture sont interprétés. Les bordures sont décrites par le matériau du sol. Le jeu ne simule pas chaque picot en relief.

Le [test](../../tests/halles92.cpp) identifie les quatre traversées par leur matériau sur les triangles chargés, puis vérifie la chaussée centrale, les coins et le passage de la coque dans les deux sens. La capture de Nide est le point de départ de la correction. Les vues de comparaison utilisent des caméras fixes approchées, identiques avant et après. Cette anomalie de revêtement ne déclenchait pas l’alerte de collision.

## Navarre et les Innocents

La chaussée basse et la circulation piétonne haute se confondaient. Douze sections reprennent le tracé et le profil IGN sur environ 51 m. À Z −384, la chaussée descend à 5,25 m et la promenade à l’est passe à 9,16 m dans le repère du jeu. La trémie reçoit un soutènement, un garde-corps et un portail fermé. La voie souterraine au-delà de celui-ci reste hors du parcours. Les escalators voisins sont conservés.

Deux mesures supplémentaires sur la [voie 689291451](https://www.openstreetmap.org/way/689291451) franchissent le bord de la rampe et trouvent 70,3 et 53,4 cm de dénivelé transversal. Les variations dans l’axe atteignent seulement 2,4 et 1,8 cm. Le test vérifie les deux niveaux et la traversée longitudinale à 48 cm et à 1,80 m. Les 17 alertes actuelles de la place ne signalent aucun contact à 1,80 m.

Rue des Innocents, quinze arbres conservent leurs racines, avec une couronne remontée et un tronc physique. Un chemin pavé passe au sud de l’alignement. Sur l’ancien axe, 13 contacts disparaissent, quatre restent au droit de trois arbres et d’un détail. La rue Sainte-Opportune perd aussi un contact avec une branche. L’effet est contrôlé avec la coque sur la bande dégagée.

## Beaujolais et Deux Pavillons

Les [deux](https://www.openstreetmap.org/way/54058980) [tronçons](https://www.openstreetmap.org/way/54059007) du passage de Beaujolais et les [deux](https://www.openstreetmap.org/way/54046684) [tronçons](https://www.openstreetmap.org/way/54046942) des Deux Pavillons sont confrontés aux retours LiDAR et aux plans des façades du jeu. Une ouverture locale du bloc 13984 et une reprise du bloc partagé 14013 laissent passer la coque. Les retours de pierre suivent le biais des façades. Les plafonds, l’éclairage fixe et les vitrines sont une interprétation, sans commerce nominatif. Les deux passages ne reçoivent pas de nouveau défi.

Les deux sens sont testés à 0,50 m, 1,80 m et 2,52 m sur trois trajectoires chacun. Les murs et les plafonds bloquent le drone. Cinq anciens contacts disparaissent. Une mesure latérale à la sortie des Deux Pavillons continue de signaler le relief.

## Sources et limites

- © les contributeurs d’OpenStreetMap, ODbL 1.0. Extrait local du projet. Les axes et limites de trottoir ont été relevés dans le même repère que le moteur.
- [LiDAR HD IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0. Dalles 0651 et 0652, bandes 6862 et 6863. Altitude du jeu égale à l’altitude IGN69 diminuée de 26,90 m. Les retours au sol guident les profils. Le 95ᵉ percentile des retours autour des troncs guide la hauteur des arbres. Ni les sous-faces ni le décor des vitrines ne sont mesurés depuis le ciel.
- Références des entrées consultées le 26 décembre 2026 sur Wikimedia Commons, [Deux Pavillons, côté Beaujolais](https://commons.wikimedia.org/wiki/File:Passage_des_2_Pavillons_(Paris)._Entr%C3%A9e_Rue_de_Beaujolais.jpg) et [passage de Beaujolais](https://commons.wikimedia.org/wiki/File:Passage_de_Beaujolais_2181.jpg). Les notices portent les licences individuelles. Aucune photographie incorporée.

### Finition des passages

Les premières vues Vulkan des ouvertures ont montré du bitume et des lignes blanches entre les vitrines. Le [masque des seuils](../../tools/paris_seuils_sentier92.py) reprend également les deux axes de Palais-Royal jusqu’au bord de la rue. Les 169 pixels supplémentaires concernent deux tuiles. Avec le Sentier, la passe modifie 2 188 pixels sur huit tuiles. Les deux canaux qui codent les décalages demeurent identiques. Le [contrôle Python](../../tests/test_paris_sentier92.py) vérifie le côté piéton, la reprise de la chaussée et l’idempotence du traitement.
