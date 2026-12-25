# Phase 4 · Plan initial et mesures de référence

**Premier passage** · Paris, Rivoli, départ 17. Longer un cycliste, entrer sous les arcades puis ressortir devant une terrasse. Suivre la lumière sur le dessous des voûtes, la face intérieure des piliers et les montants des vitrines.

Cette fiche conserve le protocole et les valeurs prises avant les modifications de la [0.23](feuille-de-route.md). Le [bilan de phase 4](../v67/README.md) distingue les résultats sur écran des contrôles hors écran et sur CPU.

## Pourquoi commencer ici ?

Le [champ actuel](../v51/README.md) décrit le décor par colonnes. À Paris, une case centrale mesure 4 m de côté. Le sol, la face inférieure d’une voûte et son toit partagent parfois la même case. Accroître la définition du plan horizontal ne suffit donc pas à séparer les surfaces superposées.

Le premier prototype doit conserver le champ actuel pour l’ensemble de la carte. Pour les voûtes et les piliers proches, tester un complément local calculé hors ligne à partir de la surface et de son orientation. Le [calcul de visibilité des monuments](../../tools/paris_visibility.cpp) fournit déjà un point de départ avec [Embree](https://github.com/RenderKit/embree).

## Trois travaux du plan initial

Les étapes ci-dessous décrivent les essais proposés au départ. Le [bilan en plein écran](../v67/README.md#en-vol-sur-la-radeon-780m) conserve les deux séances et les limites constatées. Les [mesures des reflets](../v67/fluidite.md), les [vitrines](../v67/matieres.md) et les [quatre sites éclairés](../v67/cuisson.md) ont chacun leur compte rendu.

### A · Fluidité et scintillement

- Reprendre les anciens points difficiles à heure de vol identique. Noter le temps total, le temps avant l’attente, l’attente finale, les chargements directs et anticipés, le niveau de détail, la neige et la pluie. Comparer avec les images voisines.
- Isoler les changements un par un. Sur la Seine, comparer d’abord les coûts du reflet, des ombres et de la météo. À Rivoli, isoler les matériaux fins et l’affichage des acteurs. Garder une version témoin sans chaque modification.
- Rejouer le même déplacement latéral sous les arcades. Distinguer une surface en double, un détail qui dépasse la résolution d’un pixel et une ombre instable avant de choisir la correction. Examiner aussi les contours des rampes et des vélos en mouvement.

### B · Éclairage par surface

- Prélever un seul tronçon de Rivoli. Comparer une case ouverte, un pied de pilier, le dessous de la voûte et un seuil au même emplacement horizontal. Contrôler que les faces éclairées restent distinctes des faces abritées.
- Avec le Ryzen, estimer la part de ciel visible puis la couleur du premier rebond diffus sur la géométrie fixe. Comparer d’abord le ciel seul, puis le rebond. Garder dynamiques le soleil, les passants, la circulation et les ombres mobiles.
- Limiter les données aux surfaces retenues. Vérifier la concordance du résultat avec un et plusieurs fils, la taille du cache, son coût de chargement et le repli sur le champ existant si le complément manque ou devient périmé. Tester le raccord en bordure, de jour et à l’heure bleue.
- Conserver le reflet du vitrage et la lumière intérieure sans doubler la contribution déjà apportée par le [matériau](../../src/gpu/rivoli.glsl). Contrôler les changements de niveau de détail à l’approche et au départ.

### C · Scènes témoins et extension

| Zone | Mouvement à rejouer | Détail à inspecter |
|---|---|---|
| Rivoli et Les Halles | Passage rasant, virage devant une terrasse, recul sous un auvent | Pierre, angles sombres, chaises, lettrage et ombre mobile |
| Seine et Arc de triomphe | Traversée, puis orbite distincte sous la voûte | Temps de trame en vol et contraste des sculptures |
| Perth, départ 1 | Passer sous la passerelle, remonter vers la rue | Lumière sur les dalles, séparation du tablier et de l’eau |
| Val d’Or | Quitter le chalet et longer le ponton | Bois à l’ombre, rochers, reflet au ras de l’eau |

- Conserver pour chaque scène le cadrage, l’heure simulée, la météo et la distance de caméra. Séparer les captures hors écran des trajets chronométrés.
- Commencer par Rivoli. Étendre à un seul autre secteur après contrôle, puis seulement aux autres cartes. En cas de coût excessif, réduire la portée ou la densité du complément local.

## Référence avant modification

Mesures sous Vulkan RADV, AMD Radeon 780M Graphics, Wayland, 1 920 × 1 200, Moyen dynamique, météo variable, TAA et MSAA 4×. Un vol FPV par ligne, limité à 60 i/s. Les données de Perth et du lac viennent du contrôle distinct suivant la mise à jour des circulations de Perth.

| Vol | P99 | Trame maximale | Travail médian hors limiteur | Travail > 16,67 ms | Trames > 20,83 ms |
|---|---:|---:|---:|---:|---:|
| Rivoli | 17,41 ms | 19,33 ms | 14,88 ms | 218 / 1 794 | 0 |
| Seine | 18,15 ms | 20,53 ms | 13,68 ms | 129 / 1 794 | 0 |
| Perth | 16,68 ms | 16,75 ms | 11,29 ms | 0 / 1 800 | 0 |
| Lac | 16,69 ms | 16,75 ms | 11,57 ms | 0 / 1 800 | 0 |

Le P99 est le temps sous lequel se situent environ 99 % des trames. La moyenne proche de 60 i/s laisse peu voir les pointes. Les seuils de 16,67 et 20,83 ms correspondent respectivement à 60 et 48 i/s. Le premier compte le travail hors limiteur et le second les intervalles complets.

### Passages ciblés

Les valeurs sont les maxima dans une fenêtre de ±0,20 s autour de chaque repère, sauf Perth à ±0,40 s. Le temps correspond au début de la trame, obtenu par cumul des intervalles précédents. Les deux premières fenêtres sur la Seine se recouvrent. Les comptes d’un trajet proviennent de son fichier complet.

| Lieu et temps de vol | Phase 2 | Phase 3 | Motif du contrôle |
|---|---:|---:|---|
| Rivoli · 4,04 s | 21,49 ms | 17,48 ms | Ancienne pointe |
| Rivoli · 24,87 s | 21,34 ms | 16,82 ms | Ancienne pointe |
| Rivoli · 26,32 s | 16,73 ms | 19,33 ms | Maximum de phase 3 |
| Seine · 23,96 s | 20,97 ms | 17,22 ms | Ancienne pointe |
| Seine · 24,23 s | 21,28 ms | 18,94 ms | Ancienne pointe |
| Seine · 24,95 s | 21,20 ms | 18,43 ms | Ancienne pointe |
| Seine · 26,61 s | 21,09 ms | 17,82 ms | Ancienne pointe |
| Seine · 28,73 s | 18,17 ms | 20,53 ms | Maximum de phase 3 |
| Perth · 26,00 s | — | 16,68 ms | Passage du quai à la rue |
| Lac · 26,70 s | — | 16,75 ms | Maximum du dernier contrôle |

À 28,73 s sur la Seine, le [chronométrage](../../src/gpu/main.cpp) donne 2,02 ms de préparation avant l’attente finale et 18,46 ms d’attente. Aucun bloc de quartier n’a été chargé directement sur cette trame ni sur les six anciennes pointes parisiennes. Cette observation ne permet pas de désigner une passe graphique responsable. Les compteurs mesurent des intervalles vus par le processeur.

### Comment décider

1. **Rendu.** Revoir les mêmes vues fixes et la séquence latérale. Sur 40 triplets d’images, la proportion de fortes variations de luminance de la phase 3 vaut 1,148 % sous les arcades et 0,955 % sur la vue de Rivoli. Rechercher une baisse à netteté comparable. Les masques écartent le ciel, l’eau et les objets animés. Une vérification visuelle de ces éléments reste nécessaire.
2. **Fluidité.** Viser zéro trame au-delà de 20,83 ms et maintenir la scène et les reflets à 100 % en FPV. Comparer le P99, le travail médian et le nombre de trames lourdes avec le témoin. Une variation isolée sur un passage ne suffit pas à conclure. Une dégradation reproductible appelle une réduction de la portée de l’effet avant extension.
3. **Ressources.** Comparer le temps de préparation hors ligne, le délai jusqu’à la première image et la mémoire résidente par vue identique. Séparer le premier chargement et les suivants. Distinguer mémoire vidéo résidente, mémoire partagée et mémoire du processus.
4. **Compatibilité.** Rejouer les tests des contacts, les trajets de la 2 CV, les vues lointaines et le chemin de chargement sans complément. Conserver le rendu OpenGL existant.

## Contrôles de référence

Les contrôles suivants s’exécutent sur CPU après compilation. Ils ne mesurent pas la Radeon.

```sh
ctest --test-dir build --output-on-failure -R '^(gpu_lighting|gpu_stability|gpu_temporal|gpu_textures|gpu_districts|gpu_budget|rivoli|storefront|actor_contacts|actor_replay|deuche)$'
```

Pour la mesure matérielle, suivre le [protocole du relais Codex](../v16/relais-780m.md) et les consignes du projet. Vérifier la Radeon active au démarrage puis dans chaque rapport. Un contrôle hors écran ou un calcul CPU n’établit pas la fluidité à l’écran. Conserver les rapports antérieurs et ceux du prototype séparément.

[Revenir aux phases 4 à 8](feuille-de-route.md) · [Bilan de la phase 3](README.md)
