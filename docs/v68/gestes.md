# IKAROS 0.23 · De la marche à la première gorgée

Sur la [dernière partie du trajet](navigation.md), le client se tourne vers la table, fait deux pas de côté et plie les genoux. Une fois assis, il regarde la tasse avant de saisir l’anse. La tasse reste sur la soucoupe pendant l’approche de la main. Le client la porte aux lèvres, incline le poignet puis la repose avant de lâcher l’anse. Quand il se lève, la tasse reste sur la table.

## Repères en vol

Les deux scènes utilisent la troisième table de la rangée en mode Soleil, par temps sec. Les instants viennent de l’horloge de simulation sur le premier trajet, sans intervention du drone. Un survol rapproché peut interrompre le geste.

| Mouvement | Paris, fontaine des Innocents | Perth, Elizabeth Quay |
|---|---:|---:|
| Début des pas de côté | 14,48 s | 10,40 s |
| Descente sur la chaise | 15,96 à 17,36 s | 11,88 à 13,28 s |
| Main sur l’anse | 19,15 s | 22,91 s |
| Tasse aux lèvres | 19,72 à 20,92 s | 23,49 à 24,68 s |
| Retour sur la soucoupe | 21,45 s | 25,22 s |
| Retour à la station debout | 36,65 à 38,05 s | 32,93 à 34,33 s |

## Essai avec ozz-animation

