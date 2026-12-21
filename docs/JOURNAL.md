# Journal de développement • IKAROS 0.1.0

## 17 décembre 2026

**Audit.** ThinkPad P14s Gen 5 AMD 21ME000RFR, Ryzen 7 PRO 8840HS, CachyOS 7.3.9-2, Hyprland et Wayland. La machine expose 54 Gio de mémoire utilisable à Linux. La carte AMD utilise amdgpu et le panneau interne propose 1920 × 1200. Le contexte de développement masque /dev/dri, /dev/input, /dev/snd et le bus USB. Vulkan échoue ici à énumérer un GPU. Les essais graphiques utilisent Mesa llvmpipe. Aucun changement de système, aucune installation avec sudo.

**Implantation.** La session autorise le travail dans /data/tmp/IKAROS. Le clone de /data/drone pointait vers ce dépôt à la révision 32e6d09 au moment des essais. Le code est déplaçable. Il n’utilise aucun chemin absolu pour ses propres ressources. Les polices sont recherchées sur le système ou dans fonts/.

**Choix moteur.** Godot et SCons étaient absents. GCC 16.2.1, SDL3 3.4.22, GLM, Mesa 26.3.2, EGL, libepoxy, FreeType, libpng, Ninja, CMake et Blender étaient installés. Le moteur natif C++20 utilise OpenGL 3.3 avec une fenêtre SDL3 ou une surface EGL hors écran. Il est donc possible d’inspecter les mêmes shaders en mode logiciel. Le rendu Vulkan et l’édition de modèle Blender ne font pas partie de cette révision. La géométrie est construite en C++. Un port Windows demandera notamment d’adapter le chargement OpenGL, les polices et les outils d’export.

**Physique.** Les unités sont SI. Les axes monde sont X à droite, Y vertical et Z vers l’arrière au départ. Le modèle six degrés de liberté calcule les quatre régimes séparément, les moments des bras et le couple de réaction. Une inertie diagonale et un quaternion décrivent le solide. Les moteurs ont une réponse du premier ordre avec un ralentissement distinct. La boucle de taux emploie une dérivée filtrée sur la mesure et un gel de l’intégrale en saturation. Les contrôleurs d’attitude, d’altitude et de position s’ajoutent selon le mode. Le pas fixe de 1/480 s est alimenté par l’accumulateur du temps de trame. Les entrées sont lues à chaque trame. Une trame de plus de 200 ms est plafonnée afin de limiter les rattrapages. Il ne s’agit pas d’une boucle temps réel dédiée.

**Limites mécaniques.** Les paramètres initiaux sont des hypothèses pour un quadricoptère de 665 g et une batterie 6S de 1 350 mAh. Les coefficients du vent, de la traînée, du souffle en descente, de l’effet de sol et du modèle électrique sont empiriques. Au décollage, le modèle précharge le régime d’équilibre. Les collisions sont approximées par des volumes simples. Le choc arrête le vol et produit un indicateur de dommages. La réinitialisation remet les quatre moteurs à neuf. Les valeurs ne sont pas étalonnées sur un appareil physique. Avant toute comparaison Blackbox, synchroniser les horloges, l’ordre des moteurs, les conventions d’axes et les unités. Le CSV à 30 Hz est utile au débriefing. Il faudra exporter les sous-pas pour comparer les taux et vibrations rapides.

**Image et son.** Relief procédural à deux densités, 16 512 sapins instanciés sous forme de cartes croisées regroupées spatialement, ombres de végétation précalculées, brume de hauteur et reflets planaires rendus à définition réduite. Les normales de l’eau et le feuillage réagissent au temps et à la proximité du drone. Le ciel et les nappes de brume évoluent lentement. La brume est une approximation analytique. Les effets de poussière et une météo volumétrique complète restent à faire. La caméra FPV a une légère distorsion radiale. Le son stéréo mélange les quatre fréquences de passage de pales, le vent filtré et les impacts. Pas de spatialisation HRTF.

