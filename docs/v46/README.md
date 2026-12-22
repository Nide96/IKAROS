# IKAROS 0.21 · Circulation à Paris et Perth

[Ouvrir la comparaison interactive](circulation.html) dans un navigateur local. À 8,00 s, avance d’une image. La voiture de l’ancien tronçon de Perth revient de 111,98 m en un soixantième de seconde. La voiture du circuit fermé poursuit son virage. Ce schéma est calculé à partir des deux tracés de la carte. Les deux voitures sont distinctes et les échelles sont ajustées à chaque circuit.

En vol libre, choisis **Terrasse Est (3)** à Perth ou **Rivoli · Tuileries (17)** à Paris. Passe en caméra de poursuite, puis reviens en FPV en suivant un véhicule pour vérifier la continuité.

## Deux causes reproduites

Les anciens enregistrements IKS ramenaient les véhicules en début de ligne droite en une seule image. Sur 60 secondes simulées à 60 images/s, le contrôle des 542 voitures de Perth reproduit 4 938 sauts de plus d’un mètre. Le plus grand atteint 115,28 m. À Paris, les 1 268 anciens enregistrements produisent 8 488 sauts dans les profils qui les utilisaient encore. Le profil dynamique de Paris employait déjà les circuits fermés. Ces décomptes portent sur les cartes entières, y compris les rues hors champ.

Le niveau de détail réduit ramenait aussi la portée de 650 à 340 m. Le tableau compte les véhicules transmis au rendu à 11 secondes, depuis le même point de vue pour les trois niveaux. Les bâtiments peuvent en masquer une partie.

| Vue | Avant, réduit | Avant, normal | Après, réduit | Après, normal | Après, élevé |
| --- | ---: | ---: | ---: | ---: | ---: |
| Paris · Rivoli | 37 | 314 | 314 | 314 | 314 |
| Perth · Terrasse Est | 54 | 159 | 179 | 179 | 179 |

Le moteur adapte maintenant les détails du modèle et conserve la portée de 650 m. Les véhicules lointains se fondent progressivement dans le décor entre 520 et 650 m. Le motif de transparence reste fixe d’une image à l’autre. Les reflets emploient la même transition.

## Trajets et collisions

Les deux moteurs de rendu, le son, les phares et la physique lisent le réseau de circuits IKT. Les anciennes lignes droites restent dans les archives pour le relevé des rues et les tests. Les bateaux de la Seine gardent leurs propres circuits.

| Ville | Circuits | Véhicules en mouvement | Véhicules garés du réseau |
| --- | ---: | ---: | ---: |
| Paris | 821 | 8 789 | 4 565 |
| Perth | 2 872 | 15 435 | 0 |

À Perth, le [générateur](../../tools/perth_traffic.py) vérifie la largeur disponible, la hauteur du sol et le dégagement des virages. Il propose plusieurs variantes par axe. Le [calcul des horaires](../../tools/paris_traffic.py) conserve au plus une variante compatible avec les autres véhicules. Les 96 circuits ajoutés accueillent 536 voitures et fourgonnettes. Les 2 776 circuits précédents et leurs horaires sont conservés à l’octet près. Le fichier des trajets piétons est inchangé. Les six voitures d’écart avec l’ancien total correspondent à la capacité des circuits retenus. Certaines sections trop étroites ou encombrées restent sans trajet de remplacement.

La courbe cubique passe par chaque position enregistrée à 4 Hz. Sa dérivée donne la vitesse au contact. La carrosserie suit l’orientation moyenne des tronçons voisins pour éviter un coup de volant au milieu d’un virage court. L’index spatial englobe la courbe y compris lorsqu’elle déborde de la corde entre deux points.

Ces circuits restent une simulation locale. Ils ne reproduisent pas les feux, les priorités ni tous les sens de circulation réels. Les routes et la foule évoluent séparément.

## Contrôles sur processeur

À partir d’une compilation Release et des données du jeu, le test étendu suit chaque véhicule d’un échantillon à l’autre. Il contrôle sa présence, son modèle, sa progression, ses roues et la continuité de la vitesse au contact. Il compare aussi les positions et les modèles sur les trois niveaux de détail.

```sh
cmake --build build --parallel 5 --target gpu_traffic_test
build/gpu_traffic_test --sweep
```

| Réseau | Déplacements suivis | Maximum en 1/16 s | Écart maximal de vitesse autour d’un échantillon |
| --- | ---: | ---: | ---: |
| Paris | 1 124 992 | 55,3 cm | 0,00065 m/s |
| Perth | 1 975 680 | 58,6 cm | 0,00045 m/s |

À chaque point, le test compare les vitesses 10 microsecondes avant et après l’échantillon, sauf au démarrage. Sur les 3 100 672 déplacements, il retrouve une seule voiture du même modèle dans le mètre suivant. Le contrôle des carrosseries à 64 Hz couvre les huit secondes pendant lesquelles tous les emplacements du réseau défilent. Il ne relève aucun chevauchement aux instants sondés. Les véhicules gardent leur identité lorsqu’ils passent à l’emplacement suivant.

Un contrôle distinct à 16 Hz avec la [sonde de chaussée](../../tools/paris_traffic_probe.cpp) trouve un sol dégagé sous les 3 100 672 positions. L’écart maximal entre le centre théorique à 80 cm du sol et le centre interpolé atteint 4,81 cm à Perth et 8,36 cm à Paris. Ces contrôles échantillonnés ne garantissent pas la visibilité de chaque véhicule à tout instant depuis toute caméra.

## Vols de contrôle sur Radeon 780M

Une passe par trajet avant et après la modification, en Vulkan sous Wayland, profil Moyen dynamique, météo variable, TAA, MSAA 4× et limite à 60 images/s. La fenêtre mesure 1 920 × 1 200 pixels. Chaque mesure comprend 1 800 images et l’attente du limiteur. Les [résultats détaillés](vulkan.csv) donnent le nom du moteur et les échelles minimales de rendu.

| Trajet | Images/s avant | Images/s après | P99 après | Maximum avant | Maximum après |
| --- | ---: | ---: | ---: | ---: | ---: |
| Rivoli | 59,99 | 59,99 | 16,68 ms | 16,75 ms | 16,77 ms |
| Seine | 59,99 | 59,99 | 16,68 ms | 16,88 ms | 16,92 ms |
| Elizabeth Quay | 59,98 | 59,98 | 16,68 ms | 20,06 ms | 19,72 ms |
| Lac alpin | 59,99 | 59,99 | 16,69 ms | 16,69 ms | 16,79 ms |

Les quatre vols de la version corrigée conservent 100 % de résolution pour la scène et les reflets. Aucune des 7 200 images n’a dépassé 20,83 ms. À Perth, le temps de calcul a dépassé 16,67 ms sur trois images. Cette passe plafonnée à 60 images/s vérifie la tenue de la cible. Elle ne mesure pas le débit maximal.

Le [relais du ThinkPad](../v16/relais-780m.md) a vérifié la Radeon 780M au début et à la fin de chaque essai. Les demandes finales portent les identifiants `ad98d266c31a52c4d9cd60a7` pour Paris et `9b753f860b5e762ea4aa61af` pour Perth et le lac. Les programmes de rendu OpenGL ont été compilés et liés hors ligne. Seul Vulkan a fait l’objet de vols mesurés. La trace CPU de référence des 9 480 images freestyle reste identique octet par octet.