Le [générateur](../../tools/phase5_gestures.cpp) définit un squelette original de 15 articulations, du bassin aux chevilles et aux mains. Il crée quatre mouvements à partir de positions et de rotations écrites pour IKAROS. L’essai utilise les bibliothèques C++ de [Guillaume Blanc, ozz-animation 0.16.0](https://github.com/guillaumeblanc/ozz-animation/releases/tag/0.16.0), sous [licence MIT](https://github.com/guillaumeblanc/ozz-animation/blob/0.16.0/LICENSE.md). Il n’emploie aucune animation d’exemple.

Le générateur construit le squelette et les animations avec `SkeletonBuilder` et `AnimationBuilder`. Pour chaque mouvement, il demande 33 poses à `SamplingJob`, puis calcule les matrices des articulations avec `LocalToModelJob`. Il extrait quatre valeurs par pose dans les [courbes intégrées](../../src/gesture_curves.inc), soit 528 nombres en simple précision et 2 112 octets de données.

| Mouvement | Poses clés | Valeurs extraites |
|---|---:|---|
| Pied libre | 8 | Avancée, hauteur, inclinaison de la semelle et décalage latéral |
| Arrêt | 5 | Balancement résiduel du bras, rotation, inclinaison et avancée de la tête |
| Assise | 8 | Descente du bassin, avancée et inclinaison de la tête, flexion du bras |
| Gorgée | 10 | Position de la main sur trois axes et inclinaison du poignet |

**En jeu**, IKAROS [interpole les courbes](../../src/gesture.hpp) sur les deux cartes. La distance parcourue commande le pas et l’allure règle la transition vers l’arrêt. À mi-transition, le balancement du bras conserve 34 % de son amplitude initiale, contre 50 % avec l’ancien réglage. Le regard continue à tourner vers la destination. Les coureurs gardent leur foulée spécifique.

Les [calculs du jeu](../../src/street_motion.hpp) adaptent les appuis à la pente, règlent les deux pas latéraux sur les 84 cm d’accès au siège et compensent le recul du bassin de 14 cm pendant l’assise. Ils placent les coudes pour dégager le plateau. L’[orientation de la tête](../../src/gesture_pose.hpp) fournit le point de contact entre les lèvres et le bord de la tasse. Les pauses, la prise de l’anse, les réactions au drone et la reprise de la marche suivent l’horloge de la scène. Les [contacts](../../src/street_contacts.hpp) utilisent ces mêmes articulations. Les [tasses laissées sur la table](../../src/terrace.hpp) passent aux contacts du mobilier.

La préparation avec ozz se fait hors ligne. Le jeu compile et fonctionne avec les courbes fournies, sans bibliothèque ozz, téléchargement ni calcul du squelette ozz pendant le vol.

## Comparaison et contrôles sur processeur

Le [test des gestes](../../tests/gestures.cpp) compare la hauteur du pied libre à l’ancienne courbe sinusoïdale, sur 32 personnages, les deux jambes et 1 001 points par foulée. Le pic passe de 118 à 126,44 mm et l’écart maximal à phase égale atteint 26,09 mm. En appui à allure constante sur pente, la dérive mesurée reste inférieure à 0,001 mm. Sur 64 arrêts simulés, les pieds restent fixes pendant la pause. La transition est contrôlée à 120 Hz, avec au plus 3,02 mm de déplacement de la tête et 18,63 mm de la main droite entre deux poses dans le repère du corps.

Dans le test de la gorgée, l’ancien décalage fixe du poignet laissait 31,36 mm entre le point de référence des lèvres et le bord de la tasse à pleine extension. Avec le poignet incliné et la correction de portée, cet écart reste inférieur à 0,001 mm au sommet du geste. Il s’agit d’un alignement calculé dans le repère du personnage. Le test recherche aussi un véritable sommet du bord de la tasse sur le maillage proche.

Sur les terrasses, le test suit le client mobile pendant 120 s à 120 Hz dans chacune des quatre situations, soit **57 604 instants**, bornes comprises. Il couvre 19 passages latéraux, 11 assises et 8 levers. Certaines séquences se terminent pendant le séjour à table.

| Terrasse et temps | Dérive horizontale maximale du pied en appui latéral | Écart maximal de la cheville à son appui pendant l’assise | Marge minimale des sommets des bras au plateau |
|---|---:|---:|---:|
| Innocents, sec | 0,977 mm | 0,489 mm | 8,46 mm |
| Innocents, pluie | 0,492 mm | 0,489 mm | 14,78 mm |
| Elizabeth Quay, sec | 0,009 mm | 0,004 mm | 15,14 mm |
| Elizabeth Quay, pluie | 0,009 mm | 0,004 mm | 15,23 mm |

Le test vérifie qu’un pied au moins reste posé pendant les pas de côté. La marge calculée du talon près de la chaise dépasse 2,75 mm. Les mesures sur les bras portent sur les sommets des manches et des mains du modèle proche, face au cylindre du plateau. Elles ne couvrent pas toutes les intersections possibles entre triangles et accessoires.

Les [trois niveaux de détail](../../src/people_detail.hpp) conservent les articulations et simplifient les vêtements, le visage et la tasse avec la distance. Lors de la première gorgée en qualité haute, le [client et sa tasse](../../src/terrace_render.hpp), ombre comprise, totalisent 2 022 triangles à 3 m à Paris et 1 978 à Perth. À 32 m et 56 m, les deux scènes utilisent respectivement 268 et 148 triangles. Le contrôle des places libres compare les sommets de la tasse avant et après le lever aux trois distances. Ces nombres décrivent le maillage produit sur processeur. La cadence sur Radeon et l’aspect en vol demandent une vérification graphique distincte.

Le test relit aussi les 120 s de chaque situation au dixième de seconde, aux trois distances. Il compare le calcul séquentiel avec huit fils qui reprennent chaque lot en ordre inverse. Les **14 412 maillages** du client et de sa tasse donnent les mêmes positions, normales, couleurs, matériaux et indices. Cela représente 6 680 740 sommets et 11 633 584 triangles cumulés sur une lecture.

## Reproduire les contrôles

Avec les dépendances habituelles du jeu, depuis la racine du dépôt et après configuration du dossier de compilation.

~~~sh
cmake --build build --target gestures_test people_test phase6_test
ctest --test-dir build --output-on-failure -R '^(gestures|people|phase6)$'
~~~

Pour régénérer les courbes, le [script facultatif](../../tools/phase5_gestures.sh) utilise un compilateur C++20, CMake, Ninja, curl, tar et sha256sum. Au premier lancement, il récupère et vérifie l’archive officielle. Les exécutions suivantes réutilisent cette archive. Tout est construit dans `.work/phase5-023/gestes/`, sans installation système. Le script compare le fichier produit à l’exemplaire intégré et le laisse intact.

~~~sh
sh tools/phase5_gestures.sh
~~~

Deux générations locales avec GCC 16.2.1 ont donné un fichier identique octet pour octet. La révision amont correspond au [commit 6cbdc79](https://github.com/guillaumeblanc/ozz-animation/tree/6cbdc790123aa4731d82e255df187b3a8a808256).

| Fichier | SHA-256 |
|---|---|
| Archive amont 0.16.0 | `a7a34322344e9d839eaf637bbc463404c6aed3f52583dea95c856fea580c2693` |
| `src/gesture_curves.inc` | `c90fc742ddfcdcac5123b15a4c5169e98cb7de6e48b009ead994ac12c4594b04` |
