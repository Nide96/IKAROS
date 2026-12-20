# Paris en mouvement

**IKAROS 0.16.0-dev · 20 décembre 2026** · [Galerie interactive](paris.html) · [Calage sur 33 sites](calage.csv) · [Mesures CPU](cpu.csv)

![Une vedette sur la Seine, les parapluies de Notre-Dame, Garnier sous la neige et la cour Napoléon.](paris.webp)

## Un tour de Paris

Depuis la racine du jeu, lance `./jouer.sh --paris 2 100 12`. Le drone démarre à Notre-Dame en qualité Élevé, à 100 % de la résolution. Pour changer le temps en vol, en photo ou en relecture, appuie sur **F5**, **L1 + Bas** sur DualSense ou **LB + Bas** sur Xbox. Utilise la croix directionnelle pour Bas. En qualité Élevé, **L** change l’éclairage indépendamment.

| Appuis depuis le lancement | Temps | À regarder |
| ---: | --- | --- |
| 0 | Dégagé | Les pas et les ombres sur le parvis, le sillage des vedettes depuis le quai. |
| 1 | Pluie | Les parapluies et les reflets dans les flaques. |
| 2 | Neige | Les flocons en virage, les toitures et la différence entre les arcades et la chaussée. |
| 3 | Variable | Un cycle de trois minutes alterne soleil, averse, éclaircie, neige et retour au sec. |

Un quatrième appui revient au temps dégagé. Le cycle variable suit l’heure de la simulation. La météo est visuelle, sans effet sur la portance, le pilotage ou les collisions. Le blanchiment suit les précipitations sans accumulation persistante. Les choix météo manuels ne sont pas enregistrés dans la Blackbox. La relecture garde le réglage courant.

Remplace le dernier nombre de la commande par **10** pour le Louvre, **11** pour le Pont Neuf et la Conciergerie, **14** pour le Palais Garnier ou **17** pour Rivoli. Au Louvre, vise l’axe des passages Sully et Richelieu à environ 12 m au-dessus de la Seine. Les piliers et la voûte restent solides.

Ouvre [paris.html](paris.html) localement dans un navigateur. Les 21 vues contiennent 68 captures du jeu en 896 × 504, dont dix comparaisons à caméra fixe. Choisis la météo, déplace le séparateur avant/après, avance image par image ou zoome sur un détail. Les boucles sont des suites de captures à cadence réglable. Les images proviennent du rendu fonctionnel hors écran sur CPU, sans mesure de performances graphiques.

## Qui bouge et comment

- **181 piétons** suivent 21 circuits dans neuf secteurs, de Rivoli et des Tuileries au Sacré-Cœur. Les jambes, les bras et le buste s’animent. Manteaux, bonnets, sacs et parapluies varient selon le personnage et le temps. La version actuelle détecte les contacts avec les piétons en pilotage manuel. Pendant le contre-la-montre, les douze promeneurs sous les arcades de Rivoli laissent la piste libre.
- **1 268 véhicules routiers** reprennent les voies existantes. Berlines, compactes, taxis et utilitaires ont des roues qui tournent, des vitrages, des phares et des feux de freinage. Leur vitesse varie. Les véhicules reviennent au début des tronçons, parfois à vue. Ils ne négocient pas encore les priorités aux carrefours.
- **14 bateaux de promenade** bouclent leurs trajets par des demi-tours de 14 m de rayon. Les coques de 23 m portent une cabine vitrée, des sièges, des passagers et des garde-corps. Le moteur dessine les sillages proches. Les collisions du drone avec les automobiles et les bateaux utilisent la même horloge que leur animation et des volumes simplifiés.

Le [calcul de la scène](../../src/paris_life.hpp) s’exécute sur un fil CPU pendant que le moteur prépare les secteurs et les ombres. Le dessin et les reflets partagent le résultat. Un objet distant demande moins de triangles. La ville continue à vivre avant le décollage. La Blackbox conserve ce décalage d’horloge pour le trafic.

Le moteur place les précipitations en coordonnées 3D autour de la caméra. En qualité Élevé, il évalue jusqu’à 7 500 trajectoires de pluie ou 4 600 de neige par image. Une [carte de hauteur locale](../../src/paris_animation.hpp) de 512 × 512 couvre 80 m de côté. Elle se recale après 18 m de déplacement pour masquer les précipitations sous les toits, les ponts et les galeries. Les objets mobiles ne font pas écran. Les bords de toiture et les abris lointains restent approximatifs.

