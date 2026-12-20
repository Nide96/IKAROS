# Paris à hauteur de drone

**IKAROS 0.15.1-dev · 20 décembre 2026** · [Comparer 15 vues](comparatif.html) · [Données de calage](calage.csv) · [Stabilité des images](stabilite.csv) · [Mesures Radeon](mesures-780m.csv)

![À gauche, le Panthéon avant la révision. À droite, la même vue après correction du portique, du dôme et du rendu.](pantheon.webp)

## Refaire le vol

Depuis les sources, lance `./jouer.sh --paris 2 100 13`. Le jeu démarre au Panthéon en qualité Élevé à 100 %. Sélectionne **Poursuite** avec C, Triangle ou Y sur Xbox. Utilise B pour Sport. Regarde les bords du fronton, les marches, les nervures du dôme et les fenêtres en te décalant lentement. Pour garder la nouvelle géométrie et couper uniquement le filtre temporel, relance avec `IKAROS_TAA=0 ./jouer.sh --paris 2 100 13`.

Le dernier nombre désigne le point de départ. Remplace 13 par 6 pour les Invalides, 12 pour Notre-Dame ou 15 pour le Sacré-Cœur. Le comparatif HTML s’ouvre localement dans un navigateur. Il embarque 38 captures WebP. Les deux volets de la première vue se déplacent ensemble avec le bouton Lecture. Les autres vues permettent de comparer les détails sous un angle fixe.

## Quatre monuments

