# IKAROS 0.23 · Feuille de route des phases 4 à 10

**Version locale du 25 décembre 2026.** Les dix phases sont réunies pour les essais de jeu. Le [bilan de fluidité](../v67/regularite.md) conserve les alertes qui justifient un nouveau contrôle. Le retour après une partie manuelle guidera les retouches du lanceur avant toute publication.

L’objectif visuel reste celui des références du Mont-Saint-Michel. En vol rasant, on doit distinguer le relief des joints, la profondeur des vitrines et les objets à l’ombre. À l’arrêt, on doit pouvoir observer la rue pendant deux minutes sans voir tout le quartier répéter le même geste.

## Où en est le plan initial ?

| Phase | Déjà dans le jeu | Suite retenue |
|---|---|---|
| 1 · Mémoire | [72 façades en BC7 et géométrie réordonnée à Paris](../v64/README.md) | Conserver les détails des monuments et le repli sans cache. |
| 2 · Matières | [Pierre, bois, verre et pavés à Rivoli](../v65/README.md) | Vérifier les motifs fins en mouvement avant extension. |
| 3 · Quartiers | [1 079 implantations](mobilier.md), [469 vitrines](vitrines.md), [18 promenades](promenades.md), [échanges quai–rame](voyageurs.md) et [1 350 approches SUMO](sumo.md) | Le traitement de la lumière par surface prévu à l’origine en phase 3 passe au premier essai de la phase 4. |
| **4 · Lumière et commerces** | [Éclairage local dans quatre zones, 181 vitrines de Rivoli, raccords des piliers et reflets parisiens](../v67/README.md) | Conserver les dix repères pour contrôler la régularité des vols lors des prochaines extensions. |
| **5 · Passants** | [Trois sorties de quai, six circuits de groupes, un livreur et quatre accès aux terrasses](../v68/README.md) avec gestes et contacts partagés. | Raccorder les traversées aux carrefours de la phase 6. |
| **6 · Circulation** | Des simulations par paires de voitures ont fourni des courbes de vitesse pour des approches indépendantes. | Relier des carrefours et mettre les véhicules, les feux et les traversées à la même heure. |
| **7 · Lumière** | [Éclairage, reflets, horizon et profils Extrême à 110, 125 ou 150 %](../v70/README.md) | Comparer ces réglages selon le type de pilotage et le temps de rendu disponible. |
| **8 · Défis** | [Cinq défis urbains avec médailles, records et fantômes partageables](../v71/README.md) | Affiner les chronos de référence en conditions de jeu. |
| **9 · Pilotage et stabilité** | [Courses sous Vulkan, transitions des décors, feuillages et eau](../v72/README.md) | Conserver les traces des vols de deux minutes et les comparer aux essais manuels. |
| **10 · Quartiers et départs** | [200 lieux de référence à Paris, matières à Paris et Perth, animations et 51 aperçus](../v73/README.md) | Relever les points de vue qui méritent une reprise au sol ou en rase-mottes. |

## Phase 4 · De la pierre au verre

Le [plan de travail initial](phase-4.md) conserve les témoins de la phase 3. Les résultats détaillent le [traitement des vitrines](../v67/matieres.md), le [calcul de la lumière diffuse sur le Ryzen](../v67/cuisson.md) et les [contrôles de fluidité](../v67/fluidite.md). Les ombres des passants, vélos et voitures restent dynamiques.