**Contrôles.** Le protocole expérimental des gâchettes reprend le format d’effet documenté par [le test officiel SDL](https://github.com/libsdl-org/SDL/blob/main/test/testcontroller.c). Seules les commandes de gâchettes sont activées dans ce rapport. Les vibrations standard dépendent du régime et du souffle. Elles ne constituent pas une reproduction du retour haptique audio haute définition. La détection physique USB et Bluetooth, les sticks, le gyroscope, le pavé, les vibrations, les gâchettes, le haut-parleur et la LED de la manette restent à tester sur le matériel. L’application n’adresse pas le haut-parleur de la DualSense directement.

**Régression corrigée.** Un vol témoin validait les trois anneaux tout en se retournant en lacet. Les captures FPV et d’approche ont révélé l’erreur. Le signe du correcteur de cap a été inversé et le produit scalaire du cap avec la direction du parcours est désormais vérifié pendant chaque vol de référence. Le cadrage, l’exposition du soleil, les ombres et le repère d’atterrissage ont été ajustés après inspection.

## Résultats

| Contrôle | Constat |
|---|---|
| Physique | Équilibre à 6,52142 N pour 665 g. Six vols automatiques terminés aux pas de 480 et 960 Hz, sous trois réglages de vent. |
| Vol témoin GPS | 28,2167 s simulées, 109,566 m parcourus, trois portes, vitesse verticale au contact de 0,545 m/s et 937 points. |
| École | 10 scénarios sur 10 terminés avec des consignes générées par les tests. La difficulté pour un pilote humain reste à évaluer. |
| Entrées et audio | Manette virtuelle SDL, quatre axes, extrémités, neutralisation, reconnexion, profil relu, signal stéréo fini et sans écrêtage sur l’extrait testé. |
| Fenêtre et écrans | Fenêtre SDL hors écran, événements synthétiques, changement de caméra, options, pause, vol libre et fin de vol. 16 captures EGL, dont les écrans de bilan et de collision. |
| Télémétrie | 848 échantillons du vol témoin, horodatage croissant, valeurs finies, CSV et JSON cohérents. |
| Mémoire | Les trois suites, la galerie et les événements SDL passent sous AddressSanitizer et UBSan avec la détection des fuites coupée. LeakSanitizer a échoué à initialiser son inspection des processus dans la session. Les fuites ne sont donc pas contrôlées. |
| Rendu logiciel | 362 trames, 13,610 FPS moyens, p95 de 79,042 ms sur llvmpipe en 1024 × 768, interne 870 × 652, profil équilibré, avant l’ajout de la vue d’atterrissage manuelle. |
| Radeon 780M | Aucune mesure GPU. La tenue de 60 FPS et la latence d’entrée sur le bureau Wayland restent à vérifier. |
| Film | 1 020 images, 1280 × 800, H.264 et AAC stéréo, 34 s. Export à cadence fixe et décodage intégral avec FFmpeg. |

Les sorties des tests, les temps de trame et le JSON de référence sont regroupés dans ce dossier. Le film est un export calculé. Son débit ne mesure pas celui du jeu.

## Architecture

- `world.hpp` définit le relief, les repères, la végétation et le vent.
- `sim.hpp` contient l’état mécanique, les contrôleurs, le mixage, les contacts et la commande de démonstration.
- `school.hpp` définit les objectifs et leur évaluation. `session.hpp` relie les pages, les commandes, les résultats et le replay.
- `mesh.hpp`, `render.hpp` et `shaders.hpp` construisent et affichent la scène.
- `radio.hpp` gère les contrôleurs SDL3. `sound.hpp` synthétise le son. `ui.hpp` et `screens.hpp` dessinent l’interface.
- `main.cpp` propose le lancement local, la galerie, le benchmark, le test SDL et l’export.

## 17 décembre 2026 • Compteur FPS

Nide a confirmé sur le ThinkPad que le compteur de la version 55ef1a0 apparaît après l’essai des touches de fonction. Les tests hors écran ont aussi révélé un cas distinct où SDL transmet le code physique F9 sans code logique. Ce cas est désormais pris en charge.

Le compteur agrandi affiche la cadence et le temps moyen par image sous la batterie. F9, F3, I, R3 et un clic sur FPS dans le menu commandent le même affichage. Les trois tests CTest et le test SDL hors écran sont passés. La comparaison des captures confirme qu’un appui maintenu laisse le compteur visible et qu’un second appui restaure l’image initiale. La commande R3 reste à vérifier sur la DualSense physique.

## 17 décembre 2026 • 0.2.0 Second Wind

Le moteur C++20, SDL3 et OpenGL accueille une boucle indépendante sur horloge monotone. Le fil dédié possède sa copie du vol et de l’exercice, avance par pas de 1/480 s et publie les échantillons de 30 Hz sous verrou. La boucle d’affichage conserve SDL, le son et les entrées. Après une suspension supérieure à 200 ms du fil de physique, son origine temporelle est recalée. La fréquence de consigne ne garantit aucune latence matérielle.

La masse nominale inclut un pack de 220 g. Le modèle thermique simplifié intègre la dissipation électrique et le refroidissement, et modifie la résistance et la capacité effective à froid. Les profils École, Freestyle, Racing et Cinéma modifient la masse, les vitesses, l’inertie et la motorisation. Une grille spatiale limite le coût des recherches dans la forêt. Le sillage des obstacles, les dégâts et le balourd sont empiriques. Les impacts terminent le vol. L’atelier peut conserver l’usure au prochain départ libre. Les contrôleurs restent à étalonner sur des données de vol physiques.

La Blackbox charge les paires CSV/JSON de la version précédente et écarte les données illisibles. Les positions interpolées permettent de repérer une erreur, de la revoir au ralenti, puis de générer un exercice de précision. Le conseiller déterministe reste disponible sans accès au service. Le client EXL3 utilise uniquement la boucle locale et demande Qwen4. Le service n’a pas répondu depuis l’environnement de développement. Les essais ont couvert le format des réponses, la sélection du modèle et le refus de leçons hors limites.

Le modèle IK04 généré avec Blender 5.3.1 assemble 70 objets et 19 700 triangles, hors hélices animées. L’atelier conserve ses réglages dans local/. La brume volumétrique utilise 7 ou 14 échantillons par rayon sur une cible au tiers de chaque dimension interne. Le profil Éco conserve la brume analytique. Le graphisme inclut un soleil mobile, les reflets spéculaires, le souffle, les brins d’herbe, les particules et la profondeur de champ en caméra cinéma. Les signaux DualSense combinent quatre régimes sur les deux canaux de vibration SDL, le souffle, les alertes et les impacts. Le matériel USB et Bluetooth, y compris les gâchettes, reste à contrôler.

La validation comporte quatre suites CTest, un test SDL hors écran, 20 captures et une relecture des cinq journaux historiques sans les modifier. Le lecteur a reproduit la sélection du meilleur vol manuel et la suggestion d’un exercice de centrage. Les essais ASan et UBSan n’ont signalé aucune erreur sur les parcours vérifiés. Le contrôle des fuites était désactivé. Les sorties sont conservées dans [v02](v02/README.md). La mesure de référence 0.2 en 1024 × 768 et 870 × 652 interne donne 357 trames, 13,610 FPS moyens et 10,995 FPS sur le 1 % le plus lent avec llvmpipe. Aucun benchmark de la Radeon 780M n’est disponible dans cet environnement.

### Contrôle sur le ThinkPad et transition plein écran

La capture du terminal CachyOS confirme la compilation de Second Wind, le pilote OpenGL radeonsi pour la Radeon 780M, Mesa 26.3.2 et la détection SDL3 de la DualSense en USB. SDL annonce le gyroscope, le pavé, les vibrations et la LED. La sensation des effets et les commandes réelles restent à évaluer.

Le premier essai matériel a renvoyé « Mesure interrompue, parcours incomplet » sans rapport. Le code annulait le test à la première perte de focus, y compris lors de la transition plein écran. Ce chemin est désormais couvert par le test SDL. Le benchmark attend le retour du focus puis recommence le parcours et vide les anciennes durées. Le vol manuel conserve sa pause. Les interruptions signalent leur cause, le nombre de trames, le temps de vol et les anneaux validés. Ce cas reproductible ne permet pas à lui seul d’identifier la cause du premier essai.

### Prise de commandes en démonstration

Le pilote a signalé un appui sur Croix sans effet visible. Le chemin standard fonctionnait avec une manette virtuelle. Un second chemin lit le front d’appui du bouton du bas si l’événement est absent. Le bandeau affiche désormais PILOTAGE MANUEL et les deux sticks. Le jeu indique quand le passage au neutre est requis. La mesure de performances a son propre titre et peut être abandonnée en vol pour piloter, sans sauver un benchmark incomplet.

Le contrôle SDL a reproduit la sélection de la démonstration, la prise de contrôle et le déplacement horizontal. Après suppression volontaire de l’événement, la lecture directe de l’état du bouton a réussi. Le résultat figure dans `v02/prise-en-main-virtuelle.txt`. La cause exacte du signalement initial reste indéterminée.

## 17 décembre 2026 • 0.2.1 • Val d’Or

À la suite du retour du pilote sur les 67 FPS de la révision précédente, priorité à la lecture des distances au ras du lac. Les crêtes portent maintenant des strates et une ombre de versant précalculée. La forêt utilise quatre motifs de conifères produits par le moteur. Les chalets avec leurs pontons, leurs éclairages et leurs collisions donnent deux repères latéraux sur le parcours. Le reflet du soleil est atténué, la surface du lac réagit au souffle du drone et les anneaux actifs se distinguent des anneaux à venir. Les plateformes ont reçu des joints, des rivets, une peinture usée et une ombre de proximité.

Le profil initial reste Équilibré. La lumière diffuse à partir des hautes lumières et les rayons de soleil supplémentaires sont réservés au profil Élevé. Le terrain est découpé en tuiles de 21 cellules par axe, filtrées séparément pour la vue directe et le miroir. Le premier passage logiciel a montré une régression. Le test de profondeur limite maintenant le calcul du ciel aux pixels libres et le plan du lac découpe les parties immergées. Les mesures et leurs conditions sont conservées dans `v021/`.

Le mode Photo gèle la simulation dédiée ou la relecture. Le pilote choisit le cadrage, la lumière et les éléments à conserver. Les fichiers PNG sont enregistrés sans interface. La reprise préserve l’heure du vol et la caméra initiale. Les tests ajoutés couvrent la géométrie, les collisions des deux chalets, le mode Photo, les commandes synthétiques SDL et le redémarrage de la physique.

Validation en rendu hors écran avec les trois profils, cinq suites CTest et 27 vues jusqu’à 1 920 × 1 200. La Radeon et la DualSense ne sont pas exposées ici. Aucun résultat de cette révision sur le matériel du pilote n’est déduit des mesures CPU.

## 17 décembre 2026 • 0.2.2 • Immersion

Un journal de 41,13 s se terminait par une descente de 0,81 m/s pour environ 0,01 m/s de déplacement horizontal. Le jeu enchaînait directement avec le bilan. Le régime au contact et la vitesse verticale sont maintenant conservés. Les anciens journaux utilisent le régime du dernier échantillon avant l’arrêt. La reconstitution ne réécrit aucun fichier d’origine.

La détection tient compte de l’inclinaison des patins, des disques et du châssis. Après coupure électrique, onze volumes partiellement mouillés fournissent forces et couples de traînée, poussée d’Archimède et amortissement. Les 1 056 pas à 480 Hz sont subdivisés lors des entrées rapides. La traînée ne peut plus réinjecter d’énergie par une impulsion excessive. La trajectoire reste accessible en lecture ralentie et aléatoire. Le modèle suppose un quad non étanche et un fond à la cote locale au point d’impact. Les coefficients, la perte du signal et le rendu des remous restent des approximations sans mesure sur drone réel.

La gerbe utilise un voile qui se fragmente et des gouttes balistiques. Des rides secondaires apparaissent à leur retour. Le lac déforme les reflets. La vue de poursuite reste émergée et la vue embarquée suit la lentille. Les commandes de vibration et le signal audio stéréo ont été vérifiés numériquement. Le ressenti sur manette et la restitution sur haut-parleurs restent à vérifier.

Essais sur Mesa llvmpipe hors écran. Les six suites CTest, dont 324 combinaisons d’impact, la navigation SDL et les 35 vues passent en Release et avec AddressSanitizer et UndefinedBehaviorSanitizer, détection des fuites désactivée. Le film de contrôle compare la reconstitution du vol à une plongée simulée de 7,77 m/s en descente et 7,31 m/s en déplacement horizontal. Aucun débit de la Radeon n’est extrapolé.

### Ombres et rives, profil Élevé

Le profil Élevé dispose de son propre programme OpenGL et d’une carte de profondeur de 2 048 × 1 024. La carte couvre les abords du parcours. Elle est régénérée lorsque la position solaire quantifiée ou la visibilité des anneaux change. Le reflet et la vue directe utilisent la même projection. Les ombres des arbres se basent sur leurs formes au repos. Les branches et rameaux sont projetés dans quatre textures de conifères, sans ajouter de triangles en vol. Le bois des stations reçoit un éclairage plus local autour des lanternes et des fenêtres.

Les commandes de profil et de benchmark acceptent une échelle en pourcentage. Le réglage Élevé à 85 % permet de comparer avec le profil Équilibré par défaut. Le réglage de l’utilisateur reste inchangé au lancement normal. Les captures 24 et 25 en 1 920 × 1 200 avant et après ajout des ombres sont identiques octet pour octet. La galerie montre aussi une réapparition des petites rides lorsque les gouttes reviennent à la surface. Les résultats, conditions de mesure et limites figurent dans `docs/v022/`.

## 17 décembre 2026 • 0.3.0 Swan River

Première carte géographique de vol libre. Le moteur conserve SDL3, OpenGL et sa boucle de simulation à 480 Hz. La scène HD de Perth est convertie hors ligne et chargée à la demande. Le pont, les bateaux, les arbres et les bâtiments ont des collisions sur le maillage. Le H est placé au sud de l’arche ouest. La démonstration suit les 37 balises et revient au départ en utilisant les quatre voies du contrôleur.

Le premier rendu simulait la ville jusque dans les reflets lointains. La séparation du sol et des bâtiments, le filtrage des petites structures et l’indexation des sommets ont réduit le travail à géométrie proche équivalente. Le ciel et les reflets restent actifs en Éco. Les mesures de ce profil sont répétées pour vérifier le seuil de 40 ms par image. Les résultats, le matériel réellement utilisé et les limites sont consignés dans [la fiche Perth](v03/README.md).

Les sept suites de tests passent. Les contrôles visuels portent sur le menu, la poursuite, la FPV, le passage sous le pont et les vues aériennes. Les trois parcours de référence sous vent simulé sont également passés avec les contrôles mémoire et comportement indéfini, hors détection des fuites. Les véhicules restent fixes et le secteur jouable est limité à un rayon de 1 km.

Les deux passages sur Radeon 780M en Équilibré à 85 % donnent une marge suffisante pour tester un profil plus riche. Le profil de Perth passe en Élevé à 100 % par défaut avec MSAA 4× si disponible, ombres de contact, lumière filtrée, eau plus détaillée, façades et arbres instanciés. La troisième série sur le matériel du pilote atteint 224,00 FPS hors synchronisation verticale, 117,44 FPS pour le 1 % bas et 17,594 ms pour la pire des 6 720 images. Le temps OpenGL moyen est de 3,545 ms. Les résultats concernent le parcours graphique de 30 secondes.

La capture témoin de préchauffage a révélé une transition tardive vers le plein écran sous Hyprland. Le chronométrage se réinitialisait déjà. La capture et les cinq vues sont maintenant renouvelées lors du changement de taille. Le jeu reste indépendant du téléchargement des données.

La touche U en Élevé permet de comparer le rendu natif au suréchantillonnage à 125 %. La route et les berges utilisent la couche centrale à sa résolution d’origine. Le pont, les façades et les arbres restent visibles plus loin dans le miroir. Les neuf images de la galerie ont été produites en 1 920 × 1 200 avec llvmpipe. Les sept vues de référence sont identiques octet pour octet après ajout de cette option. Les trois fichiers de carte sont reproductibles depuis les couches locales.

## 17 décembre 2026 • 0.3.1 Escales à Perth

Le drone peut se poser puis redécoller sur les surfaces dégagées de Perth. La simulation vérifie la pente, les quatre appuis, la vitesse, l’inclinaison et les obstacles à partir du maillage existant. Les escales conservent les balises, la batterie et le journal. Le H reste l’arrivée du huit.

Une caméra verticale indique la hauteur sous les patins et la qualité de l’approche. La caméra de poursuite reste au-dessus du sol une fois les moteurs arrêtés. Les toits reçoivent des joints et du grain. Les pelouses du profil Élevé reçoivent des brins animés par le vent et les hélices.

Les huit suites passent. Un vol continu de 792,85 m a relié le ponton, la pelouse, un toit à 188 m et le ponton par les quatre commandes de vol. Deux suites ont également passé les contrôles ASan et UBSan, hors détection des fuites. Les entrées ont été testées avec SDL virtuel et les images avec llvmpipe. Les [captures et résultats](v031/README.md) ne constituent pas une nouvelle mesure sur Radeon.

## 17 décembre 2026 • 0.5.0 Matériaux de Perth

Sur la zone de vol de 6 km de rayon introduite par la [0.4.0](v04/README.md), la touche Y compare les textures simples et détaillées. Huit matériaux générés pour IKAROS enrichissent les chaussées, les façades, les toits et la végétation. Le tracé routier local est estimé à partir de la carte existante. Les collisions conservent le maillage de la 0.4.0.

Les dix suites passent. Sur la traversée de 4,5 km en rendu logiciel à 849 × 530, la 0.4.0 atteint 15,69 FPS et la 0.5.0 atteint 14,43 FPS. La [fiche 0.5.0](v05/README.md) rassemble le comparatif, les mesures et la procédure pour mesurer la Radeon.

## 17 décembre 2026 • 0.6.0 Mode Sport

### Sport

Appuyer sur **B** ou **L1 + flèche haut** en vol manuel à Perth ou dans le Val d’Or. Le même raccourci ramène au GPS. La commande Sport limite l’inclinaison demandée à 58° environ. Elle compense la traînée dans la limite de la poussée disponible. Les moteurs, la batterie, le vent et les collisions continuent de déterminer le mouvement. Au neutre, le drone freine avant de fixer le point de stationnaire.

Le test `sport` part du stationnaire en air calme à 20 °C, applique sept secondes de commande avant maximale, puis mesure la distance horizontale maximale parcourue après six secondes au neutre. Les mesures proviennent du simulateur à 480 Hz, sans lissage clavier.

| Châssis | Vitesse GPS | Vitesse Sport | 0 à 60 km/h en Sport | Freinage en Sport |
|---|---:|---:|---:|---:|
| École | 27,9 km/h | 75,6 km/h | 1,63 s | 22,7 m |
| Freestyle | 36,3 km/h | 81,0 km/h | 1,63 s | 26,3 m |
| Racing | 41,7 km/h | 81,5 km/h | 1,65 s | 27,0 m |
| Cinéma | 19,4 km/h | 70,2 km/h | 1,60 s | 19,0 m |

La [vue FPV sur la Swan](v06/perth-sport-fpv.png) montre le profil École à 2,7 m au-dessus de l’eau. La caméra compense une partie du tangage et son champ vertical passe de 79° à 89° à grande vitesse. La couleur et les vibrations de la manette évoluent en Sport. Le test de posé utilise une manette SDL virtuelle et les captures utilisent llvmpipe. La Radeon et les sensations sur une DualSense physique restent à vérifier.

## 17 décembre 2026 • 0.7.0 Lumières de Perth

En profil Élevé, **L** ou **L1 + flèche gauche** fait défiler Soleil, Heure bleue et Classique. La Swan reflète le pont illuminé et les fenêtres des tours à la définition interne à partir de 100 %. Les vitrages, le métal et les zones humides des routes utilisent la profondeur de l’image pour refléter les objets visibles. Le Val d’Or bénéficie des reflets du lac et de la diffusion des hautes lumières.

Les [douze captures comparables](v07/comparatif.html) couvrent le pont, la Swan, les tours et une rue. Les [mesures et limites](v07/README.md) distinguent les trois éclairages sur deux parcours. Les essais utilisent le rendu logiciel de Mesa. Aucun chiffre de cette série ne mesure la Radeon.

### Film du challenge 04

Le 17 décembre 2026, le premier export de `./challenge.sh` sur le ThinkPad a utilisé le moteur OpenGL AMD Radeon 780M Graphics avec radeonsi. La prise de 26 secondes contient 1 560 images en 1 920 × 1 080 et une piste stéréo à 48 kHz. Les quatre plans proviennent de commandes scriptées avec la physique du simulateur à 480 Hz. En Sport, la vitesse horizontale maximale enregistrée atteint 75,6 km/h. Les 60 images/s indiquent la cadence de lecture du film. Le temps de rendu de chaque image est libre.

La visite **Du Val d’Or à Perth** dure 1 min 48 s. L’option `./challenge.sh --long` active la mise en scène dans `src/showcase.hpp` sans modifier le mode interactif. Les deux cadences de contrôle, 30 et 60 images/s, donnent le même résultat au slalom assisté avec trois anneaux franchis, un posé sur le ponton et 938 points. La Blackbox et les ralentis utilisent les données des vols simulés pour le film. Le rendu vérifie également le retournement en Acro, le contact avec l’eau et le posé sur le toit avant de valider la prise.

## 18 décembre 2026 · IKAROS 0.8.0 Paris

Ajout du secteur de la Seine dans le menu et de `--paris`. Six départs, 37 balises au pont d’Iéna et relecture des vols avec l’identifiant `paris-seine-v1`. La simulation à 480 Hz conserve les collisions sur les modèles détaillés quand le rendu change de niveau de détail. Les cartes de Perth et du Val d’Or restent disponibles.

Les douze suites CTest, le contrôle SDL et les trois galeries hors écran passent. Le circuit est bouclé en 59,91 à 60,82 s selon le vent. La mesure de rendu de 30 secondes a été vérifiée sur processeur avec llvmpipe. La Radeon et la manette physique ne sont pas exposées dans cette session. [Captures et procédure de mesure](v08/README.md).

## 18 décembre 2026 · IKAROS 0.9.0 Paris

Extension du disque de vol à 4 km de rayon et ajout de dix départs. Le point de référence des relectures reste celui de la 0.8. Les 24 nouveaux modèles de Codriver complètent les neuf modèles précédents. Les trois portes et les petites pyramides sont générées avec la carte. Les données municipales servent à planter les arbres et à placer les candélabres.

Le moteur recharge les dalles d’orthophoto et les masques routiers autour du drone. Les façades gagnent des balcons en relief, des vitrines et des ferronneries. L’éclairage public utilise les positions parisiennes. Les monuments à l’est de la Seine retrouvent leurs ombres. Le profil Élevé prend en charge les rayons de lumière à 125 %.

Les treize tests passent, dont la lecture complète des blocs et des deux jeux de dalles. Les 16 décollages et les trois essais du circuit d’Iéna sont validés. Les captures utilisent llvmpipe. Les performances sur la 780M restent à mesurer. [Comparatif à caméra fixe](v09/comparatif.html) · [Guide de vol](v09/README.md).

## 18 décembre 2026 · IKAROS 0.10.0 Paris

Les départs 17 à 19 desservent Rivoli, la rue du Louvre et Châtelet. Les images d’Immergis pour la Ville de Paris, via Panoramax IGN, habillent les étages de 58 immeubles. Les 181 arches reconstruites de Rivoli donnent accès à huit galeries. Les autres rues exploitent les matériaux, les dates et les étages disponibles dans les données IGN. Les autorisations de Paris Data aident à placer les devantures.

Le profil Élevé ajoute les ombres de proximité. Le moteur adapte les vitrages, les reflets et l’éclairage du soir aux photos. Le test graphique de Rivoli complète celui d’Iéna. Les 13 tests CTest passent, dont les 19 décollages, les collisions des arcades, les trois vols chronométrés et le contrôle des 72 projections. Le rendu de contrôle utilise Mesa llvmpipe. Les FPS de la Radeon restent à mesurer.

[Comparatif à caméra fixe](v10/comparatif.html) · [Guide des façades](v10/README.md) · [Crédits](../assets/paris/NOTICE.txt)

## 18 décembre 2026 · IKAROS 0.11.0 Paris

La fontaine de Varsovie retrouve ses bassins, les jeux d’eau traversables et les pelouses latérales. La projection des toits de Chaillot permet d’écarter 31 arbres et de réduire 14 couronnes qui traversaient les façades. À la Concorde, les modèles de l’obélisque et des deux fontaines remplacent les trois volumes d’immeubles parasites. Huit pavillons et leur statuaire simplifiée reprennent les emprises IGN.

Le Pont Neuf s’ouvre sur le terre-plein de l’île de la Cité. La nef de Saint-Louis rejoint le dôme des Invalides. Les escaliers du Sacré-Cœur et du palais Garnier sont dégagés. Les quais et le mémorial des Martyrs de la Déportation bénéficient d’un traitement de surface adapté.

La profondeur inversée, les ombres stabilisées et le filtrage des ferronneries et des feuilles réduisent les variations lors de petits déplacements. Les 13 tests passent, dont les 19 décollages, trois vols chronométrés et le décodage de 48 737 blocs. Les mesures d’image sous Mesa llvmpipe ne caractérisent pas les performances de la Radeon.

[Comparatif interactif](v11/comparatif.html) · [Méthode et résultats](v11/README.md) · [Crédits](../assets/paris/NOTICE.txt)

## 18 décembre 2026 · IKAROS 0.11.1

Les deux vues du Front de Seine retrouvées dans la Blackbox montrent pourquoi les tours se confondaient avec le ciel. Le reflet recouvrait les murs. Le rendu distingue désormais les panneaux, les baies vitrées et les pièces éclairées. Le quartier de Beaugrenelle retrouve notamment la façade rouge du Novotel, les terrasses et la passerelle vitrée de la rue Linois. Les façades sont procédurales et la hauteur de la passerelle reste estimée.

En vol libre, le drone freine aux limites de la carte et conserve son alimentation. L’école et le parcours initial gardent la batterie simulée. La descente de précision à la gâchette gauche reste disponible en Sport, avec des vitesses à plein débattement de +12 m/s en montée et −8 m/s en descente. Un essai en circuit a couvert 37,6 km en 30 minutes simulées sans coupure. La Blackbox a conservé les 20 dernières minutes.

[Comparatif à caméra fixe](v12/comparatif.html) · [Guide et mesures](v12/README.md) · [Crédits](../assets/paris/NOTICE.txt)

## 18 décembre 2026 · IKAROS 0.11.2

Sur les trois cartes, un choc qui met fin au vol déclenche 1,45 seconde de simulation à 480 Hz. La vitesse, la masse et l’angle du choc influencent le rebond et la rotation du drone. En FPV, les chocs violents fissurent la protection de l’objectif. Si le drone retombe dans l’eau pendant la séquence, la caméra garde le même cap et suit les 2,2 secondes d’immersion.

La Blackbox reconstitue la séquence des nouveaux vols à partir du premier contact. Le calcul du score et du temps de vol s’arrête à cet instant. Les anciens journaux restent lisibles. Les 14 tests passent, dont les contrôles du rebond, du raccord de caméra, de la relecture depuis le disque et de la reprise du vol.

[Extrait de 11,25 secondes avec les bruitages du jeu](v13/collisions.mp4). Le vol à Beaugrenelle est montré en FPV puis en vue extérieure avec un ralenti. Au Val d’Or, le drone percute un anneau avant de tomber dans le lac. Le rendu image par image utilise Mesa llvmpipe en 1 280 × 720 à 24 images/s. La cadence sur Radeon 780M reste à mesurer.

## 18 décembre 2026 · IKAROS 0.12.0

Le profil Xbox expérimental adapte les menus, les indications de vol et la relecture. Dans les réglages, on peut lire LT et RT, calibrer les sticks avec X et demander une vibration avec Y. RB ouvre le mode photo en vol, pendant une collision ou en relecture. La reprise du pilotage attend le retour des sticks et des gâchettes au neutre.

Les 15 suites CTest passent. Le test Xbox utilise des périphériques virtuels SDL correspondant aux Xbox 360, One et Series, puis une manette générique. Il vérifie les commandes, la vibration demandée au pilote, les changements de vue, la relecture et la déconnexion. Les captures utilisent Mesa llvmpipe. Les essais sur manette Xbox physique restent à faire.

[Menu](v14/menu.png) · [Réglages Xbox](v14/xbox.png) · [Crédits et licences](../CREDITS.md)

### Film des trois cartes

[`tour.sh`](../tour.sh) enregistre 18 séquences de jeu en deux minutes, avec cinq modes, une caméra embarquée et des reprises extérieures. Le journal de simulation pilote les ralentis et les bruitages. La façade, la reprise du choc, l’anneau et la Seine coïncident avec les accents de [Grieg](../CREDITS.md#musique-du-film-des-trois-cartes) à 104,25 s, 108,25 s, 112,25 s et 118,25 s.

La commande `./tour.sh --verifier` contrôle les trajectoires, le passage des portes, l’inversion en Acro, le posé et le redécollage, les contraintes de tête FPV à Paris et les contacts avec les obstacles et l’eau. La commande `./tour.sh --controle` vérifie la chaîne d’export à cadence réduite sur le moteur OpenGL disponible.

## 19 décembre 2026 · IKAROS 0.13.0-dev

Autour de Rivoli, des Tuileries, du Louvre et de Châtelet, 4 001 toitures reprennent les pentes issues de cinq dalles LiDAR HD de l’IGN. Le drone peut se poser sur les ailes basses dégagées. Les arcades et les cours restent ouvertes. La place Vendôme retrouve sa colonne et le marquage de Rivoli suit les neuf traversées relevées côté Tuileries.

Sur 115 323 points du secteur, l’écart médian entre la hauteur de collision et la grille IGN passe de 2,92 m à 0,22 m. Les relevés étant apparentés, le résultat mesure la cohérence de la reconstruction. Les 15 suites de tests passent. Les captures proviennent de Mesa llvmpipe. Les performances sur la Radeon 780M restent à mesurer.

[Comparatif interactif](v15/comparatif.html) · [Parcours et mesures](v15/README.md) · [Crédits](../assets/paris/NOTICE.txt)

## 20 décembre 2026 · IKAROS 0.14.0-dev

Le défi de Rivoli chronomètre trois secteurs sous les arcades. En vol libre sur les trois terrains, le nouvel onglet Pilotage Acro règle la caméra FPV, les gaz, la vitesse de rotation et la réponse de chaque axe. Depuis la pause, utilise K puis Tab, deux appuis sur R1 ou deux sur RB. Le jeu conserve les réglages par identifiant SDL et un profil séparé pour le clavier.

À Paris, le moteur prépare à l’avance les textures et la géométrie. Sur la Radeon 780M en 1 920 × 1 200, la première image de la tour Eiffel passe de 62,36 à 24,63 puis 13,56 ms en médiane. Sur les dernières passes, les moyennes médianes de Rivoli et de la Seine baissent respectivement de 2,3 % et de 1,5 % par rapport à la correction précédente. Le relais Codex a transmis la demande et récupéré les six rapports matériels.

Les 18 tests du jeu et les 11 tests du relais passent. Avec les réglages d’origine, les 38 400 pas de simulation comparés donnent les mêmes trajectoires et régimes moteur. La reconnexion des profils a été vérifiée sur des manettes SDL virtuelles.

Les bordures de chaussée et les marquages gagnent en précision à Paris. Les reflets ponctuels et les ombres sont plus stables à Paris et Perth. Sur six vues de contrôle, la proportion de pixels présentant des pics ou des creux de couleur passe de 0,237 % à 0,127 %. Les six vols de contrôle sur la Radeon 780M donnent 80,40 FPS à Rivoli et 97,22 FPS sur la Seine en médiane. Le test de bordure à 256 positions rejoint `verifier.sh`.

[Réglages et résultats](v16/README.md) · [Transition vers Eiffel](v16/transition-780m.html) · [Comparatif visuel](v16/comparatif.html) · [Routes et reflets](v16/voirie.html)

## 20 décembre 2026 · IKAROS 0.15.0-dev

En caméra FPV et qualité Élevé, Paris et Perth utilisent un anticrénelage temporel après le MSAA. Les bordures, le revêtement des rues et les joints de trottoir changent dans les deux villes. Paris reçoit aussi un traitement des vitrages, des joints de pierre et des ombres de proximité. Pour conserver ces traitements en désactivant le filtre temporel, lance `IKAROS_TAA=0 ./jouer.sh --rivoli`.

Sur 11 séquences hors écran à 672 × 378, les pics et creux de couleur diminuent de 54,6 % avec une baisse de 2,9 % du contraste local. Les six vols de contrôle sur la Radeon 780M donnent 77,65 FPS à Rivoli et 95,76 FPS sur la Seine en médiane. Le 1 % bas à Rivoli tombe à 57,32 FPS.

[Comparaison interactive](v19/comparatif.html) · [Mesures, limites et reproduction](v19/README.md)

## 20 décembre 2026 · IKAROS 0.15.1-dev

Révision du Panthéon, du Dôme des Invalides, de la façade ouest de Notre-Dame et du Sacré-Cœur. Contrôle du calage sur les grilles IGN et des collisions dans les galeries du Panthéon. En qualité Élevé à 100 %, l’anticrénelage temporel couvre désormais la Poursuite à Paris et Perth en excluant le drone et les hélices.

Devant le Panthéon, la fréquence des pics et creux de couleur diminue de 53,0 % sur la séquence de contrôle hors écran. Les parcours FPV de la 780M donnent 73,00 FPS à Rivoli et 89,53 FPS sur la Seine, en retrait de 6,0 % et 6,5 %. Le test ne mesure pas le débit en Poursuite.

[Comparaison interactive](v20/comparatif.html) · [Sources, mesures et limites](v20/README.md)

## 20 décembre 2026 · IKAROS 0.16.0-dev

Paris reçoit trois monuments retravaillés, le Louvre, le Palais Garnier et la Conciergerie. Les contrôles couvrent les passages Sully et Richelieu. Un fil CPU prépare les animations des piétons, les véhicules, les vedettes touristiques et les précipitations. F5 ou L1 + Bas sur DualSense et LB + Bas sur Xbox changent la météo. Les piétons sont décoratifs et la météo ne modifie pas la physique de vol.

Le test paris_life vérifie 19 723 positions de marche et les 14 circuits sur la Seine. Les six passages FPV par temps dégagé sur la Radeon 780M donnent 67,94 FPS à Rivoli et 85,28 FPS sur la Seine, en baisse de 6,9 % et 4,8 % par rapport à la 0.15.1. À Rivoli, 23,7 % des images dépassent le budget de 16,67 ms. Le débit graphique sous la pluie et la neige reste à mesurer.

[Galerie interactive](v21/paris.html) · [Données, contrôles et crédits](v21/README.md) · [Mesures Radeon](v21/mesures-780m.csv)

## 20 décembre 2026 · IKAROS 0.17.0-dev · SDL GPU

Le lanceur accepte `--sdl-gpu` en première position pour compiler et exécuter un second programme FPV sur Vulkan. Le jeu par défaut reste en OpenGL. Les deux programmes partagent les trajectoires, la physique de vol, les cartes, les profils Acro et les matériaux. Les shaders du nouveau programme sont compilés en SPIR-V. Les ressources et leurs licences restent inchangées.

Le premier test sur le ThinkPad a rencontré une fenêtre de 956 × 1 161 sous Wayland et s’est arrêté avant le chronométrage. La demande de plein écran intervient désormais après la première présentation. Le contrôle refuse toute taille différente de 1 920 × 1 200. Les rapports Vulkan restent séparés de ceux d’OpenGL.

La 780M a produit les quatre mêmes captures avant et après réduction de la zone de reflet. Sur trois passages par trajet, les médianes atteignent 62,08 FPS à Rivoli et 85,05 FPS sur la Seine. À Rivoli, 33,9 % des intervalles dépassent encore 16,67 ms. La priorité est de mesurer séparément le coût GPU des façades et du reflet, puis de rétablir le filtrage temporel avant d’envisager un changement de moteur par défaut.

[Essayer la variante et voir les captures](v22/README.md) · [Données de la Radeon](v22/mesures-780m.csv) · [Intervalles par seconde](v22/par-seconde.csv)

## 20 décembre 2026 · IKAROS 0.17.1-dev · Paris dynamique

Le profil `./jouer.sh --sdl-gpu --medium --rivoli` limite le jeu à 60 FPS. Il adapte les détails du trafic, des piétons, des oiseaux, des ombres et des précipitations à la durée du rendu. Le filtre temporel est actif au démarrage. Le trafic continue après un atterrissage et pendant les animations d’impact. Les pas de vol restent à 480 Hz.

Sur le ThinkPad sous Wayland, les deux parcours donnent 59,99 FPS en médiane avec le filtre temporel, le MSAA 4× et un cycle météo complet en 30 secondes. Les trois premières mesures de la transition vers la tour Eiffel dépassaient 20,83 ms. Après préchargement des dalles sur GPU et ajout des ombres de contact des véhicules, la médiane de cette image passe de 22,18 à 18,64 ms. Aucune des 10 800 images finales ne dépasse 20,83 ms. Les résultats concernent les parcours automatiques à Paris.

[Guide et captures](v23/README.md) · [Données par passage](v23/mesures-780m.csv) · [Temps par seconde](v23/temps.svg)

## 20 décembre 2026 · IKAROS 0.17.1-dev · Noël à Paris

Avec `./jouer.sh --vulkan --noel --rivoli`, la démo commence à l’heure bleue sous la neige. Le profil moyen parisien ajoute 821 circuits, 8 789 véhicules en circulation, 4 565 en stationnement et 104 guirlandes. À Rivoli, 58 cyclistes et 53 promeneurs supplémentaires suivent la piste et le trottoir du jardin. **F6** masque les décorations. **Entrée** permet de piloter.

Le calcul hors ligne reprend le cache BD TOPO® © IGN et les collisions de la carte. Sur 15 206 tronçons examinés, 6 132 ont leur milieu à 5 m ou moins d’un trajet, contre 963 auparavant. Le stationnement est exclu de ce décompte. Les routes sans retour ou sans dégagement suffisant peuvent rester vides.

Les 32 tests du jeu et les 19 tests du relais et des rapports passent. Lors des trois passages par parcours sous Vulkan sur la Radeon 780M, les médianes atteignent 59,85 FPS à Rivoli et 59,98 FPS sur la Seine. Aucun des 10 792 intervalles ne dépasse 20,83 ms. Le profil moyen utilise le cycle météo de jour, avec MSAA 4× et filtre temporel. Les captures de Noël sont prises après la mesure.

[Guide et vues du jeu](v24/README.md) · [Carte comparative](v24/paris.svg) · [Mesures](v24/mesures-780m.csv)

## 20 décembre 2026 · Bastille

Les marches de la colonne de Juillet étaient enfouies dans le sol. Le socle
suit désormais le niveau du parvis indépendamment de l’Opéra. Le Génie de la
Liberté reçoit une dorure. Les volumes des ateliers sud et des terrasses est
ont été repris dans les deux niveaux de détail. Les contrôles portent sur la
géométrie et les collisions, sans nouvelle mesure de performances.

[Comparaison à caméra fixe](v24/bastille.webp) · [Données et limites](v24/bastille.md)

## 20 décembre 2026 · Paris à Noël et Sacré-Cœur

À Montmartre, lancer `./jouer.sh --vulkan --noel --paris 15`. La façade, le porche, les marches, les dômes et le campanile ont été revus dans les deux niveaux de détail. Les trois entrées du portique restent ouvertes. Le circuit piéton s’écarte de 85 cm des marches. Sur 3 780 points communs du modèle, l’écart absolu moyen de hauteur avec les données IGN passe de 1,882 à 1,544 m.

Les 24 sapins, 3 690 guirlandes supplémentaires et 10 552 étoiles sur les lampadaires sont visibles en profil dynamique Vulkan. F6 coupe aussi la lueur au sol, les éclairages de fête des bâtiments et les motifs lumineux dans les fenêtres. L’inventaire est associé à la carte par une empreinte des positions des lampadaires. Les 32 tests du jeu, les 19 tests du relais et la validation SPIR-V passent.

Le relais de la Radeon 780M mesure désormais trois passages sous la neige à l’heure bleue, en dehors du chronométrage habituel sur la Seine. [Vues du jeu et résultats](v25/README.md) · [Carte](v25/illuminations.svg) · [Sacré-Cœur avant et après](v25/sacre-coeur.webp).

## 20 décembre 2026 · Arbres de Paris sous Vulkan

Les feuillus reçoivent des troncs effilés, des branches animées et un feuillage ajouré. Les rameaux restent visibles sous la neige. Les 24 sapins de Noël ont des branches étagées et des pointes irrégulières. Les collisions restent celles de la carte d’origine.

La lecture des genres latins de Paris Data corrige l’attribution des platanes, marronniers et tilleuls. Les trois vues de contrôle aux Tuileries et sur les Champs-Élysées complètent le parcours de la Seine. [Comparaison et bilan sur la Radeon 780M](v26/README.md).

## 20 décembre 2026 · Perth et le Val d’Or sous Vulkan

La [variante SDL3 GPU](v27/README.md) couvre maintenant les trois cartes et 27 départs. Perth ajoute une traversée du centre après le huit, les passants du quai, les mouettes, le ferry, les voiliers, les illuminations et les feuillus ajourés. Lors de l’essai initial, la première trame après la coupe en ville passe de 38,75 à 23,07 ms grâce au préchargement des quartiers et des huit dalles de chaussée.

Le Val d’Or dispose de deux pontons, d’un slalom en vol libre, de sapins à trois niveaux de détail et d’une météo avec pluie et neige. Le vent agit sur les manches à air et la fumée. Les 36 tests CPU et les 21 tests du relais passent. [Mesures sur Radeon 780M](v27/mesures-780m.csv).

## 20 décembre 2026 · Vol au ras de l’eau

Le [souffle des hélices](v28/README.md) perturbe les reflets de la Seine, de la Swan River et du lac. Le régime, la hauteur, le vent, la vitesse et l’inclinaison modulent les rides. OpenGL et Vulkan partagent le même calcul. La version Vulkan gagne une caméra verticale sur les trois cartes, accessible avec **V**, **L1 + Triangle** ou **LB + Y**.

Le contrôle matériel isole les reflets à 55 cm, vérifie la vue verticale à 1,15 m et mesure séparément 150 images de descente par carte. Les [temps de rendu](v28/survols-780m.csv) concernent le profil Moyen sur la Radeon 780M.

## 20 décembre 2026 · Identité sonore

Le [mixage dynamique](v29/README.md) réunit les bruits de vol, les sons de proximité et les 19 premières mesures du prélude en do majeur BWV 846/1 de Bach, adaptées pour piano électrique. Les deux moteurs proposent **Maj + M**, **L1 + R3** ou **LB + RS** pour régler la musique. Le [scénario d’écoute](v29/IKAROS.mp3) traverse le Val d’Or, Perth et Paris. La partition et les ressources sont indiquées dans les [crédits](../CREDITS.md).

## 20 décembre 2026 · Collisions avec la circulation

Le drone peut heurter les passants et les cyclistes, y compris les promeneurs de Perth lorsque leur couche est active. Les hélices peuvent toucher un parapluie ouvert. Les voitures en mouvement déclenchent aussi un choc lorsque le drone est posé. Le départ 18, rue du Louvre, a été décalé de quatre mètres vers l’est pour libérer la voie. Le trafic reste figé en pause. Le chronomètre de vol exclut les arrêts au sol.

Le ferry, les voiliers, les kayaks et la bouée suivent les mêmes positions dans le rendu et la physique. Les volumes sont approximatifs. Les deux coques du ferry sont séparées. La vitesse relative intervient dans les dégâts, le son, la vibration et le rebond. Seul le drone réagit au choc. Les trajets de démonstration et les oiseaux restent hors du calcul.

La Blackbox OpenGL conserve l’horloge de la circulation et la météo par échantillon urbain, ainsi que la vitesse de l’obstacle au contact. Les anciens journaux restent lisibles. Voir les [contrôles des contacts](../tests/actor_contacts.cpp) et de la [relecture](../tests/actor_replay.cpp).

## 20 décembre 2026 · Musique de survol et de pilotage sportif

La boucle de piano du BWV 846 a quitté le jeu. [Huit adaptations électroniques](v29/IKAROS-Selection.mp3) se répartissent entre le survol et le pilotage Sport ou Acro. La sélection suit le mode après trois secondes, indépendamment de la caméra. **Maj + N**, **L1 + L3** et **LB + LS** permettent de passer à la piste suivante en vol. [Écouter les transitions et les sons de vol](v29/IKAROS-Vol.mp3).

Les huit interprétations isolées durent au total 23 min 43, réverbérations comprises. Après ajustement des gains, leur niveau intégré mesuré à 48 kHz avec le filtre EBU R128 de FFmpeg est compris entre −22,1 et −21,9 LUFS avant le mixage adaptatif. Le contrôle utilise le rendu audio sur CPU. Les [crédits](../CREDITS.md) précisent les éditions et les transcriptions des partitions.

## 20 décembre 2026 · Lanceur bilingue

Le [nouveau lanceur](v32/README.md) s’ouvre avec `./jouer.sh`. Six onglets regroupent la préparation du vol, l’affichage, l’environnement, l’audio, les commandes et les outils. Les vues de Paris, Perth et du Val d’Or viennent du jeu. La session se ferme et rend la main au lanceur quand le pilote revient au menu.

La langue française ou anglaise suit le vol et les outils. Le moteur, les options de départ et les réglages audio sont mémorisés dans `local/launcher.cfg`. Les démonstrations, les tests de performances et les exports lancés directement restent indépendants. La préécoute de 15 secondes est facultative.

Le lanceur pouvait s’arrêter avec `Window framebuffer support not available` quand SDL ne fournissait pas de surface de fenêtre accessible directement. Le processeur prépare désormais l’image et SDL l’affiche à l’aide d’une texture. La commande `./jouer.sh --menu --check-display` teste le menu sans lancer de vol ni enregistrer de réglages. Le test de régression reproduit la panne sur CPU avec un pilote SDL factice.

## 20 décembre 2026 · Retour au vol, circulation et reflets

Le lanceur applique le plein écran dès la création de la fenêtre, y compris au retour d’un vol. F11 permet de changer de mode d’affichage. En vol Vulkan démarré par le lanceur, Échap met en pause ou reprend le vol. B pendant la pause revient au lanceur.

À Perth, 2 776 circuits de véhicules et 3 200 parcours piétons complètent les environs du quai. Les quartiers extérieurs gagnent des arbres détaillés et le Val d’Or des conifères dont les branches s’affinent à l’approche du drone. Les deux moteurs filtrent les reflets. Vulkan réutilise aussi une courte séquence d’images en tenant compte du déplacement de la caméra au-dessus de l’eau.

La [galerie et les mesures](v34/README.md) regroupent les cinq quartiers autour des départs secondaires, le lac et quatre parcours Vulkan sur la Radeon 780M. La comparaison de stabilité porte sur le filtre temporel activé et désactivé dans la même version.

## 20 décembre 2026 · Caméras en vol sous Vulkan

La [comparaison des caméras](v35/README.md) montre le même instant en poursuite et en cinéma sur chaque parcours. Le lanceur permet de choisir les quatre vues sur les trois cartes. En vol libre et en démo, C, Triangle ou Y fait défiler les vues principales. V, L1 + Triangle ou LB + Y ouvre la verticale puis rend la caméra précédente. Le choix reste indépendant du mode de pilotage.

Les deux moteurs partagent le calcul de la position des caméras et les mouvements après un choc. Vulkan dessine le châssis et les hélices dans les vues extérieures. Lors d’un changement de vue, il écarte les images de l’ancienne caméra du filtre temporel. Un vol Vulkan lancé depuis le menu mémorise la caméra en se fermant. Le lancement direct et les mesures de performances laissent les préférences intactes.

## 20 décembre 2026 · Vulkan 0.18 et campagne Radeon 780M

Le rendu Moyen anticipe les blocs de ville, prépare les ombres des changements de plan et soumet le reflet avant la vue principale. Le filtre temporel suit les véhicules proches. Une surcharge persistante réduit d’abord les reflets, puis la scène, en conservant les instruments natifs.

Le [bilan des quatre trajets et des seize vues](v36/README.md) réunit une référence et trois passages sur la Radeon 780M. Les vols FPV comptent trois images au-dessus de 20,83 ms sur 21 600. Deux séquences distinctes au lac montrent des ralentissements en Poursuite et en Cinéma, absents du troisième passage et du contrôle complémentaire. Le rapport HTML de `tools/campagne_780m.py` affiche les captures, les courbes et le pire intervalle de chaque vue.

## 20 décembre 2026 · IKAROS 0.19.0-dev et sélection automatique

Sur PC, le [lanceur bilingue](v32/README.md) propose Auto avec Vulkan Moyen dynamique. Le premier lancement sur Steam Deck conserve OpenGL en plein écran. Les anciens profils gardent leur sélection manuelle. Le moteur prévu apparaît sur le bouton de décollage. Les profils Balade, Sport, Acro et Démo préparent le vol sans le lancer. Le jeu mémorise le dernier départ libre de chaque carte.

Le mode Auto ouvre le défi Rivoli, le parcours du lac et les outils avec OpenGL. Quand Vulkan ne démarre pas, le lanceur essaie OpenGL une fois. Le processus Vulkan signale un échec de démarrage avant la première image par le code 75. Un exécutable manquant ou une erreur du chargeur peuvent aussi déclencher le secours. Le lanceur ne redémarre jamais une partie sur une sortie normale, un signal ou une erreur en plein vol. Les sélections manuelles et les mesures de performances restent strictes.

Le test `launch_startup` provoque un échec du pilote vidéo avec les vrais exécutables sans accéder au GPU. Le test `menu_window` vérifie les arguments et l’ordre des processus avec des exécutables de test, une manette virtuelle et une fenêtre SDL factice. Les captures du lanceur sont produites en mémoire sur CPU.

Le relais du ThinkPad a validé un passage Vulkan RADV par trajet en 1 920 × 1 200 sous Wayland sur la Radeon 780M, en profil Moyen limité à 60 FPS. Les [vols FPV](v37/vols-780m.csv) comptent une seule image au-delà de 20,83 ms sur 7 200, à Perth. Les [quatre caméras par trajet](v37/cameras-780m.csv) restent sous ce seuil sur 4 800 images. Les intervalles entre images incluent l’attente du limiteur. Le contrôle ultérieur du départ 17 dans le menu ne change aucun des deux exécutables de vol.

### 0.19.0-rc.1 · Préversion Linux du 20 décembre 2026

L’AppImage et le Flatpak ouvrent le lanceur bilingue. Sur PC, le mode Auto essaie Vulkan en premier et bascule sur OpenGL si le démarrage échoue avant la première image. Sur Steam Deck, le premier lancement privilégie OpenGL. Les deux moteurs restent accessibles manuellement.

En vol Vulkan, Échap met en pause. B au clavier, Carré sur DualSense ou X sur Xbox permettent alors de revenir aux paramètres. L’onglet Audio propose de couper la musique indépendamment des bruitages. Les outils de mesure reconnaissent aussi les rapports archivés de la 0.19.0-dev.

### 0.20.0-dev · Physique Acro du 21 décembre 2026

En vol libre Acro, chaque rotor contribue au freinage, au moment de lacet et à l’effet de sol. Le [bilan des essais](v38/README.md) décrit les contrôles avec RotorPy et libfpv ainsi que les six vols TII Racing. Sur les trois vols réservés au contrôle, l’erreur d’accélération dans le plan des hélices passe de 0,955 à 0,544 m/s² en moyenne par vol (RMSE). Ce résultat porte sur la traînée. La réponse aux manches reste à évaluer en vol.

Les autres modes conservent leur comportement. Le réglage `acro_aero = 0` rétablit aussi la physique 0.19 en Acro. Les contrôles de cette étape ont tourné sur processeur, sans mesure graphique.

### 0.20.0-dev · Phase 2 du vol libre Acro · 21 décembre 2026

Le [contrôleur de phase 2](v39/README.md) compense une partie du couple de lacet dû à la traînée des rotors. Sur six vols TII réservés au contrôle, la moyenne par vol de l’erreur de vitesse de rotation passe de 20,39 à 9,06°/s. Le pic de lacet baisse dans les 216 essais de roulis en translation. Il augmente dans 23 des 72 essais démarrant du stationnaire, de 0,77°/s au maximum.

Le contrôleur est actif en vol libre Acro. Les deux courbes TII restent facultatives. Dans `flight.cfg`, laisser `acro_tii = 0` pour garder son profil et choisir `acro_pid = 0` pour retrouver le contrôleur de phase 1. Les tests de cette étape sont des simulations sur processeur.

### 0.20.0-dev · Phase 3 du vol libre Acro · 21 décembre 2026

Les [moteurs et la poussée](v40/README.md) réagissent à la variation commune des gaz et à la vitesse de l’air à chaque hélice. Sur neuf vols TII de contrôle, l’erreur moyenne d’accélération axiale passe de 3,138 à 1,533 m/s² face à l’accéléromètre et de 3,209 à 2,060 m/s² face à la trajectoire optique. Ces enregistrements donnent une estimation de la réponse collective. Le régime réel des moteurs reste inconnu.

La précision progresse surtout à grande vitesse. L’erreur de suivi des rotations passe de 9,49 à 9,59°/s. Les PID et le sillage en descente restent inchangés. Dans `flight.cfg`, `acro_drive = 0` retrouve la phase 2. La comparaison des 115 200 pas donne des états identiques avec cette option. Les essais ont été effectués sur processeur.

### 0.20.0-dev · Essais Acro sur Radeon 780M · 21 décembre 2026

Le [nouveau parcours FPV](v41/README.md) rejoue cinq figures avec les commandes de vol, à 480 Hz, dans les deux phases et sur les trois cartes. Les 18 720 images mesurées sous Vulkan concordent avec les états de référence sur processeur. En Moyen, les douze intervalles de plus de 20,83 ms arrivent aux mêmes instants du flip parisien, dans les deux phases.

Le slalom rapide commence à 4,50 m au-dessus du lac. Il se termine à 13,32 m en phase 3 et 4,21 m en phase 2. Le test isolé relie l’écart à la portance en translation. Les enregistrements TII ne couvrent pas les conditions de départ à plat à cette vitesse. Les réglages du jeu restent inchangés.

### 0.20.0-dev · Phase 4, portance et flips à Paris · 21 décembre 2026

La [phase 4](v42/README.md) limite progressivement le supplément de portance à 20 % de la poussée statique de chaque rotor. Au lac, à 18 m/s et à gaz centrés, le drone prend 5,33 m en trois secondes contre 8,82 m en phase 3. Les erreurs sur l’accélération axiale diminuent de 15,2 % pour l’accéléromètre et de 4,8 % pour la trajectoire optique entre 16 et 20 m/s dans le plan des hélices. Les vols TII ne couvrent pas ce départ à plat. L’erreur moyenne sur les neuf vols, les reprises en descente et le pire cas de lacet en roulis augmentent. Le réglage `acro_lift = 0` restaure la physique de phase 3.

À Paris, le profil Vulkan Moyen adapte la végétation, le maillage lointain et la définition interne pendant les flips rapides en FPV Acro. Sur la Radeon 780M, à physique et caméra identiques, les deux séries de flips témoins passent de 11 images au-dessus de 20,83 ms sur 480 à aucune. Le maximum passe de 29,32 à 20,61 ms. Les [mesures](v42/vols.csv) ont été effectuées sur texture Vulkan à 1 920 × 1 200, le jeu n’ayant pas reçu le focus en plein écran. La fluidité de la présentation et la latence des commandes restent à vérifier.

### 0.20.0-dev · Phase 5, sillage en descente et lacet en tonneau · 21 décembre 2026

En [Acro libre](v43/README.md), le sillage se forme et se dissipe avec une constante de 40 ms. Sur 8 830 échantillons de descente rapide des trois vols TII de contrôle concernés, l’erreur d’accélération axiale baisse de 2,36 % face à l’accéléromètre et de 0,44 % face à la trajectoire optique. Dans les passages à sillage marqué, l’erreur optique augmente de 2,76 %. Les descentes presque à plat restent peu représentées.

Le contrôleur utilise le régime simulé de chaque rotor et prolonge brièvement l’amortissement du tangage au freinage. Sur 96 tonneaux simulés, le pic médian de lacet passe de 4,09 à 3,02°/s. Sur 560 instants de roulis rapide à manche de lacet proche du centre, l’écart au gyroscope TII baisse de 6,03 %. La moyenne sur les trois axes augmente de 0,009°/s. Mettre `acro_wash` et `acro_roll` à 0 dans `flight.cfg` reproduit les 115 200 états de phase 4.

Le [parcours de sept figures](v43/vols.csv) ajoute une descente verticale et un tonneau gauche à gaz réduits. Sur la Radeon 780M, en Vulkan hors écran à 1 920 × 1 200, les 12 960 images de phase 5 restent sous 20,83 ms. Le profil Moyen atteint 59,98 à 59,99 FPS par carte. Les 8 dépassements parmi les 26 400 images mesurées concernent exclusivement les flips témoins de phase 4 sans adaptation graphique à Paris. La présentation et la latence des commandes restent à vérifier.