## Trois monuments

Les valeurs sont les erreurs absolues moyennes de hauteur sur les cellules de 1 m couvertes à la fois par l’ancienne et la nouvelle géométrie. Les grilles IGN de terrain et de hauteur ont servi au calage et au contrôle. Cette comparaison porte sur l’enveloppe supérieure. Elle ne mesure pas la fidélité des façades, des sculptures ni des emprises qui ont changé.

| Site | Mailles communes | 0.15.1 | 0.16.0 | Principales retouches |
| --- | ---: | ---: | ---: | --- |
| [Palais Garnier](../../tools/paris_garnier.py) | 9 943 | 10,94 m | 1,48 m | Sept arcades, loggia, bustes et dorures, rotondes, coupole en cuivre et cage de scène. |
| [Louvre](../../tools/paris_louvre.py) | 24 939 | 5,58 m | 2,27 m | Pavillons, cour Napoléon, Cour Carrée, verrières, couverture de la cour Visconti, horloge et passages. La pyramide existante est conservée. |
| [Conciergerie](../../tools/paris_conciergerie.py) | 3 658 | 5,19 m | 2,86 m | Façade sur la Seine, tours, lucarnes, cadran et raccord au quai. Les volumes secondaires côté cour restent simplifiés. |

Les hauteurs des tours d’Argent et de César sont particulièrement incertaines dans les relevés. Les photos et les emprises complètent les lacunes. Au Louvre, [la correction de Richelieu](../../src/paris_richelieu.hpp) remonte le bas de quatre triangles d’un ancien bloc au-dessus de la voûte, avant le dessin et la détection des collisions. Les trente autres sites du [tableau](calage.csv) conservent leurs résultats.

### Données et photos de référence

Les modèles Codriver et les données de carte conservent leurs licences. Voir la [notice de Paris](../../assets/paris/NOTICE.txt) et les [crédits du projet](../../CREDITS.md). Les emprises, routes, limites du fleuve, hauteurs et vues aériennes utilisent la BD TOPO®, le LiDAR HD et la BD ORTHO® © IGN, Licence Ouverte 2.0. Les personnes et véhicules sont des modèles procéduraux créés pour IKAROS. Les éléments sculptés sont interprétés. Les photographies suivantes ont servi de références visuelles, sans incorporation dans le jeu.