| Départ | Travail réalisé | Référence visuelle |
| --- | --- | --- |
| [13 · Panthéon](../../tools/paris_pantheon.py) | Plan en croix grecque, portique de 22 colonnes, 11 marches, portes de bronze, inscription et relief du fronton. Galerie circulaire de 32 colonnes, coupole nervurée, lanterne et croix. | [Centre des monuments nationaux, dossier enseignant](https://www.paris-pantheon.fr/enseignants/ressources-pedagogiques/documents/dossier-enseignant-le-pantheon) |
| [6 · Invalides](../../tools/paris_dome.py) | Axe et diamètre de la coupole, façade sud, contreforts, douze nervures dorées, lanterne et flèche. La nef de Saint-Louis est conservée. | [Musée de l’Armée, église royale](https://www.musee-armee.fr/fileadmin/user_upload/Documents/Support-Visite-Fiches-Presentation/MA_fp-eglise-royale.pdf) |
| [12 · Notre-Dame](../../tools/paris_cathedrale.py) | Hauteurs des deux tours, baies, rosace, trois portails et 28 niches de la galerie des rois, en façade ouest. La flèche est conservée. | [Plans de la cathédrale](https://www.notredamedeparis.fr/comprendre/architecture/plans/) et [façade ouest](https://www.friendsofnotredamedeparis.org/cathedral/artifacts/west-facade/) |
| [15 · Sacré-Cœur](../../tools/paris_sacre_coeur.py) | Dôme central, quatre petites coupoles, campanile et façade à trois arcades. | Visite de la basilique, [façade](https://www.sacre-coeur-montmartre.com/decouvrir/patrimoine-et-art-sacre/lentree-et-sa-facade/) et [dôme](https://www.sacre-coeur-montmartre.com/decouvrir/patrimoine-et-art-sacre/le-dome/) |

Les maillages proches et distants partagent les grands volumes. La géométrie détaillée sert aux contacts. Les tests de collision laissent le passage libre dans l’allée du portique et détectent une colonne, la croix et la lanterne des Invalides. Les sculptures, ornements et matériaux sont interprétés. Aucune photographie institutionnelle n’est incluse dans le jeu.

Les données de calage viennent des grilles MNT et MNH du LiDAR HD à 1 m et de la BD ORTHO à 50 cm, © IGN, Licence Ouverte 2.0. Les modèles et données d’origine conservent leurs licences, détaillées dans la [notice de Paris](../../assets/paris/NOTICE.txt).

## Comment lire les écarts

Pour chaque maille commune aux deux versions, on compare le point le plus haut du modèle à la hauteur IGN. L’écart moyen ci-dessous est la moyenne des écarts absolus. La colonne « médiane » indique l’écart sous lequel se situe la moitié des points après correction.

| Site | Mailles communes | Avant | Après | Médiane après |
| --- | ---: | ---: | ---: | ---: |
| Panthéon | 6 106 | 5,90 m | 1,94 m | 0,90 m |
| Invalides | 5 002 | 10,36 m | 1,72 m | 0,77 m |
| Sacré-Cœur | 3 422 | 9,97 m | 1,71 m | 1,04 m |
| Notre-Dame | 5 491 | 6,30 m | 5,23 m | 3,26 m |

Les mêmes données servent au calage et au contrôle. Ce test mesure l’enveloppe supérieure sur les emprises communes. Il ne valide ni les façades verticales ni les zones qui ont changé d’emprise. Au Panthéon, la surface projetée passe de 8 681 à 6 524 m². À Notre-Dame le relevé couvre le chantier. Les voûtes, la nef et le chevet restent à affiner. Le [tableau des 33 sites](calage.csv) permet de repérer les 29 autres dont les mesures restent inchangées.

## Scintillement en Poursuite

Sur le Panthéon, la première correction porte sur la géométrie des marches, des corniches et du fronton. Deux faces superposées peuvent alterner à l’écran quand la caméra bouge. Le [contrôle de coplanarité](../../tools/paris_coplanar.py) compte les paires de triangles dont tous les sommets se trouvent à moins de 0,8 mm du plan opposé et dont le recouvrement projeté dépasse 0,03 m². La projection suit l’axe local dominant de la normale du premier triangle. Le [décompte](recouvrements.csv) passe de 686 paires à 0 sur le modèle détaillé du Panthéon, faces cachées comprises. Des recouvrements plus petits restent possibles.

Le [filtre temporel](../../src/temporal.hpp) fonctionne désormais en Poursuite et en FPV à Paris et Perth lorsque le MSAA et les ombres de contact sont actifs. Le moteur réserve les positions actuelle et précédente du drone, hélices comprises. Il reprend uniquement l’image courante dans cette zone avec une transition de 2 à 10 pixels autour du masque. Il efface l’historique au changement de caméra. Le grain des matériaux des monuments s’atténue avec la distance.

### Essai reproductible devant le Panthéon

Cinq positions espacées de 2 cm, en Sport et Poursuite à 76,5 m au-dessus de la Seine. L’heure, les véhicules et les rotors sont figés pour isoler le mouvement de caméra. Une sixième image répète la dernière position. Les images sont rendues sur CPU avec Mesa llvmpipe à 880 × 495. Les mesures portent sur les PNG avant compression pour la galerie.

| Variante | Pics et creux | Gradient de luminance | Pixels modifiés à l’arrêt |
| --- | ---: | ---: | ---: |
| 0.15.0, ancienne scène | 0,07821 % | 5,609 | 0 |
| 0.15.1, filtre coupé | 0,08265 % | 5,849 | 0 |
| 0.15.1, filtre actif | 0,03673 % | 5,709 | 0 |

Sur les trois images intermédiaires, on compte les pixels dont au moins un canal dépasse de plus de 10 niveaux sur 255 les deux valeurs voisines, vers le haut ou vers le bas. Les variations monotones sont ignorées. L’indicateur baisse de **53,0 %** par rapport à la version précédente et de **55,6 %** à géométrie identique. À géométrie identique, le gradient de luminance diminue de 2,4 %. Les silhouettes très fines peuvent aussi être comptées. Ce test court ne mesure ni tous les scintillements de la carte, ni les performances GPU.

## Reproduire les vérifications

Pour les tests graphiques fonctionnels ci-dessous, le rendu logiciel est volontaire. Le programme écrit ses captures dans `captures/`. Conserver les séries dans des dossiers séparés avant de relancer le même test. Les [14 positions de caméra](cameras.txt) sont exprimées dans le repère du jeu.

```sh
cmake --build build --parallel --target all paris_visual
ctest --test-dir build --output-on-failure
python3 -B -m unittest discover -s tests -p test_codex_780m.py
(
    export EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=true
    build/paris_visual temporal 672 2
    build/paris_visual poursuite 880 2
    build/paris_visual relief 880 2 docs/v20/cameras.txt
)
```

Pour isoler l’effet du filtre, refaire la série Poursuite avec `IKAROS_TAA=0`. La comparaison historique utilise la trajectoire de la nouvelle sonde sur l’ancienne scène sans filtre en Poursuite. Pour répéter le contrôle géométrique, conserver l’ancien fichier IKP2 et les sources de génération de Paris, y compris les métadonnées et les dalles IGN.

```sh
python3 tools/paris_stability.py avant apres --poursuite sans_filtre stabilite.csv
python3 tools/paris_coplanar.py ancien/seine.ikp assets/paris/seine.ikp
python3 tools/paris_monument_check.py ancien/seine.ikp --output calage.csv
```

## Radeon 780M

Le relais du ThinkPad a exécuté trois passages par trajet. Les six rapports indiquent AMD Radeon 780M Graphics, radeonsi et Wayland, à 1 920 × 1 200 en qualité Élevé, Soleil, MSAA 4× et VSync désactivée. Le filtre temporel était actif. Les valeurs sont les médianes de chaque série. Les [résultats détaillés](mesures-780m.csv) identifient les CSV du dossier local `runs/`.

| Parcours FPV | FPS en 0.15.0 | FPS en 0.15.1 | 1 % bas en 0.15.1 | P99 en 0.15.1 | Temps OpenGL moyen, avant puis après |
| --- | ---: | ---: | ---: | ---: | ---: |
| Rivoli | 77,65 | 73,00 | 52,85 | 17,55 ms | 11,48 puis 11,42 ms |
| Seine | 95,76 | 89,53 | 57,03 | 16,02 ms | 9,07 puis 8,97 ms |

Le débit médian baisse de 6,0 % à Rivoli et de 6,5 % sur la Seine par rapport à la [série précédente](../v19/mesures-780m.csv). Les temps OpenGL restent proches. Ces mesures successives ne permettent pas d’isoler la cause de la baisse. Sur 14 624 images, aucune n’a dépassé 33,33 ms. À Rivoli, 403 images sur 6 558 ont dépassé le budget de 16,67 ms et sur la Seine, 48 sur 8 066. Les deux parcours servent au suivi des performances en FPV. Ils ne mesurent pas la Poursuite devant le Panthéon.