**Bilan intermédiaire.** Les quatre vols FPV ont conservé la pleine définition. Le [contrôle de la Seine](../v67/README.md#comparaison-ciblée-sur-la-seine) mesure une baisse de 6,8 % du travail médian en phase 4. Les pauses de 40 à 50 ms de la première séance ont disparu dès le témoin instrumenté. Les traces séparent désormais la préparation, la soumission et l’attente. Reprendre le diagnostic uniquement si ces pauses reviennent.

## Phase 5 · Des passants qui vont quelque part

**Scènes pilotes.** À Paris, suivre la sortie d’une rame à la gare de l’Est, puis observer une terrasse aux Halles. À Perth, observer un arrêt de Murray Street et la promenade d’Elizabeth Quay.

**État initial.** Les huit situations de 120 s comparées en série et sur huit fils donnaient les mêmes 187 356 poses, avec toutes les tables occupées. Une personne passait à 6,24 m d’un client sur la promenade ouest d’Elizabeth Quay. Le circuit du parvis des Halles restait à 181,12 m de la terrasse la plus proche.

**Résultat.** Les arrivées partent désormais de l’allée des Innocents et de la promenade du quai. Les [essais de navigation](../v68/navigation.md) et les [gestes](../v68/gestes.md) sont calculés hors ligne puis intégrés au moteur existant. Le [contrôle final](../v68/README.md) suit les trois tables de chaque site et les personnages des quatre scènes. Son périmètre est plus resserré que le premier relevé. Les trois objectifs initiaux sont conservés ci-dessous pour comparaison.

1. Définir quatre intentions observables pour les personnages proches. Un voyageur rejoint la sortie, un passant cherche une place, un groupe se retrouve et un livreur contourne la file. Choisir les destinations selon la place disponible, la météo et la fréquentation.
2. Essayer [Recast et DetourCrowd](https://recastnav.com/classdtCrowd.html) sur deux zones piétonnes délimitées. Préparer les surfaces praticables hors ligne. Garder les portes, les passages piétons et les priorités sous le contrôle du jeu. En cas d’échec de navigation, reprendre une trajectoire connue sans saut visible.
3. Comparer les gestes actuels à un essai d’[ozz-animation](https://guillaumeblanc.github.io/ozz-animation/) sur un personnage proche disposant d’un squelette et de mouvements originaux. Vérifier la pose du pied, le regard, la prise d’une tasse et la transition marche–arrêt. Simplifier les gestes à distance, en conservant la même trajectoire pour les contacts.

**Validation proposée.** Observer 120 s par scène au soleil puis sous la pluie. Rejouer les mêmes départs avec un et huit fils de calcul. Contrôler les objets traversés, les blocages devant les portes, les changements brusques de position et les destinations atteintes. Une attente au feu ou une pause volontaire ne compte pas comme un blocage. Tester les contacts et les relectures avec `city_walks`, `voyageurs`, `crowd`, `actor_contacts` et `actor_replay`.

## Phase 6 · Des carrefours reliés

**Résultat local.** Les deux scénarios SUMO sont jouables sur le boulevard de Sébastopol et Walcott Street. En pointe, les files atteignent huit voitures à Paris et seize par sens à Perth. Le [bilan et le mode d’emploi](../v69/README.md) couvrent les 224 franchissements vérifiés sur processeur, le témoin de chaque ville et la 2 CV. Les objectifs initiaux sont conservés ci-dessous.

**Scènes pilotes.** Choisir un court itinéraire continu autour du boulevard de Sébastopol et un autre autour de Walcott Street. Vérifier d’abord que deux intersections consécutives sont connectées dans les données. Rue de Sèvres et Burwood Street servent de témoins indépendants.

1. Produire dans Eclipse SUMO deux scénarios synthétiques, circulation calme et heure de pointe. Exporter les [trajectoires et vitesses](https://sumo.dlr.de/docs/Simulation/Output/FCDOutput.html) ainsi que les [états des feux](https://sumo.dlr.de/docs/Simulation/Output/Traffic_Lights.html). Garder le calcul hors ligne et distinguer ces scénarios de comptages réels.
2. Faire remonter une file jusqu’au carrefour précédent sans bloquer le passage piéton. Réserver la sortie avant l’entrée, respecter les priorités des cyclistes à Paris et la conduite à gauche à Perth. Réutiliser les profils locaux disponibles hors des axes retenus.
3. Synchroniser les traversées avec les intentions de la phase 5. Conserver l’unique 2 CV sur son circuit parisien de 9,026 km, sans entrée dédiée dans le lanceur. Garder les exclusions de voies rapides à Perth.

**Validation proposée.** Suivre les voitures depuis une caméra fixe et en FPV jusqu’au bouclage de chaque scénario. Relever les files maximales, les attentes, les franchissements au rouge, les collisions et les apparitions ou disparitions dans le champ. Contrôler au moins un cycle complet, y compris le raccord de fin. Refaire le contrôle de la 2 CV sur les dix départs. Tests de départ dans [la fiche SUMO](sumo.md).

## Phase 7 · Lumière du soir et eau

Les [mesures de rendu sur la 780M](../v70/README.md#mesures-sur-la-radeon-780m) couvrent les trois cartes. À 110 %, les 1 800 images de la caméra FPV sont restées sous 20 ms sur les scénarios mesurés. Les hypothèses de fluidité doivent encore être confrontées à des sessions longues en pilotage manuel.

**Scènes pilotes.** Survol de la Seine face au soleil, virage sous la passerelle d’Elizabeth Quay, retour au chalet et au ponton du Val d’Or.

1. Faire varier la brume avec la distance et l’éclairage. Garder les silhouettes proches, les câbles et les portes de défi lisibles. Vérifier l’horizon quand le drone passe en vol inversé.
2. Stabiliser les reflets rasants, la transition entre ciel et bâtiment et le passage au-dessous d’un pont. Rejouer les quatre caméras. Le témoin Cinéma du lac descend déjà à 90 % de définition des reflets sur 190 images sur 300.
3. Comparer **Équilibré** pour le FPV et les trois niveaux **Extrême 110 %**, **Extrême 125 %** et **Extrême 150 %** pour la qualité cinématique, sans attente de cadence imposée. Laisser **Standard** à sa place. Conserver le fonctionnement de la physique à 480 Hz et les réglages existants du joueur.

**Validation proposée.** Comparer côte à côte des passages identiques par temps clair, pluie et heure bleue. Séparer les résultats par profil. Pour le FPV, relever les trames de plus de 16,67 et 20,83 ms. Pour Extrême, relever les dépassements de 33,33 et 40 ms et contrôler la définition interne à chaque image. Voir le [protocole de comparaison](../v70/README.md). Les tests de stabilité du décor excluent l’eau. Examiner séparément le reflet en mouvement.

## Phase 8 · Un chrono à battre

Les [cinq défis urbains](../v71/README.md) disposent de médailles, de records par secteur et de fantômes locaux. Les tests de transfert couvrent deux profils séparés. Les seuils de difficulté proviennent de vols simulés et restent à confronter à des essais manuels.

1. Commencer par les Arcades de Rivoli et la Passe du Quay, sur le parcours de défi OpenGL déjà utilisé par le lanceur. Sauvegarder le meilleur temps et les secteurs avec une clé qui distingue parcours, révision, mode et aides. Étendre ensuite à Iéna, l’Étoile et la Swan.
2. Définir les temps bronze, argent et or à partir de vols valides sur chaque parcours. Tester les égalités, une porte manquée, une reprise de secteur et un vol assisté. Un tour repris ou assisté reste visible hors classement. [SuperTuxKart](https://blog.supertuxkart.net/2018/11/supertux-challenges-in-story-mode.html) sert de référence pour la progression.
3. Préparer un export local et versionné depuis la [Blackbox](../../src/blackbox.hpp). Le fantôme suit le temps du parcours, sans collision ni influence sur le trafic. Vérifier la version, les limites de taille, les nombres finis, l’ordre des portes et la cohérence des temps avant lecture. Écarter les chemins personnels et les données de manette inutiles.

**Validation proposée.** Exporter un vol, le relire sur un second profil vierge et retrouver les mêmes temps intermédiaires. Refuser les fichiers tronqués ou incompatibles sans altérer un record existant. Un fantôme importé ne remplace jamais le record personnel. Vérifier la sélection au clavier et à la manette et la lisibilité des deux langues.

## Phase 9 · Pilotage et stabilité

Les cinq vols Acro utilisent le contrôleur à 480 Hz, avec trafic et météo adaptés au trajet. Les mesures de cadence précèdent les lectures d’image pour éviter que les captures influencent le résultat. Les circuits de Paris et Perth peuvent se courir avec le rendu Vulkan. Le [protocole](../v72/README.md) distingue clairement vols chronométrés et contrôles visuels.

## Phase 10 · Quartiers et points de départ

Les [200 lieux](../../tools/paris-200.csv) servent à choisir les détails visibles à distance et à orienter les vues de contrôle. Les plans du lanceur couvrent les 43 départs parisiens, les six de Perth et les deux pontons du Val d’Or. Les [sept silhouettes détaillées](../v73/sommets.md) et les [sites de la butte Montmartre](../v73/butte.md) documentent la méthode LiDAR et les références photographiques.

## Après les essais

Les sujets conservés pour plus tard sont la latence des commandes, les radiocommandes USB et Notre-Dame. Les alertes de fluidité sont suivies dans les notes de développement locales. La publication de la version et des binaires fera l’objet d’une décision distincte.