- Garnier · [Opéra national de Paris](https://www.operadeparis.fr/actualites/restauration-de-la-facade-principale-du-palais-garnier) et [vue de la façade](https://commons.wikimedia.org/wiki/File:Facade_opera_Garnier.jpg).
- Louvre · [Cour Napoléon](https://www.louvre.fr/decouvrir/le-palais/une-pyramide-pour-symbole), [cour Puget](https://musee.louvre.fr/decouvrir/les-parcours-de-visite/a-la-decouverte-de-l-aile-richelieu/la-cour-puget), [cour Visconti](https://www.louvre.fr/decouvrir/le-palais/a-la-decouverte-des-arts-de-l-islam) et [pavillon de l’Horloge](https://commons.wikimedia.org/wiki/Category:Pavillon_de_l%27Horloge_%28Louvre%29).
- Conciergerie · [Dossier du Centre des monuments nationaux](https://www.paris-conciergerie.fr/var/cmn_inter/storage/original/application/95c3320bf406ea057d5c8174ae7c7a29.pdf), [vue de Jean-Christophe Ballot](https://www.paris-pantheon.fr/enseignants/college/parcours-croise-le-parcours-laicite) et [repères sur les tours du palais de la Cité](https://www.larousse.fr/encyclopedie/divers/palais_de_Justice_de_Paris/183482).

## Coût CPU de l’animation

Sur le Ryzen 7 PRO 8840HS du ThinkPad, la [sonde](../../tools/paris_cpu.cpp) répète un vol de 60 m à Rivoli en qualité Élevé. Chaque série comprend 24 positions de chauffe puis 720 positions à 1/60 s de temps simulé. Le chronomètre mesure l’envoi au fil de calcul, la préparation des objets et l’attente du résultat, sans dessiner la scène. Ces temps ne s’ajoutent pas intégralement au temps d’image puisque les calculs se chevauchent en jeu.

| Météo | Médiane | P95 | P99 | Particules préparées en moyenne |
| --- | ---: | ---: | ---: | ---: |
| Dégagé | 0,208 ms | 0,229 ms | 0,314 ms | 0 |
| Pluie | 0,425 ms | 0,448 ms | 0,468 ms | 1 946 |
| Neige | 0,445 ms | 0,466 ms | 0,480 ms | 1 186 |

Les [données en microsecondes](cpu.csv) distinguent les préréglages 0, 1 et 2 dans cet ordre. Les décomptes moyens sont arrondis à l’entier inférieur. Les coûts de rendu de la pluie et de la neige restent à mesurer sur la Radeon.

## Refaire les contrôles

Le test [paris_life](../../tests/paris_life.cpp) échantillonne les marches tous les 12 cm et les trajets des vedettes tous les mètres. Il vérifie le dégagement des cabines, les contacts des véhicules, les passages du Louvre, les cycles météo et la synchronisation du trafic en relecture. Le contrôle des piétons compare leur hauteur au sol du jeu sur 19 723 positions. L’écart maximal atteint 1,54 cm. Ce contrôle ne mesure pas l’altitude réelle des trottoirs.

Depuis la racine des sources, avec les dépendances de compilation installées, les commandes suivantes vérifient le jeu puis produisent les captures fonctionnelles dans `captures/`. Les fichiers [cameras.txt](cameras.txt) et [ambiances.txt](ambiances.txt) fixent les cadrages, l’éclairage et les instants de vol. Les comparaisons de monuments demandent aussi la carte de la version précédente.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4 --target all paris_visual
ctest --test-dir build --output-on-failure
python3 -B -m unittest discover -s tests -p test_codex_780m.py
(
    export EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=true
    build/paris_visual temporal 672 2
    build/paris_visual roadmask 672 2
    build/paris_visual tiles 672 2
    build/paris_visual relief 896 2 docs/v21/cameras.txt
    build/paris_visual vie 896 2 docs/v21/ambiances.txt
)
```

Pour isoler le travail CPU sans ouvrir de contexte graphique, compiler la sonde séparément.

```sh
g++ -std=c++20 -O3 -Isrc tools/paris_cpu.cpp -o build/paris_cpu \
    $(pkg-config --libs --cflags sdl3 json-c zlib libturbojpeg epoxy) -pthread
build/paris_cpu
```

Avec les données sources IGN de la génération et une copie de l’ancienne carte, lancer `python3 tools/paris_monument_check.py ancien/seine.ikp --output calage.csv` pour comparer les hauteurs. Les données de génération ne sont pas nécessaires pour jouer.

## Radeon 780M du ThinkPad

Le [relais local](../v16/relais-780m.md) a exécuté trois passages de 30 secondes par parcours FPV, sous Wayland. Dans les six rapports du 20 décembre, le contexte utilisé par le jeu indique AMD Radeon 780M Graphics et radeonsi. Même réglage que pour la [version précédente](../v20/mesures-780m.csv), en qualité Élevé à 1 920 × 1 200, échelle fixe 100 %, Soleil, temps dégagé, MSAA 4×, anticrénelage temporel actif et VSync coupée.

| Parcours | FPS en 0.15.1 | FPS en 0.16.0 | Évolution | 1 % bas | P99 | Images au-delà de 16,67 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Rivoli | 73,00 | 67,94 | −6,9 % | 50,71 FPS | 18,77 ms | 1 455 sur 6 147 (23,7 %) |
| Seine | 89,53 | 85,28 | −4,8 % | 56,40 FPS | 16,49 ms | 61 sur 7 661 (0,8 %) |

Les débits et les P99 sont les médianes de trois passages. Les nombres d’images cumulent les trois passages. Sur les 13 808 images, aucune ne dépasse 33,33 ms. La plus lente atteint 29,13 ms. La première vue de la tour Eiffel prend 15,38 ms en médiane. À Rivoli, la cadence reste irrégulière sur un écran 60 Hz. Le recul mesure l’ensemble de la révision, sans isoler le poids de chaque ajout. Les parcours ne couvrent ni la pluie ni la neige.

Les [six relevés](mesures-780m.csv) identifient les CSV et leurs rapports dans `runs/`. Pour relancer la campagne, consulte le [guide du relais Radeon 780M](../v16/relais-780m.md).
