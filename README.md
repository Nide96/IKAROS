# IKAROS · Dernière rame

**Français** · [English](README.en.md) &nbsp; | &nbsp; [Démarrage rapide](#démarrage-rapide) · [Défis et carte](#défis-chrono-à-paris-et-perth) · [Vulkan](#commandes-vulkan) · [FPV & Acro](#fpv-freestyle--acro) · [Steam Deck](#steam-deck) · [Compatibilité Linux](#compatibilité-linux) · [Commandes](#commandes) · [Xbox](#xbox-expérimental) · [Crédits](#crédits-et-licences)

**Simulateur de drone FPV pour Linux** · C++20 · SDL3 · Vulkan et OpenGL · Paris, Perth et Val d’Or

**[0.70.0-rc.1 · Préversion Linux x86-64](https://github.com/Nide96/IKAROS/releases/tag/v0.70.0-rc.1)** · [**Préversion gratuite sur itch.io**](https://nide25.itch.io/ikaros) · [Installer](#jouer-sans-compiler) · [Compiler](#compiler-le-jeu) · [Version stable](https://github.com/Nide96/IKAROS/releases/latest)

[![Une rame de la ligne 2 franchit le viaduc de Barbès au soleil couchant](docs/metro/images/viaduc.jpg)](docs/metro/README.md)

**Six mètres derrière la rame, de Barbès à La Chapelle.** Garde la cabine dans le viseur quand le métro d’en face débouche du virage. À l’entrée de la station, commence à freiner avant que l’écart se referme. Tu as 83 secondes pour tenir le cadre.

| Depuis l’accueil | Premier geste |
| --- | --- |
| **M** · Suivre la ligne 2 | Survole le viaduc en Sport sous Vulkan. Au bilan, **Espace** relit ton meilleur vol. |
| **I** · Découvrir Iéna | Apprends à passer sous le pont en GPS. |
| **V** · Préparer mon vol | Cherche ta rue, choisis ton point de départ et vérifie le dégagement. |

Paris passe de **53,81 à 62,85 km²**. Explore le Cirque d’Hiver, le hall de la gare de Lyon, la place Gambetta et les abords de Jules Joffrin. La carte compte **95 départs numérotés**, 5 358 voies et 90 repères. Le passeport réunit **74 défis** sur l’ensemble du jeu.

[**Guide de vol · Les quatre quartiers, le barème et la relecture**](docs/metro/README.md) · [Mesures et limites](docs/metro/README.md#performances-et-limites) · [Changements depuis la 0.67.0](docs/metro/CHANGES.md)

*Vue du jeu en 0.69.2-dev. © IGN · Ville de Paris / Immergis · © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright) · ODbL 1.0 · © 2026 Codriver / 9570-6198 Québec inc. ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)). [Crédits](CREDITS.md).*

<details>
<summary>Version 0.67.0 · Dans le sillage du drone</summary>

## [0.67.0 · Dans le sillage du drone](docs/v154/README.md)

**Linux x86-64** · [Guide de vol](docs/v154/README.md) · [Mesures et limites](docs/v154/README.md#repères-de-performance-et-limites) · [Relecture FPV](docs/v154/README.md#comprendre-une-porte-manquée)

Vise une arche du pont d’Iéna en GPS. Passe en Sport FPV et tente les **8,2 s** de la médaille d’or. Si tu rates une porte, remonte le vol par pas d’un quart de seconde pour revoir ton geste. À l’arrivée, le bilan te propose un secteur à retravailler en fonction de ton record.

| À Iéna · Le sillage suit la péniche | Vert-Galant · Virage en FPV |
| :---: | :---: |
| [![Une péniche laisse deux bras d’écume sous la tour Eiffel](docs/v154/images/sillage.jpg)](docs/v154/images/sillage.jpg) | [![Le drone prend de l’angle devant la balise bleue du Vert-Galant](docs/v154/images/vert-galant.jpg)](docs/v154/images/vert-galant.jpg) |

- **Premier vol** · Depuis l’accueil, **I** ouvre **Découvrir Iéna**. Appuie sur **Espace**, monte à 2 m et suis le guide. **F4** lance le chrono du pont.
- **Vol libre Vulkan** · En vue extérieure, approche-toi de l’eau, glisse de côté puis remonte. Le souffle des quatre hélices suit le mouvement du drone et s’efface au-delà de 3,50 m.
- **Chrono complet** · Depuis l’accueil, **C** ouvre les défis. Choisis **Paris → Tuileries · Notre-Dame**, puis **Entrée** et **Espace**. Garde les instruments visibles pour lire **ALT. SEINE** et affiche les FPS avec **F9** sous Vulkan.

*Le tournage et les mesures de la 0.67 proviennent de la version de développement 0.67.0-dev. Les résultats dépendent du trajet et du matériel.*

© IGN · Immergis / Ville de Paris · © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright) · © 2026 Codriver / 9570-6198 Québec inc. ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)). [Crédits de Paris](CREDITS.md) · [Données adaptées](assets/paris/NOTICE.txt) · [ODbL](assets/paris/)

</details>

<details>
<summary>Film et guide de la 0.62.1 · Tuileries et Notre-Dame</summary>

## Du tunnel des Tuileries à Notre-Dame · 0.62.1

**2 021 m · 12 balises · 3 secteurs**. Suis les fresques dans le tunnel, freine au Louvre et vire à droite au-dessus de la Seine. Rase l’eau sous trois ponts, puis remonte vers l’anneau doré devant Notre-Dame.

| Tunnel des Tuileries · Vol libre | Notre-Dame · Dernière balise |
| :---: | :---: |
| [![Un joggeur longe les fresques colorées du tunnel des Tuileries](docs/v147/images/tunnel.jpg)](docs/v147/images/tunnel.jpg) | [![Approche en FPV de l’anneau final au-dessus du parvis de Notre-Dame](docs/v147/images/arrivee.jpg)](docs/v147/images/arrivee.jpg) |

Depuis l’accueil, appuie sur **C** et choisis **Paris → Tuileries · Notre-Dame**. Valide avec **Entrée**, puis lance le vol avec **Espace**. Depuis les sources, `./jouer.sh --cathedrale` ouvre le plan de vol sur le parcours complet.

[**Film 0.62.1 · Vol assisté · 2 min 04 · 720p60**](https://github.com/Nide96/IKAROS/releases/download/v0.62.1/IKAROS-Tuileries-Notre-Dame.mp4) · [Assembler le film depuis les sources](docs/v147/film/README.md) · [**Guide de vol et six captures**](docs/v147/README.md) · [S’entraîner dans le tunnel](docs/v147/README.md#voler-dans-le-tunnel)

© IGN · Immergis / Ville de Paris · © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright) · © 2026 Codriver / 9570-6198 Québec inc. ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)). [Crédits de Paris](CREDITS.md) · [Données adaptées](assets/paris/NOTICE.txt) · [ODbL](assets/paris/)

</details>

<details>
<summary>Versions de développement précédentes · 0.62 et 0.61</summary>

**0.62-dev · La Seine** · [Voler au ras de l’eau](docs/v146/README.md). Essaie « Découvrir Iéna » à l’heure bleue pour repérer les hublots et les reflets. Enchaîne avec le tunnel des Tuileries et l’approche des portails de Notre-Dame en Vulkan.

**0.61-dev · Paris** · [21 021 façades sur 2 916 voies](docs/v145/README.md). Sur les 11 021 ajouts, 8 057 ont leur milieu dans la zone de vol. Dans « Ma rue », appuie sur **N** puis cherche le boulevard Pereire, la rue Legendre ou la rue Jouffroy d’Abbans.

</details>

## Paris à hauteur de quai · Les nouveautés de la 0.54

La 0.54 a ajouté 35 sites à Paris, portant le total à **94 départs**. Choisis **60 · Port des Invalides** pour frôler les péniches, **73 · Pont Neuf** pour emprunter le chemin bas ou **92 · Pont Cardinet** pour suivre une rame. La caméra FPV oscille moins en GPS et les reflets restent plus lisibles sous les ponts.

[![Promenades, bateaux, tunnels et oiseaux sur la Seine dans IKAROS](docs/after-050/quais.webp)](docs/after-050/README.md)

[Les 35 nouveaux départs, les corrections de la carte et les mesures](docs/after-050/README.md) · [Configurer une radio DJI](docs/after-050/README.md#piloter-avec-une-radio-dji-sous-linux) · [Crédits](CREDITS.md#paris-et-radiocommandes-051-à-054)

**Tu pilotes avec une DJI RC-N3 ?** Ouvre **Radio → Diagnostic USB** dans le lanceur. Le premier vol a été validé avec une RC-N3 physique sous Linux depuis les sources. Les RC-N1, RC-N2 et FPV 2/3 restent expérimentales. Le Flatpak ne donne pas accès aux ports série RC-N par défaut.

## Cinématique d’ouverture · 1 min 18 s

https://github.com/user-attachments/assets/aea7eb09-86b1-412f-b3ef-9453e422402b

**[Télécharger le film en 720p](https://github.com/Nide96/IKAROS/releases/download/v0.50.0-rc.1/IKAROS-The-First-Flight-720p.mp4)** · MP4 · 53,3 Mo · [Crédits du film](docs/v116/CREDITS.md)

Du lac du Val d’Or à la galerie Colbert à Paris, en passant par Elizabeth Quay à Perth. Pour revoir la cinématique depuis l’accueil du jeu, appuie sur **F7** ou **L1 / LB**.

**Peux-tu retrouver le passage du Grand-Cerf à partir d’une photo ?** Ouvre **Défis photo** avec **D**, puis choisis **Paris Mystère**. Tu peux aussi partir de ta rue, suivre un train à Saint-Lazare ou courir sous les verrières de Paris. Le [passeport du pilote](#choisir-une-activité) regroupe **74 défis**, dont 50 lieux à photographier.

## Paris, entre ciel et verre · IKAROS 0.40.0

<p align="center">
  <a href="https://github.com/Nide96/IKAROS/releases/download/v0.40.0/IKAROS-Paris-Entre-ciel-et-verre.mp4">
    <picture>
      <source media="(prefers-reduced-motion: reduce)" srcset="docs/media/paris-040/entre-ciel-et-verre.jpg">
      <img src="docs/media/paris-040/vol.webp" width="100%" alt="Paris, entre ciel et verre. De la tour Eiffel aux passages couverts en drone. Télécharger le film de présentation.">
    </picture>
  </a>
  <br>
  <a href="https://github.com/Nide96/IKAROS/releases/download/v0.40.0/IKAROS-Paris-Entre-ciel-et-verre.mp4"><strong>↓ Télécharger le film de présentation</strong></a> &nbsp;·&nbsp; 5 min · MP4 · 720p · 97,4 Mo
</p>

Survole Paris en GPS, suis la 2 CV en Sport et passe en Acro pour un tonneau face à la tour Eiffel. À **02:32**, le drone s’engouffre dans sept passages couverts, du Grand-Cerf au Prado.

Vols programmés dans IKAROS · Radeon 780M · Vulkan · [Crédits](CREDITS.md)

### Sous les verrières de Paris

Choisis le départ **47 · Panoramas**. Longe la devanture de Stern, traverse le boulevard Montmartre et entre dans **Jouffroy**. À l’hôtel Chopin, tourne à gauche, descends au-dessus des marches puis vire à droite devant la librairie. De l’autre côté de la rue de la Grange-Batelière, file sous la verrière de **Verdeau**.

La 0.54 proposait **94 départs prédéfinis** sur **53,81 km²** de zone de vol et **17 chronos** à Paris. Les [11 sprints sous les verrières](#défis-chrono-à-paris-et-perth) se jouent dans les passages couverts, entre les vitrines, sous les passerelles et jusque dans le virage à angle droit du Prado.

- **Prépare ton vol.** Depuis le plan de vol (**P**), clique sur la [miniature à droite](docs/v103/plan-de-vol.png) ou appuie sur **M**. Sur la [grande carte](docs/v103/carte-de-vol.png), cherche un lieu ou un défi avec **Ctrl + F**, puis choisis le vol libre ou le chrono. **Espace** lance le vol.
- **Explore les quartiers.** Suis les écluses depuis le départ **44 · Canal Saint-Martin** ou longe les commerces depuis **56 · Montorgueil**. À partir de **21 · Les Halles**, descends sous la Canopée jusqu’au patio.
- **Suis un train.** Douze rames effectuent des allers-retours locaux dans cinq gares parisiennes, celles du Nord, de l’Est, de Saint-Lazare, de Montparnasse et d’Austerlitz. À Saint-Lazare, les voies ont gagné jusqu’à 460 m.

| 48 · Jouffroy | 51 · Colbert | 55 · Prado |
| :---: | :---: | :---: |
| [![48 · Passage Jouffroy · Sous l’horloge de la verrière](docs/media/paris-040/jouffroy-nef.webp)](docs/media/paris-040/jouffroy-nef.webp) | [![51 · Galerie Colbert · La statue au centre de la rotonde](docs/media/paris-040/colbert-rotonde.webp)](docs/media/paris-040/colbert-rotonde.webp) | [![55 · Passage du Prado · Le virage au pied de la coupole](docs/media/paris-040/prado-rotonde.webp)](docs/media/paris-040/prado-rotonde.webp) |

[45 · Grand-Cerf](docs/media/paris-040/cerf-nef.webp) · **[15 captures du jeu avec les numéros de départ](docs/media/paris-040/README.md)**

<details>
<summary>Revoir les captures de la 0.31.0 · Paris à hauteur de rue</summary>

## Paris à hauteur de rue · IKAROS 0.31.0

[![Place du Châtelet au soleil couchant, théâtre et fontaine du Palmier](docs/media/paris-031/chatelet.webp)](docs/media/paris-031/README.md)

Décolle aux **Halles** et glisse sous la Canopée. Rue de Bretagne, les passants s’arrêtent aux étals. Plus au sud, suis les cyclistes vers Saint-Paul et cherche les porches qui débouchent sur les cours du village.

| Rue François-Miron | Place des Vosges | Morland et la Seine |
| :---: | :---: | :---: |
| [![Maisons à colombages](docs/media/paris-031/miron.webp)](docs/media/paris-031/miron.webp) | [![Arcades et square Louis-XIII](docs/media/paris-031/vosges.webp)](docs/media/paris-031/vosges.webp) | [![La tour et les cours de Morland](docs/media/paris-031/morland.webp)](docs/media/paris-031/morland.webp) |

Essaie la traversée de la **place des Vosges** depuis la rue des Francs-Bourgeois jusqu’à la rue du Pas-de-la-Mule. Les deux débouchés sont dégagés. La rue Éginhard se traverse aussi, entre la rue Saint-Paul et la rue Charlemagne.

**[12 captures du jeu](docs/media/paris-031/README.md)** · [Halles et Châtelet](docs/v79/README.md) · [Le Marais](docs/v80/README.md) · [De Rivoli à la Seine](docs/v81/README.md)

</details>

<details>
<summary>Voir le film de la version 0.30.0 · Paris à trois vitesses</summary>

## Paris à trois vitesses · IKAROS 0.30.0

De la place du Tertre au viaduc d’Austerlitz, découvre Paris au rythme du drone. Prends de la hauteur en GPS, suis un cycliste en Sport, puis passe sous les arches du Louvre en FPV Acro.

<p align="center">
  <a href="docs/media/paris-030/README.md">
    <picture>
      <source media="(prefers-reduced-motion: reduce)" srcset="docs/media/paris-030/images/sacre-coeur.webp">
      <img src="docs/media/paris-030/vol.webp" width="100%" alt="Dix extraits de Paris à trois vitesses, de Montmartre aux arches du Louvre et à la Seine">
    </picture>
  </a>
</p>

**[Film de 5 min · 1080p60](https://github.com/Nide96/IKAROS/releases/download/v0.30.0/IKAROS-030-Paris-a-trois-vitesses-1080p60.mp4)** · [Version légère · 720p30](https://github.com/Nide96/IKAROS/releases/download/v0.30.0/IKAROS-030-Paris-a-trois-vitesses-720p30.mp4) · [Extrait de 20 s](docs/media/paris-030/IKAROS-030-Paris-a-trois-vitesses-20s.mp4?raw=1) · [34 captures et repères du film](docs/media/paris-030/README.md) · [Crédits](CREDITS.md)

| 00:00 · GPS | 01:40 · Sport | 03:20 · FPV Acro |
| :---: | :---: | :---: |
| [![Montmartre au coucher du soleil](docs/media/paris-030/vignettes/sacre-coeur.webp)](docs/media/paris-030/images/sacre-coeur.webp) | [![La 2 CV tricolore sur les Champs](docs/media/paris-030/vignettes/deuche.webp)](docs/media/paris-030/images/deuche.webp) | [![En approche des Grands Guichets](docs/media/paris-030/vignettes/guichets.webp)](docs/media/paris-030/images/guichets.webp) |

</details>

### Où décoller

- **[Paris](#voler-à-paris)** · 95 départs et environ **62,85 km²** de vol libre. Choisis **42 · Parvis du Sacré-Cœur** pour le panorama, **43 · Place du Tertre** pour les terrasses ou **40 · Nation** pour explorer le [prolongement depuis Bastille](docs/v63/paris-est.md).
- **[Perth](#voler-à-perth)** · Pars d’Elizabeth Quay, passe sous la [passerelle reconstruite](docs/v76/README.md) et suis les promeneurs jusqu’au front de mer.
- **[Val d’Or](#vol-libre)** · Retrouve le lac, les pontons et les trois anneaux. Le [chargement](docs/v75/README.md) a été revu sur les trois cartes.

### Depuis la 0.22

[91 124 toitures](docs/v63/toitures.md) ont été retravaillées, décor lointain compris. Le LiDAR HD de l’IGN et les photographies ont guidé le dessin des [monuments](docs/v73/sommets.md), de [22 ouvrages sur la Seine](docs/v76/README.md), des [Champs-Élysées](docs/v77/README.md) et des [onze passages du Louvre](docs/v78/README.md).

À hauteur de rue, guette la [2 CV tricolore](docs/v65/trajet.md), suis les [files aux feux](docs/v69/README.md) et regarde les voyageurs monter dans le [métro et les trains](docs/v65/rail.md). Le [lanceur](#lanceur-bilingue) propose un ciel dégagé par défaut, trois profils Extrême à **110, 125 ou 150 %** et un plafond d’images indépendant. Les [21 chronos urbains](#défis-chrono-à-paris-et-perth) sont aussi disponibles sous Vulkan.

<details>
<summary>Films et captures des versions 0.22 et 0.21</summary>

## Paris en un seul vol · IKAROS 0.22

Du bassin du Luxembourg au sommet du monument à la République, le drone parcourt **9,89 km en 11 min 30**. Il entre sous le porche de la Sainte-Chapelle, rase la verrière du Carrousel puis plonge sous la Canopée des Halles. Un seul décollage, en caméra FPV du début à la fin.

<p align="center">
  <a href="docs/media/paris-022/README.md">
    <picture>
      <source media="(prefers-reduced-motion: reduce)" srcset="https://raw.githubusercontent.com/Nide96/IKAROS/715e7b5182d4021b3fbfe596bc866fef3d77fdc5/docs/media/paris-022/images/marianne.webp">
      <img src="docs/media/paris-022/vol-fpv.webp" width="100%" alt="Six extraits du vol FPV entre la fontaine Saint-Michel et le rameau de Marianne, en passant par la Sainte-Chapelle, la Bourse, Saint-Eustache et le Centre Pompidou">
    </picture>
  </a>
</p>

*Six extraits du vol de 11 min 30, réunis en 12 secondes. Ouvre l’aperçu pour suivre le parcours sur la carte.*

| Saint-Eustache | Centre Pompidou | Place de la République |
| :---: | :---: | :---: |
| [![La façade sud de Saint-Eustache côté jardin Nelson-Mandela](docs/media/paris-022/images/saint-eustache.webp)](docs/media/paris-022/README.md) | [![La Chenille rouge du Centre Pompidou au-dessus de la Piazza](docs/media/paris-022/images/pompidou.webp)](docs/media/paris-022/README.md) | [![Marianne et son rameau au soleil couchant](docs/media/paris-022/images/marianne.webp)](docs/media/paris-022/README.md) |

**[Carte, 40 captures du jeu et photos de référence](docs/media/paris-022/README.md)** &nbsp; · &nbsp; [Sculptures avant et après](docs/v61/sculptures.md)

**Pour prendre les commandes**, choisis **Paris → Vol libre → 30 · Jardin du Luxembourg** dans le lanceur. Tu décolles au bord du bassin. Les dix départs ajoutés en 0.22, du **21 au 30**, te permettent aussi de parcourir la ville par étapes.

## Paris à fleur de pierre · IKAROS 0.21

<p align="center">
  <a href="https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/paris-021/IKAROS-Paris-720p.mp4">
    <picture>
      <source media="(prefers-reduced-motion: reduce)" srcset="https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/paris-021/images/arc.webp">
      <img src="docs/media/paris-021/paris.webp" width="100%" alt="Vol simulé de la voûte de l’Arc de triomphe à la tour Eiffel, avec un détour par le Louvre et le Palais Garnier">
    </picture>
  </a>
</p>

**[Voir le film · 1 min 18 s](https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/paris-021/IKAROS-Paris-720p.mp4)** · MP4 720p · [Les 18 captures du film](docs/media/paris-021/README.md) · [Reconstruction de l’Arc](docs/v54/README.md)

Le vol passe sous le pont d’Iéna, frôle la pyramide du Louvre et longe les arcades de Rivoli. À **00:40**, cap sur l’Arc de triomphe pour voir les quatre groupes sculptés, les frises et les Renommées.

| [![Le Départ des volontaires](docs/media/paris-021/images/volontaires.webp)](docs/media/paris-021/images/volontaires.webp) | [![La façade du Palais Garnier](docs/media/paris-021/images/garnier.webp)](docs/media/paris-021/images/garnier.webp) |
|:---|:---|
| `00:49` · Le Départ des volontaires | `00:27` · La façade du Palais Garnier |
| [![L’Arc côté Champs-Élysées](docs/media/paris-021/images/arc.webp)](docs/media/paris-021/images/arc.webp) | [![La tour Eiffel à l’heure bleue](docs/media/paris-021/images/crepuscule.webp)](docs/media/paris-021/images/crepuscule.webp) |
| `00:42` · L’Arc côté Champs-Élysées | `01:09` · La tour Eiffel à l’heure bleue |

**Pour refaire la traversée**, ouvre le lanceur et choisis **Vol → Auto → Paris → Défis chrono → Percée de l’Étoile**. Pour examiner les sculptures à ton rythme, passe en **Vol libre → 20 · Arc de triomphe**. [Les chronos de Paris et Perth](#défis-chrono-à-paris-et-perth).

<details>
<summary>Paris et Perth · Film freestyle et captures de la 0.20</summary>

<p align="center">
  <a href="https://github.com/Nide96/IKAROS/releases/download/v0.20.0-rc.1/IKAROS-0.20.0-rc.1-FPV-Paris-Perth.mp4">
    <picture>
      <source media="(prefers-reduced-motion: reduce)" srcset="https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/freestyle-020/images/perth-01-quay.webp">
      <img src="docs/media/freestyle-020/freestyle.webp" width="100%" alt="Vol FPV au crépuscule. Du Split-S au-dessus de la Seine au Matty Flip à Elizabeth Quay. Télécharger le film.">
    </picture>
  </a>
</p>

<p align="center">
  <strong>Paris → Perth &nbsp;·&nbsp; FPV Freestyle</strong><br>
  <a href="https://github.com/Nide96/IKAROS/releases/download/v0.20.0-rc.1/IKAROS-0.20.0-rc.1-FPV-Paris-Perth.mp4"><strong>↓ Télécharger le film · 2 min 38 s</strong></a> <sub>MP4 · 1920 × 1200 · 60 i/s · 301 Mo</sub><br>
  <a href="docs/media/freestyle-020/README.md">Les 16 captures du vol</a> &nbsp;·&nbsp; <a href="https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/freestyle-020/freestyle.webp">Aperçu animé · 12 s</a> &nbsp;·&nbsp; <a href="#fpv-freestyle--acro">Rejouer le vol</a>
</p>

Un demi-tonneau au-dessus de la Seine, une boucle autour du pont d’Iéna, puis une plongée entre les façades. À Perth, le drone bascule face à la passerelle d’Elizabeth Quay et file entre les tours. La caméra reste à bord pendant tout le vol.

| **Paris** | **Perth** |
|:---:|:---:|
| [![La tour Eiffel au ras de l’eau](docs/media/freestyle-020/images/paris-05-eiffel.webp)](docs/media/freestyle-020/images/paris-05-eiffel.webp) | [![La passerelle d’Elizabeth Quay](docs/media/freestyle-020/images/perth-01-quay.webp)](docs/media/freestyle-020/images/perth-01-quay.webp) |
| `00:37` · La tour Eiffel au ras de l’eau | `01:14` · La passerelle d’Elizabeth Quay |
| [![Sortie de plongée dans la rue](docs/media/freestyle-020/images/paris-08-street.webp)](docs/media/freestyle-020/images/paris-08-street.webp) | [![Plongée entre les tours](docs/media/freestyle-020/images/perth-06-dive.webp)](docs/media/freestyle-020/images/perth-06-dive.webp) |
| `00:57` · Sortie de plongée dans la rue | `02:04` · Plongée entre les tours |

</details>

<details>
<summary>Du lac du Val d’Or à la tour Eiffel · Film 0.19</summary>

<p align="center">
  <strong>Du Val d’Or à la tour Eiffel</strong> &nbsp;·&nbsp; FPV / Acro / Sport<br>
  <a href="https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/flight-019/IKAROS-720p.mp4"><strong>↓ Télécharger le film · 2 min 58</strong></a> <sub>720p · 23,2 Mo</sub> &nbsp;·&nbsp; <a href="docs/media/flight-019/README.md">25 captures Full HD</a> &nbsp;·&nbsp; <a href="https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/flight-019/vol.webp">Aperçu animé</a>
</p>

</details>

Franchis les anneaux du Val d’Or, passe sous la passerelle d’Elizabeth Quay à Perth ou longe la Seine jusqu’au Louvre. Les trois cartes se jouent hors ligne, au clavier ou à la manette. Le simulateur est expérimental, en particulier la carte de Paris.

</details>

## Les rues de Paris et Perth en 0.21

Survole la cour du Louvre ou longe la passerelle d’Elizabeth Quay. Les passants choisissent où faire halte, ralentissent derrière un groupe et se décalent pour se croiser. Les duos se mettent en file dans les virages. Reste en stationnaire à proximité pour attirer les regards, puis passe vite à basse hauteur pour les voir se baisser et lever un bras.

Les voitures suivent des circuits fermés. À Perth, observe les demi-tours depuis Terrasse Est. À Paris, longe la rue de Rivoli et suis une camionnette sous différents angles. La portée du trafic reste la même quand le jeu ajuste le niveau de détail.

Sur la rue de Rivoli et au nord de Terrasse Est, observe une traversée. Une voiture freine au feu, la suivante garde ses distances et les deux repartent après le passage du piéton. Les rues secondaires ont aussi des cédez-le-passage. [Revoir les deux scènes en vue de dessus](docs/v47/priorites.html).

À Paris, choisis **17 · Rivoli · Tuileries** en Vulkan, profil Moyen. Les contacts avec les cyclistes suivent désormais les coudes, les genoux et les pédales en mouvement. Le jeu peut répartir la préparation des passants, des vélos et du décor sur cinq fils de calcul dans les zones les plus animées. [Contrôles des collisions et mesures à Rivoli](docs/v49/README.md).

Suis les **58 cyclistes de Rivoli**. Ils modulent leur allure derrière un vélo plus lent et se baissent à l’approche du drone. Observe les échanges entre conducteurs et piétons aux passages sans feu, puis retrouve les terrasses côté Tuileries et à Elizabeth Quay. Au lac, approche des herbes de la berge et incline le drone pour voir le souffle se déplacer. [Où essayer la phase 6 et comment elle est testée](docs/v50/README.md).

À **Elizabeth Quay**, traverse le pont vers la rive est. Dix-huit promeneurs passent désormais entre les arbres et les bancs. Leurs gestes continuent pendant les pauses. La vue de rue à 26 secondes dans la démo de Perth profite aussi d’un calcul plus ciblé des reflets et des façades. [Contrôles du pont et mesures sur la 780M](docs/v50/perth.md).

À Rivoli, les 16 extrémités des galeries sont ouvertes sur les rues transversales. En **Vulkan**, survole les arcades, les sentiers d’Elizabeth Quay et les pontons du Val d’Or. Le soleil se reflète différemment sur la pierre, le zinc et le bois. De près, les ombres suivent les cyclistes, les passants et les voitures. Le relief et les façades modulent la lumière du ciel grâce à un calcul effectué à la compilation. [Matériaux PBR, ombres et éclairage des trois cartes](docs/v51/README.md).

En **vol FPV**, longe les garde-corps de Rivoli puis approche des arbres de Perth et du chalet du Val d’Or. Le filtre temporel réagit aux lignes fines et les silhouettes des arbres changent progressivement avec la distance. Le profil Moyen allège le calcul du reflet et prépare les éléments du décor en parallèle. [Phase 9 · Stabilité en vol et caméra cinéma sur la Seine](docs/v52/README.md).

À **Paris**, entre sous les arcades du Meurice, ressors par une rue transversale et remonte jusqu’aux balcons. Les ferronneries, les encadrements de vitrines et les fenêtres de toit ont du relief. Les mesures LiDAR de l’IGN et des photographies ont guidé le travail sur les toits, l’Arc de triomphe et la Madeleine. [Architecture de Paris, sources et contrôles](docs/v53/README.md).

Pour approcher **l’Arc de triomphe**, choisis **Paris → Vol libre → 20 · Arc de triomphe** dans le lanceur ou, depuis les sources, lance `./jouer.sh --vulkan --medium --paris 20`. Décolle face à la voûte, longe le pilier droit puis monte jusqu’à la frise. Les deux grandes façades combinent photos et LiDAR de l’IGN. [Reconstruction, limites et essais sur Radeon 780M](docs/v54/README.md).

Voir le [calcul en parallèle](docs/v44/README.md), les [réactions au drone](docs/v45/README.md), les [essais de circulation](docs/v46/README.md) et les [feux et priorités](docs/v47/README.md).

## Physique FPV dans le lanceur

Choisis une carte, ouvre **Physique FPV**, sélectionne **École**, **Freestyle**, **Racing** ou **Expert**, puis appuie sur **3** et **Espace**. Le profil s’applique en vol libre Acro sur les trois cartes. **Origine** conserve les réglages habituels.

Dans **Expert**, règle les courbes de manches, les moteurs, les neuf gains PID et les effets aérodynamiques. Observe la réponse des moteurs et du sillage pendant tes réglages. [Guide des profils et des courbes](docs/v48/README.md).

[![Profil Expert et réponse des moteurs](docs/v48/moteurs.png)](docs/v48/README.md)

## Pilotage Acro en 0.20

Le drone réagit plus progressivement à la reprise des gaz après une descente verticale. Sur [96 tonneaux simulés](docs/v43/README.md), le pic médian de lacet involontaire a baissé de **26,1 %** par rapport à la phase 4.

Dans l’onglet **Vol** du lanceur, appuie sur **3** pour préparer un vol libre Acro en FPV. Compare une descente verticale et une descente en avançant, puis fais un tonneau devant un repère. OpenGL et Vulkan partagent la même physique. Ton profil de manches reste actif.

<details>
<summary>Comparer les réglages des cinq phases</summary>

**Modèle de vol 0.20** · [Physique des rotors](docs/v38/README.md) · [Réponse aux manches et tenue du cap](docs/v39/README.md) · [Réponse moteur et poussée](docs/v40/README.md) · [Portance et flips à Paris](docs/v42/README.md) · [Sillage et tonneaux](docs/v43/README.md)

Dans le lanceur, sélectionne **Origine** pour faire cette comparaison. Dans [flight.cfg](flight.cfg), mets `acro_wash = 0` et `acro_roll = 0` pour retrouver la phase 4. Chaque option peut être testée séparément. Le réglage `acro_lift = 0` rétablit la phase 3 et `acro_drive = 0` la phase 2. Les [deux courbes TII](docs/v39/README.md#essayer-les-réglages) restent facultatives. Relance le jeu après une modification.

</details>

Dans le [lanceur bilingue](#lanceur-bilingue), laisse le moteur sur **Auto**, choisis une carte puis appuie sur **Espace** pour décoller. Depuis les sources, ouvre le lanceur avec `./jouer.sh`.

## Choisir un moteur

Depuis la 0.19, le lanceur permet de choisir entre [OpenGL](docs/v21/README.md) et [SDL3 GPU / Vulkan](docs/v36/README.md). Les deux moteurs partagent les trois cartes, les cinq modes de vol et la simulation à 480 Hz.

| Pour… | Choisis… |
|---|---|
| Voler en FPV au milieu de la circulation, changer la météo ou allumer les décorations de Noël | **Vulkan · Équilibré** adapte la définition de la scène en cours de vol. |
| Courir les [21 chronos urbains](#défis-chrono-à-paris-et-perth) sur PC | **Auto** utilise Vulkan si disponible. OpenGL accepte aussi ces courses. |
| S’entraîner à l’école, parcourir le lac en contre-la-montre ou relire un vol dans la Blackbox | **OpenGL** pour le parcours du lac et les **Outils**. |

- **Lanceur 0.19** · Le bouton de décollage indique le moteur et la qualité du vol. Les quatre profils sont accessibles à la souris, au clavier et à la manette.
- **Vulkan 0.18** · Le profil Moyen anticipe les prochains quartiers et suit les véhicules proches pour stabiliser leur image. En cas de surcharge prolongée, il réduit d’abord les reflets. Les instruments restent en résolution native.
- **Paris** · Le recalage de [25 ensembles monumentaux et huit ponts](docs/v17/README.md) s’accompagne de [corrections du relief](docs/v18/README.md), notamment sous les ponts. [Bastille](docs/v24/bastille.md), [le Sacré-Cœur et les illuminations](docs/v25/README.md) et [les arbres](docs/v26/README.md) ont reçu une seconde passe. Le [filtre temporel](docs/v19/README.md) réduit le scintillement des routes à Paris et Perth.
- **Perth et Val d’Or** · À [Elizabeth Quay](docs/v27/README.md#perth), suis le ferry sous la passerelle ou remonte vers les rues du centre. Au [lac](docs/v27/README.md#lac-alpin), pars du ponton sud pour le slalom, puis cherche les kayaks près du chalet.
- **Près du sol et de l’eau** · Les [collisions](#quand-le-drone-heurte-un-obstacle) tiennent compte du mouvement des passants, des véhicules et des bateaux. Sur les trois cartes, le [souffle des hélices](docs/v28/README.md) déforme les reflets en vol bas.
- **Son** · Les moteurs, le vent, la pluie et les bruits de proximité accompagnent huit adaptations de partitions du domaine public. [Écouter les huit pistes](docs/v29/IKAROS-Selection.mp3) · [Écouter le mix en vol](docs/v29/IKAROS-Vol.mp3)

### Trois cartes en images

[Galerie des cinq quartiers de Perth, du Val d’Or et mesures des reflets](docs/v34/README.md)

| [Val d’Or](#le-premier-quart-dheure) | [Perth](#voler-à-perth) | [Paris](#voler-à-paris) |
|:---:|:---:|:---:|
| [![Le drone au-dessus du lac entre les deux rives boisées](docs/media/flight-019/images/val-or.webp)](docs/media/flight-019/images/val-or.webp) | [![La Swan et les tours de Perth au soleil couchant](docs/media/flight-019/images/perth.webp)](docs/media/flight-019/images/perth.webp) | [![La façade et la coupole du palais Garnier](docs/media/flight-019/images/garnier.webp)](docs/media/flight-019/images/garnier.webp) |
| [![Un anneau de slalom dans l’axe du drone](docs/media/flight-019/images/slalom.webp)](docs/media/flight-019/images/slalom.webp) | [![En approche de la passerelle éclairée d’Elizabeth Quay](docs/media/flight-019/images/sport.webp)](docs/media/flight-019/images/sport.webp) | [![Virage le long de la tour Eiffel à l’heure bleue](docs/media/flight-019/images/tour-eiffel.webp)](docs/media/flight-019/images/tour-eiffel.webp) |
| [![Kayak et sillage près du chalet](docs/v27/lac-kayak.webp)](docs/v27/lac-kayak.webp) | [![Ferry devant la passerelle d’Elizabeth Quay](docs/v27/perth-ferry.webp)](docs/v27/perth-ferry.webp) | [![Sacré-Cœur sous la neige à l’heure bleue](docs/v25/montmartre.webp)](docs/v25/montmartre.webp) |
| 2 pontons et 3 anneaux | 113 km² et 6 départs | Environ 62,85 km² et 95 départs |

Le tableau indique les zones de vol et les départs de la 0.70.0-rc.1. Clique sur une capture pour l’agrandir. Les deux premières rangées proviennent du [tournage sous OpenGL](docs/media/flight-019/README.md). La dernière montre les trois cartes sous Vulkan en 1 920 × 1 200.

<details>
<summary>Six vols à essayer depuis le terminal</summary>

| Vol | Commande depuis la racine du dépôt |
|---|---|
| Paris, Rivoli côté Châtelet | `./jouer.sh --vulkan --balanced --paris 19` |
| Paris, Saint-Gervais et la rue François-Miron | `./jouer.sh --vulkan --balanced --paris 32` |
| Paris, de la Bastille vers le boulevard Morland | `./jouer.sh --vulkan --balanced --paris 41` |
| Perth, départ à Elizabeth Quay | `./jouer.sh --vulkan --balanced --perth 1` |
| Val d’Or, départ au lac | `./jouer.sh --vulkan --balanced --lac 1` |
| Défi chronométré sous les arcades de Rivoli en OpenGL | `./jouer.sh --rivoli` |

Les cinq premières commandes lancent un vol libre. Pour courir à Rivoli sous Vulkan, ouvre **Vol → Défis chrono** dans le lanceur.

Les options `--vulkan` et `--sdl-gpu` sont équivalentes. `--balanced` active la définition adaptative et le filtre temporel sans plafond logiciel. L’option historique `--medium` garde une limite de 60 i/s et le filtre temporel. Les deux démarrent sous un ciel dégagé en vol libre et en démo. Les mesures de référence conservent leur météo propre. `--noel` ajoute l’heure bleue avec neige à Paris et au lac, ciel dégagé à Perth. [Guide Vulkan](docs/v24/README.md) · [Paris en mouvement sous OpenGL](docs/v21/README.md) · [Galerie locale](docs/v21/paris.html)

</details>

## Démarrage rapide

### Lanceur bilingue

Depuis les [sources](#compiler-le-jeu), lance **`./jouer.sh --menu`** ou **`./jouer.sh --deck`** sur Steam Deck. Le script compile le jeu au premier démarrage. L’[AppImage et le Flatpak](#jouer-sans-compiler) incluent déjà le lanceur. **L** bascule entre français et anglais.

> **Premier lancement** · Depuis les sources, la compilation peut prendre quelques minutes selon ta machine. Le premier vol peut aussi prendre plus de temps pendant la mise en cache des shaders par le pilote graphique, y compris avec l’AppImage et le Flatpak.

**The First Flight** accompagne les compilations longues. Au premier lancement depuis les sources, le terminal indique la construction du lecteur, puis le bandeau sous le film en 720p affiche les tâches terminées. Le menu prend la main dès qu’il est prêt. **Échap**, **Espace**, **Rond** ou **B** passent le film. Pour voir les 78 secondes en entier, utilise **F7** ou **L1 / LB** depuis l’accueil. Active ou désactive la lecture automatique avec **F8** ou **R1 / RB**.

**Choix du moteur.** Sur PC, **Auto** privilégie **Vulkan** en qualité **Équilibré**. Le vol libre classique peut basculer sur OpenGL en cas d’échec avant la première image. Sur Steam Deck, **Auto** privilégie OpenGL. **Ma rue, les défis photo et le suivi de train nécessitent Vulkan.** Si ton profil impose OpenGL, change le moteur depuis le plan de vol.

**Première sortie sous le pont d’Iéna.** Depuis l’accueil, appuie sur **I** pour ouvrir **Découvrir Iéna**, puis sur **Espace** pour lancer le vol. Au départ parisien n° 1, monte à 2 m en GPS. Vise une arche voisine de la pile qui fait face au ponton. Les quatre angles dorés indiquent le passage sous Vulkan. **G**, **L1 + Rond** ou **LB + B** affichent ou masquent le guide. Après le pont, essaie le chrono avec **F4**, **L1 + Carré** ou **LB + X**.

### Choisir une activité

Depuis l’accueil, clique sur une carte ou utilise la croix directionnelle, puis **Entrée**, **Croix** sur DualSense ou **A** sur Xbox. Depuis les sources, tu peux aussi ouvrir une activité directement avec `./jouer.sh --menu` suivi d’une seule option du tableau. Pour décoller depuis le plan, appuie sur **Espace**, **Options** ou **Start**.

| Depuis l’accueil | Activité | Option après `--menu` |
| --- | --- | --- |
| **M** ou **L3** · Suivre la ligne 2 | [Dernière rame](docs/metro/README.md), de Barbès à La Chapelle en Sport | `--derniere-rame` |
| **I** · Découvrir Iéna | Vol guidé en GPS sous le pont d’Iéna, au départ 01 | Depuis l’accueil |
| **U** · Entrer dans le tunnel | **G** pour le vol libre au départ 95 ou **S** pour le sprint de huit portes | `--tuileries` pour le sprint |
| **V** · Préparer mon vol | Choisir le départ, puis chercher une destination à Paris | `--navigation` ou `--ma-rue` |
| **C** · Contre-la-montre | [19 chronos à Paris et 2 à Perth](#défis-chrono-à-paris-et-perth) | `--verrieres`, `--ventre`, `--sentier`, `--tuileries` ou `--cathedrale` |
| **D** · Défis photo | **J** ouvre Paris Mystère, **H** sélectionne L’heure bleue | `--paris-mystere` ou `--heure-bleue` |
| **T** · Suivi de train | Suivre une rame au départ de Saint-Lazare | `--saint-lazare` |
| **K** · Passeport du pilote | Profil, palmarès, album et carte de Paris | `--passeport` |
| **P** · Plan de vol et réglages | Retrouver la dernière activité et ajuster ses réglages | Depuis l’accueil |

**Paris Mystère.** Choisis l’une des 50 vignettes avec les flèches. Pour changer de page, utilise **Page suivante / précédente**, **Carré** ou **X**. Appuie sur **Entrée**, puis choisis l’aide avec **← / →**. Le mode **Touriste** donne le nom et le cap, **Explorateur** propose une énigme et une distance, **Photographe** te laisse la photo seule. Un indice (**I**, **Triangle** ou **Y**) coûte une étoile d’autonomie. La note du cliché reste indépendante.

Une fois en vol, **B**, **L1 + Haut** ou **LB + Haut** basculent entre GPS et Sport. Le rappel « GPS conseillé » laisse le choix au pilote. Dans la zone, garde le centre du sujet visible. L’anneau vert et « Photo prête » confirment que tu peux valider la mission. **Entrée**, **F12** ou **Croix / A** déclenchent la prise de vue. Un cadrage précis et stable rapporte davantage de points. Un cliché pris hors défi reste enregistré. **M** ou **L3** ouvre le carnet en vol. Après une réussite, choisis une nouvelle énigme avec **N** ou **R1 / RB**.

**L’heure bleue.** Décolle du Trocadéro en GPS. Vise 150 m au-dessus de la Seine, garde la tour Eiffel entière dans le cadre et stabilise-toi trois secondes. Déclenche avec **Entrée**, **F12** ou **Croix / A** pour enregistrer un PNG sans interface.

**Dernière rame.** Depuis le plan, **M** montre la courbe et le freinage. Garde environ 6 m entre le drone et la cabine arrière. [Suivi, score et relecture](docs/metro/README.md#premier-essai).

**Départ de Saint-Lazare.** En vol, appuie sur **Entrée** ou **Croix / A** pour déclencher le départ. Après trois secondes à quai, garde la cabine arrière dans le viseur à environ six mètres pendant 25 secondes en Sport. Le score tient compte du suivi, du cadrage, de la distance et de la fluidité.

**Passeport du pilote.** Depuis l’accueil, ouvre le passeport hors ligne avec **K**, **Triangle** ou **Y**. Change d’onglet avec **Tab** ou **L1 / R1** (**LB / RB** sur Xbox). Dans le palmarès, choisis l’un des **74 défis** et appuie sur **Entrée** ou **Croix / A** pour le préparer. Une même énigme réussie à plusieurs niveaux compte une seule fois dans la progression. Le grade ne verrouille aucun défi.

Le profil propose un défi compatible avec le moteur choisi. **21 chronos** fonctionnent sous OpenGL et Vulkan. Les **50 lieux photo**, **L’heure bleue** et **les deux suivis de train** nécessitent Vulkan. Après les 21 chronos sous OpenGL, le passeport propose un record à battre. Tous tes résultats restent visibles, même si tu changes de moteur.

Ouvre directement le profil avec `./jouer.sh --passeport`. Si une mission réservée à Vulkan ne démarre pas, choisis **V** pour préparer un vol libre sous OpenGL, **C** pour un chrono ou **P** pour revoir le plan. Le lanceur conserve ta préférence graphique.

### Préparer un départ et naviguer

**Ma rue.** Essaie `./jouer.sh --menu --ma-rue` pour commencer rue Montorgueil. Appuie sur **N** pour rechercher une autre voie, choisis une position sur la carte, puis règle la hauteur entre 2 et 30 m au-dessus du sol et le cap. **Espace** lance un stationnaire GPS si la zone est libre. En cas d’obstacle, **F** ou **R3** montre un point voisin. **Entrée** le garde et **Échap** annule. Si la suggestion est un départ officiel, **F** le sélectionne directement. La recherche porte sur les noms de voie. Le choix de l’emplacement précis se fait sur la carte.

**Changer de destination en vol libre.** Ouvre la carte avec **M**, puis la recherche avec **N**. Sur DualSense, utilise **L1 + Create**, puis **Carré**. Sur Xbox, utilise **LB + View**, puis **X**. Choisis parmi 5 358 voies et 90 repères parisiens. **F2** ajoute ou retire un favori et **Tab** filtre la liste. Confirme avec **Entrée** et referme la carte pour reprendre le vol. Le guidage indique une direction à vol d’oiseau.

**Carte des départs.** Depuis le plan de vol à Paris ou à Perth, clique sur la miniature à droite ou appuie sur **M** ou **L3** pour agrandir la carte hors ligne. **Liste** masque ou réaffiche les lieux et l’aperçu FPV. **M** ou **Échap** revient au plan de vol. Paris propose 95 départs prédéfinis, du **01 · Pont d’Iéna** au **95 · Tunnel des Tuileries**.

[![Plan de vol de Paris avec la miniature cliquable à droite](docs/v103/plan-de-vol.png)](docs/v103/carte-de-vol.png)

- **Ctrl + F** recherche un lieu, un numéro ou un défi. Les accents sont facultatifs. **Tab** fait défiler les filtres et **F** ajoute ou retire un favori. Avec une manette, utilise **Triangle / Y** pour les filtres et **L3** pour les favoris.
- Zoome avec la molette ou les flèches gauche et droite. Fais glisser la carte agrandie, ou parcours les lieux avec les flèches haut et bas. **C** change de ville.
- Survole un repère pour voir son [aperçu FPV](docs/v73/README.md). **P** ou le stick droit **R3** permet de le mettre en pause ou de le revoir. À Paris, les départs 1 à 55 ont une vidéo. De 56 à 95, un plan rapproché situe le départ en vol libre.
- Clique une fois pour garder le lieu sélectionné. Choisis **Vol libre** ou le défi en orange. Pour t’entraîner, sélectionne **Reprise 2** ou **Reprise 3**, puis valide le défi. **S** fait défiler les secteurs. De retour au plan de vol, **Espace** lance la session. Au Val d’Or, utilise la liste **Départ**.

Dans **Vol**, utilise les touches **1 à 4** pour préparer une **Balade** (GPS et FPV), un vol **Sport** (poursuite), une session **Acro** (FPV sans stabilisation) ou une **Démo** (cinéma). **Carré** sur DualSense et **X** sur Xbox font défiler ces profils. Le vol attend ta validation.

1. Dans **Vol**, règle le moteur, la qualité, la carte, l’activité et le départ. En vol libre, choisis ton mode de pilotage et ta caméra. Vulkan propose **Poursuite**, **FPV**, **Cinéma** et **Verticale** sur les trois cartes. Essaie **Vulkan → Paris → Vol libre → 12** pour partir à Notre-Dame. Les [défis urbains](docs/v72/README.md) acceptent aussi les trois profils Extrême. Le parcours chronométré du lac utilise OpenGL.
2. Dans **Image**, choisis le plein écran et la qualité. Sous Vulkan, **Éco** réduit la charge, **Équilibré** adapte la définition et **Standard** conserve la définition native. Les [profils Extrême](docs/v70/README.md) partagent le même éclairage cinématique. Ils augmentent la définition de la scène et du reflet avant de ramener l’image à la taille de l’écran.

   | Sur un écran de 1 920 × 1 200 | Définition interne | Option Vulkan |
   | --- | --- | --- |
   | Extrême 110 % | 2 112 × 1 320 | `--extreme-110` |
   | Extrême 125 % | 2 400 × 1 500 | `--extreme-125` |
   | Extrême 150 % | 2 880 × 1 800 | `--extreme-150` |

   **Image → FPS max** propose **Sans limite** par défaut, **60 i/s** ou **120 i/s** sous Vulkan et OpenGL. Ce plafond logiciel est indépendant du compteur FPS. La physique reste à 480 Hz.

   Dans **Environnement**, règle la lumière, la météo et le vent. Le réglage initial est **Ciel dégagé**. Si tu as déjà choisi une autre météo, le lanceur la reprend lorsque la carte et le moteur le permettent. En vol, **F5** change la météo sous Vulkan sur les trois cartes et sous OpenGL à Paris. Perth exclut la neige.

3. Dans **Audio**, choisis une musique adaptative, constante ou coupée. Règle son volume séparément du volume général. Choisis une **Première piste**, puis **Écouter un extrait** pour tester le mix pendant 15 secondes.
4. **Commandes** regroupe la langue, les vibrations et les gâchettes DualSense. **Outils** ouvre les outils OpenGL, dont l’école, l’atelier, la Blackbox, la calibration des sticks et le profil Acro.
5. **Physique FPV** règle le comportement du drone en vol libre Acro. Choisis **Préparer un vol libre Acro / FPV** pour conserver la carte et le départ et passer au pilotage manuel.
6. L’onglet [**Radio**](docs/joysticks/README.md) permet de sélectionner un joystick ou une radiocommande de simulateur à quatre axes, de choisir le Mode 1, 2, 3 ou 4 et d’étalonner les deux manches. Vérifie les mouvements à l’écran et choisis **Enregistrer**. **Auto · Manettes** conserve les commandes habituelles.
7. L’onglet affiche aussi la liaison détectée. Dans [**Radio → Interrupteurs**](docs/joysticks/README.md#connexion-et-interrupteurs), affecte un bouton ou un axe auxiliaire à l’armement, au mode suivant ou au redémarrage du vol. Vérifie les entrées en direct et enregistre ton profil.

En vol libre sous Linux, clique sur **Décoller**. L’[écran de chargement](docs/v75/README.md) indique le lieu choisi, le moteur et le profil. La barre avance par étapes jusqu’à la première image du vol. Chaque étape peut prendre plus ou moins de temps selon la carte et les shaders déjà en cache.

| Dans le plan de vol | Clavier | DualSense | Xbox |
|---|---|---|---|
| Choisir un profil de vol | 1 à 4 | Carré | X |
| Changer d’onglet | Maj + Tab / Tab | L1 / R1 | LB / RB |
| Parcourir et régler | Flèches | Croix directionnelle ou stick gauche | Croix directionnelle ou stick gauche |
| Valider / revenir | Entrée / Échap | Croix / Rond | A / B |
| Changer de langue | L | Triangle | Y |
| Lancer le vol ou valider la liste ouverte | Espace | Options | Start |
| Quitter le vol et revenir aux paramètres du lanceur | Échap puis **B** | Options puis **Carré** | Start puis **X** |

**Mets d’abord le vol en pause.** En vol, **B** au clavier bascule entre Sport et GPS, et **Carré** ou **X** recommence le vol. En pause, ces mêmes commandes ramènent aux paramètres du lanceur sous Vulkan et OpenGL. Pour reprendre le même vol depuis la pause, appuie de nouveau sur **Échap**.

**F11** bascule le lanceur en plein écran. Le réglage **Image → Plein écran** vaut aussi au retour du vol. Sur Hyprland, le premier démarrage privilégie le plein écran. Pour jouer sans terminal, ouvre le raccourci **IKAROS**.

Le lanceur enregistre tes choix dans `local/launcher.cfg` au lancement d’une session et à la fermeture du menu. À la sortie d’un vol Vulkan, le lanceur retient la dernière caméra choisie. Les autres changements en vol restent temporaires. Ouvrir un outil OpenGL conserve le moteur choisi pour le prochain vol. Chaque carte garde son dernier départ libre. Si ton ancien profil impose un moteur, sélectionne **Auto** pour activer le secours. [Détails sur la bascule et les caméras](docs/v32/README.md#bascule-automatique).

**Lancement direct** · Ces commandes ignorent les réglages du lanceur. **`./jouer.sh --opengl`** ouvre le menu classique, **`./jouer.sh --paris`** démarre sur la Seine avec OpenGL et **`./jouer.sh --vulkan --balanced --paris 12`** démarre à Notre-Dame avec Vulkan.

**Raccourci facultatif** · Après le premier lancement, exécute `./packaging/linux/raccourci.sh` pour ajouter **IKAROS** au menu des applications de ton compte. Le raccourci pointe vers ce dépôt. Relance le script si tu déplaces le dossier ou utilise `./packaging/linux/raccourci.sh --remove` pour le retirer.

Pour un raccourci dans le dossier du jeu, utilise `./packaging/linux/raccourci.sh --local`. Le fichier `IKAROS.desktop` pointe vers ce dépôt.

**Si le lanceur ne s’ouvre pas** · Exécute `./jouer.sh --menu --check-display` dans un terminal. Le test ouvre brièvement le menu, indique le pilote vidéo et le moteur 2D de SDL, puis se ferme sans modifier tes préférences. Le correctif de l’erreur `Window framebuffer support not available` utilise une texture SDL pour afficher le menu. Pour accéder directement au jeu, utilise `./jouer.sh --opengl` ou `./jouer.sh --vulkan --balanced --paris`.

### Jouer sans compiler

**IKAROS 0.70.0-rc.1 · Linux x86-64**

Choisis le paquet et le fichier de contrôle de la [même préversion](https://github.com/Nide96/IKAROS/releases/tag/v0.70.0-rc.1). Pour conserver la [version stable](https://github.com/Nide96/IKAROS/releases/latest), garde son AppImage ou sélectionne la branche Flatpak `stable`. [Compiler depuis les sources](#compiler-le-jeu).

[Fiche de la version 0.70.0-rc.1](https://github.com/Nide96/IKAROS/releases/tag/v0.70.0-rc.1) · [Tests Linux](https://github.com/Nide96/IKAROS/actions/workflows/linux.yml) · [Archives 0.54.0](https://github.com/Nide96/IKAROS/releases/tag/v0.54.0)

Choisis **un seul paquet**. Les deux incluent le lanceur bilingue, les trois cartes et les deux moteurs. Paris compte **95 départs**. Le passeport regroupe **74 défis**, dont **19 chronos à Paris et 2 à Perth**. Vulkan nécessite un pilote compatible. Le second moteur utilise OpenGL 3.3 et EGL.

**Premier vol.** Même avec l’AppImage ou le Flatpak, le pilote graphique peut prendre un peu de temps pour préparer et mettre en cache les shaders adaptés à ton GPU. Les lancements suivants sont généralement plus rapides. Une mise à jour du jeu ou du pilote peut relancer cette étape.

| Téléchargement | Prérequis |
|---|---|
| [AppImage](https://github.com/Nide96/IKAROS/releases/download/v0.70.0-rc.1/IKAROS-0.70.0-rc.1-x86_64.AppImage) | glibc 2.36 et libstdc++ de GCC 12 ou versions ultérieures. [Installation sur Steam Deck](#steam-deck) |
| [Flatpak](https://github.com/Nide96/IKAROS/releases/download/v0.70.0-rc.1/IKAROS-0.70.0-rc.1-x86_64.flatpak) | Flatpak 1.16 ou plus récent avec Flathub configuré |

Télécharge [SHA256SUMS](https://github.com/Nide96/IKAROS/releases/download/v0.70.0-rc.1/SHA256SUMS) dans le même dossier que le paquet. Ouvre un terminal dans ce dossier et vérifie que le nom du fichier choisi est suivi de **OK**.

```bash
LC_ALL=C sha256sum --check --ignore-missing SHA256SUMS
```

**AppImage** · Rends le fichier exécutable et ouvre le lanceur.

```bash
chmod +x IKAROS-0.70.0-rc.1-x86_64.AppImage
./IKAROS-0.70.0-rc.1-x86_64.AppImage
```
Sans FUSE, ajoute `--appimage-extract-and-run` après le nom de l’AppImage.

**Profil commun aux branches Flatpak.** Cette préversion utilise `rc`. Ferme l’autre version avant de jouer. Pour revenir à la stable, utilise `flatpak run --user --branch=stable io.github.Nide96.IKAROS`. [Choisir sa branche](packaging/linux/README.md#flatpak-branches-and-shared-profile)

**Flatpak** · La première installation peut télécharger la plateforme Freedesktop 25.08. Le jeu reste hors ligne et l’instructeur HTTP local est désactivé dans ce format.

```bash
flatpak install --user --bundle IKAROS-0.70.0-rc.1-x86_64.flatpak
flatpak run --user --branch=rc io.github.Nide96.IKAROS
```

L’option `--diagnostic` affiche le pilote SDL, le GPU et la qualité retenue. `--check-maps` enregistre quatre captures de contrôle. Les données utilisateur sont sous `$XDG_DATA_HOME/ikaros` (par défaut `~/.local/share/ikaros`) pour l’AppImage et `~/.var/app/io.github.Nide96.IKAROS/data/ikaros` pour le Flatpak. Les sauvegardes du projet source restent dans son dossier. [Fabrication et vérification des paquets](packaging/linux/README.md)

### Steam Deck

**Le pilotage est prévu avec les deux sticks intégrés, sans manette externe.** Le support reste expérimental. Les [tests SDL](tests/xbox.cpp) simulent une manette Xbox avec le profil Deck. Il reste à vérifier Steam Input, les performances et la sortie de veille sur une vraie console.

1. En mode Bureau, enregistre l’[AppImage](#jouer-sans-compiler) dans un dossier permanent. Vérifie son empreinte et rends-la exécutable avec la commande `chmod` ci-dessus.
2. Dans Steam, ouvre [Jeux → Ajouter un jeu non Steam à ma bibliothèque](https://help.steampowered.com/fr/faqs/view/4B8B-9697-2338-40EC). Clique sur **Parcourir**, sélectionne l’AppImage et ajoute-la. Le jeu est natif Linux. Laisse la compatibilité Proton désactivée.
3. Reviens en mode Jeu. Pour IKAROS, choisis le modèle **Manette** dans Steam Input. Lance le jeu et ouvre **Commandes → Calibration et profil Acro**. Vérifie que chaque stick et chaque gâchette réagissent, puis relâche-les avant de décoller.

| Pilotage en GPS ou Sport | Commande sur le Deck | Indication en jeu |
|---|---|---|
| Monter ou descendre | Stick gauche, haut / bas | Stick gauche vertical |
| Pivoter sur place | Stick gauche, gauche / droite | Stick gauche horizontal |
| Avancer ou reculer | Stick droit, haut / bas | Stick droit vertical |
| Se déplacer latéralement | Stick droit, gauche / droite | Stick droit horizontal |
| Passer en Sport ou revenir en GPS | Maintenir L1 et appuyer sur le haut de la croix directionnelle | LB + Haut |
| Freiner | Maintenir R2 à fond | RT |
| Descendre en douceur | Maintenir L2 avec le stick gauche au neutre | LT |
| Changer de caméra, dont la vue FPV | Y | Y |
| Ouvrir le mode Photo en vol | R1 | RB |

Au premier lancement sur Deck, le jeu vise 1280 × 800 en plein écran avec le profil **Équilibré** et une résolution adaptative. Si le profil manque, place `--deck` en tête des options de lancement de Steam, par exemple `--deck --paris`. Si les sticks ne répondent pas, vérifie le modèle Steam Input. L’option `--deck` seule ne crée aucune manette.

### Compatibilité Linux

**Résultats historiques** · Le tableau ci-dessous concerne la [préversion 0.13.0-rc.1](https://github.com/Nide96/IKAROS/actions/runs/50508494392). Les tests automatisés utilisaient le rendu logiciel de Mesa pour vérifier le menu et les trois cartes. Ils ne mesuraient pas les FPS sur GPU.

| Environnement x86-64 | Vérifications réussies |
|---|---|
| Debian 12 | Compilation, 16 tests CTest, lancement de l’AppImage sans FUSE et rendu des trois cartes |
| Debian 13, Ubuntu 24.04, Fedora 43 | Lancement et rendu des trois cartes avec l’AppImage extraite dans un conteneur par distribution |
| Ubuntu 24.04 | Ouverture d’une fenêtre SDL sous X11 (Xvfb) et Wayland (Weston sans écran) |
| CachyOS | Essai local de l’AppImage publiée sans FUSE, lancement et rendu des trois cartes |
| Flatpak, Freedesktop 25.08 | Installation, lancement et rendu des trois cartes dans le bac à sable |

### Compiler le jeu

**Prévois quelques minutes pour la première compilation**, selon la puissance de ta machine. IKAROS compile le jeu, prépare les cartes et, si Vulkan est activé, compile les shaders. Tu peux suivre la progression dans le terminal, puis sous le film. Laisse le lanceur ouvert jusqu’à l’apparition du menu.

Sur Linux x86-64, installe les [dépendances de compilation](#lancer-le-jeu). Dans le dossier des sources que tu souhaites compiler, vérifie le numéro de version puis lance le jeu. Pour cette version, la première commande doit afficher **0.70.0-rc.1**.

```bash
cat packaging/linux/VERSION
./jouer.sh
```

Le lanceur s’ouvre sur l’accueil. **I** sélectionne le [vol guidé à Iéna](docs/v154/README.md#premier-passage-à-iéna). Depuis un terminal, `./jouer.sh --cathedrale` prépare directement le parcours Tuileries · Notre-Dame.

Le [lanceur bilingue](#lanceur-bilingue) nécessite une révision contenant `src/menu/`. CMake active Vulkan s’il détecte **SDL 3.4 ou plus récent** et **`glslc`** (Shaderc). Un pilote Vulkan est nécessaire pour jouer avec ce moteur. Sans ces dépendances, **Auto** utilise OpenGL. Si la compilation de Vulkan échoue, `./jouer.sh` essaie de construire le lanceur et OpenGL seuls.

Le premier lancement reconstitue les grandes cartes depuis `assets/parts/` et vérifie leur intégrité avec SHA-256. À titre indicatif, la 0.30.0 demandait environ 5 Go pour un clone superficiel, les cartes assemblées et la compilation. L’espace utilisé varie selon les outils et leurs caches. Git LFS, Blender et le téléchargement des sources géographiques sont inutiles pour jouer.

Pour retrouver [Elizabeth Quay à l’heure bleue](docs/media/perth-blue-hour.jpg), lance `./jouer.sh --perth 2 100`. Avec le profil Élevé, appuie sur **L** pour passer à l’heure bleue, **C** pour la vue FPV et **Espace** pour décoller. Pour démarrer sur la Seine, lance `./jouer.sh --paris`.

Le moteur simule le vol à **480 Hz**. Choisis l’un des [cinq modes de pilotage](#modes), change de caméra en vol et, sous OpenGL, retrouve ta trajectoire dans la [Blackbox](#second-wind).

[Menu classique OpenGL](docs/v14/menu.png) · [Vidéo des collisions](docs/v13/collisions.mp4) · [Essais et mesures](#essais-et-mesures) · [Journal du projet](docs/JOURNAL.md)

## Xbox expérimental

Les manettes identifiées par SDL3 comme Xbox 360 ou Xbox One, y compris les modèles Series reconnus dans cette famille, activent automatiquement les indications Xbox. En sélection automatique, le jeu utilise la première manette compatible. En cas de déconnexion pendant le pilotage, il se met en pause. Après connexion, relâcher les sticks et les deux gâchettes avant de reprendre.

Dans **Manette et réglages**, vérifier les sticks, LT et RT. **X** lance la calibration, **A** valide et **Y** teste les vibrations si SDL les propose. **RB** remplace le clic du pavé tactile pour la photo, y compris pendant une collision. En pause, **RB** ouvre les réglages. En relecture, **A** suspend ou reprend la lecture et **B** la ferme.

Les essais automatisés utilisent trois périphériques virtuels SDL et un témoin générique. Les liaisons USB et Bluetooth, le ressenti des vibrations et les variantes de pilotes restent à confirmer sur de vraies manettes. Les gâchettes adaptatives restent réservées à la DualSense.

[Voir les réglages Xbox](docs/v14/xbox.png)

## Crédits et licences

**Auteur** · [Nide96](https://github.com/Nide96) a conçu et testé IKAROS, son quatrième défi avec Astra 6.3. **Contributeur IA** · Codex (OpenAI) a participé au développement, aux tests et à la documentation. [Détail des contributions](CREDITS.md#auteur-et-contributions)

Le code original est sous [licence MIT](LICENSE). Les modèles, photographies, textures et bases géographiques gardent leurs conditions propres. Consulter les [crédits complets](CREDITS.md) avant de les redistribuer.

- **Vol Acro** · Calibration et contrôle sur 18 vols de [TII Racing](https://github.com/tii-racing/drone-racing-dataset/releases/tag/v3.0.0), données [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). [Comparaisons avec RotorPy et libfpv](docs/v38/README.md).
- **Paris** · © IGN, © Immergis pour la Ville de Paris via Panoramax IGN, Licence Ouverte 2.0. Données de la Ville de Paris et © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), ODbL 1.0. Modèles © 2026 Codriver / 9570-6198 Québec inc., CC BY 4.0. [Notice de Paris](assets/paris/NOTICE.txt).
- **Perth** · [Perth Synthetic Reality](https://github.com/elcronos/perth-synthetic-reality) par elcronos et ses contributeurs. Base adaptée © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), ODbL 1.0. Sources complémentaires de la City of Perth, de Microsoft, de Copernicus et de Poly Haven. [Notice de Perth](assets/perth/NOTICE.txt).
- **Musique en vol** · Huit adaptations de partitions du domaine public transcrites par les contributeurs de The Mutopia Project. [Œuvres, éditions et crédits](CREDITS.md#musique-et-bruitages-du-jeu)
- **[Du Val d’Or à la tour Eiffel](docs/media/flight-019/README.md) · 2 min 58** · Une composition électronique originale accompagne le son des moteurs du simulateur. [Crédits du film](docs/media/flight-019/CREDITS.txt)
- **Film original · 2 min** · Edvard Grieg, *Dans l’antre du roi de la montagne*, Peer Gynt, suite n° 1, op. 46, IV. [Adaptation instrumentale pour IKAROS](tools/grieg.py) d’après la partition pour piano du domaine public, édition Peters, cotage 9563.

## Vol libre

À Paris, à Perth et dans le Val d’Or, le drone garde sa puissance quelle que soit la durée du vol. Le chrono et la distance parcourue remplacent la jauge de batterie. Sous OpenGL, la Blackbox conserve la consommation théorique et les 36 000 derniers échantillons, soit environ 20 minutes de relecture. Le premier parcours et les exercices conservent la décharge, la température et la chute de tension sous charge.

Le drone freine en arrivant au bord de la carte ou au plafond. On peut longer la limite et faire demi-tour. À Paris, le disque d’origine de 4 km de rayon, centré à l’est du pont d’Iéna, se prolonge le long du [faubourg Saint-Antoine jusqu’à Nation](docs/v63/paris-est.md). Avec les extensions vers [Stalingrad](docs/v82/canal.md), [Gambetta et la porte de Clignancourt](docs/metro/README.md), la zone de vol atteint **62,85 km²**. Vers Vincennes, le décor se poursuit au-delà de la limite. Il n’y a pas de coupure radio liée à la distance. Les collisions, les immersions et la pause en cas de perte de focus restent actives.

## Défis chrono à Paris et Perth

Depuis l’accueil, appuie sur **C** pour ouvrir la carte des chronos. Choisis un parcours et valide avec **Entrée**. **Espace** lance le vol. Les reprises des secteurs 2 et 3 permettent de s’entraîner hors classement. Pour préparer un tour depuis les sources, essaie `./jouer.sh --menu --verrieres`.

**Paris · Les deux parcours des Tuileries** · Choisis [Tuileries · Notre-Dame](docs/v147/README.md) pour les 12 balises ou **Tunnel des Tuileries** pour le sprint de huit portes. Chaque parcours a son propre record. Ces deux trajets portent le total à 21 chronos entre Paris et Perth. Le passeport suit 74 défis. Les 71 objectifs de la 0.54 suffisent toujours pour obtenir le grade « As du ciel ».

| Circuit Sport FPV | Distance approximative | Trajet |
| --- | ---: | --- |
| Les Trois Verrières | 400 m | Panoramas → Jouffroy → Verdeau |
| Le Ventre de Paris | 1 045 m | Saint-Eustache → Canopée → Ferronnerie → Châtelet |
| Les Secrets du Sentier | 816 m | Grand-Cerf → Bourg-l’Abbé → passage du Caire |

Sur ces trois circuits, franchis les huit anneaux dans l’ordre. La première porte turquoise démarre le chrono, les quatre balises bleues sont obligatoires et les trois portes dorées terminent chacune un secteur. Les sprints de Panoramas et du Grand-Cerf restent disponibles aux mêmes départs.

| Ville et repère | Parcours | Distance dans l’axe | Manœuvre |
|---|---|---:|---|
| Paris 01 | Rase-mottes à Iéna | 150 m | Descends à 2,4 m au-dessus de la Seine sous le pont, puis remonte. |
| Paris 17 | Arcades de Rivoli | 135 m | Passe la porte basse entre les piliers puis remonte sous le plafond. |
| Paris 20 | Percée de l’Étoile | 180 m | Perds 16 m pour traverser la grande arche de l’Arc de triomphe, puis remonte de 11 m. |
| Perth 01 | Passe du Quay | 135 m | Décale-toi à droite, puis reviens sous la passerelle d’Elizabeth Quay à 2,2 m de l’eau. |
| Perth 04 | Slalom de la Swan | 270 m | Vise 10 m à droite de l’axe, puis 10 m à gauche, face au centre-ville. |

**11 défis dans les passages couverts** · Avec le filtre **Vol libre**, sélectionne un départ parisien de **45 à 55** puis appuie sur **X** pour choisir son défi. Une fois en vol, **F4** bascule entre le chrono du passage et le vol libre.

| Départ | Parcours | Distance dans l’axe | Manœuvre |
| --- | --- | ---: | --- |
| 45 | Grand-Cerf · Passerelles | 98 m | Plonge sous les passerelles, puis remonte. |
| 46 | Bourg-l’Abbé · Sprint | 34 m | Vise la porte basse et redresse sous la voûte. |
| 47 | Panoramas · Slalom | 101 m | Serre à gauche chez Stern, puis reviens à droite. |
| 48 | Jouffroy · Horloge | 77 m | Monte vers l’horloge et replonge vers les losanges. |
| 49 | Verdeau · Bouquinistes | 64 m | Change de hauteur et de côté entre les libraires. |
| 50 | Vivienne · Mosaïques | 89 m | Descends côté Banque et remonte sous le berceau vitré. |
| 51 | Colbert · Rotonde | 71 m | Passe sous le porche avant de monter à gauche d’Eurydice. |
| 52 | Brady · Route des épices | 101 m | Descends devant Velan, puis remonte entre les lanternes. |
| 53 | Caire · Fil de soie | 181 m | Rase les étoffes, remonte sous le verre puis plonge vers la rue Saint-Denis. |
| 54 | Véro-Dodat · Damier | 77 m | Frôle le damier puis remonte sous la verrière centrale. |
| 55 | Prado · L’Équerre | 113 m | Freine avant la rotonde et vire à gauche sous la coupole. |

[Les deux défis et les médailles de Vivienne et Colbert](docs/v88/README.md)

[Carte des défis à Paris](docs/v103/carte-de-vol.png) · [Profil du slalom à Perth](docs/v56/swan-v1.png)

Sur les sprints, le drone attend en stationnaire, en **Sport FPV sans vent**. Franchis la porte turquoise pour démarrer le chrono, puis les trois portes dorées. **R** reprend le secteur en cours. Au bilan, **Entrée** relance le parcours complet. Vulkan et OpenGL partagent ton record et tes meilleurs secteurs pour chaque défi. Seuls les vols complets sans assistance comptent. Dans la **Blackbox** d’OpenGL, compare ta trace aux portes et appuie sur **N** pour refaire le défi.

**[Relecture FPV](docs/v154/README.md#comprendre-une-porte-manquée)** · Après un choc ou une porte manquée, reviens jusqu’à cinq secondes en arrière. **←** et **→** arrêtent l’image et déplacent la lecture de 0,25 s. **↓** reprend la lecture. **Espace**, **Triangle** ou **Y** permettent de passer au bilan et de revoir le vol.

**Quel secteur retravailler ?** Le bilan indique le plus gros retard par rapport à ton précédent record personnel complet, même si tu voles contre un fantôme importé. Quand un secteur est proposé, **R**, **Carré** ou **X** lancent un entraînement hors classement. **Entrée**, **Croix** ou **A** relancent le défi entier. Au premier essai, le bilan donne un conseil sans inventer d’écart.

**Médailles et fantômes** · Le lanceur affiche les temps du bronze, de l’argent et de l’or. Sous **Vol → Défis chrono → Fantôme**, choisis **Désactivé**, **Record personnel** ou **Importé**. Après un vol complet sans assistance, exporte le fantôme avec **E** ou **R1 / RB** au bilan Vulkan ou dans la Blackbox OpenGL. Dépose le fichier `.ikg` de `runs/partage/` sur le lanceur. Il sélectionne le parcours et le fantôme importé, tout en conservant ton record. [Mode d’emploi et chronos](docs/v71/README.md).

À la manette, **Carré** (Xbox **X**) alterne entre défi et vol libre sur la carte et reprend le secteur en vol. **Croix** (Xbox **A**) relance le parcours au bilan. En vol urbain sous Vulkan ou OpenGL, **F4**, **L1 + Carré** ou **LB + X** passent du défi au vol libre sur le site associé et inversement. Si le départ libre n’a pas de défi, tu rejoins les arcades de Rivoli à Paris ou Elizabeth Quay à Perth. Le menu classique conserve le raccourci **F4** sur la ligne Paris pour Rivoli.

## Voler à Paris

**Des Halles au canal** · Choisis le départ **21 · Les Halles**. Explore les douze boutiques au niveau de la rue, puis descends sous la Canopée jusqu’aux sept magasins du patio, côté rue Pierre-Lescot. Remonte ensuite la rue Montmartre ou la rue Montorgueil vers les Grands Boulevards. Pour longer le canal, choisis **44 · Canal Saint-Martin** ou lance `./jouer.sh --vulkan --medium --paris 44`.

[Panthéon, Invalides et Notre-Dame](docs/v20/README.md) · [Louvre, Opéra Garnier et Conciergerie](docs/v21/README.md)

**Paris en mouvement** · Choisis le départ **17 · Rivoli · Tuileries** en Vulkan Équilibré pour longer la piste cyclable et les [vitrines sous les arcades](docs/v67/README.md). Une seule [2 CV tricolore](docs/v65/trajet.md) parcourt une boucle de 9 km entre Rivoli, les Champs-Élysées et l’Opéra. Son point de départ varie d’une partie à l’autre. Aux Halles, observe [le guide qui attend son groupe](docs/v68/README.md). Boulevard de Sébastopol, suis la [file de voitures entre deux feux](docs/v69/README.md).

**Trains et métro** · [Douze rames](docs/v102/README.md) s’arrêtent 15 secondes à quai pour laisser monter et descendre les voyageurs. Observe la fermeture des portes au départ et l’inversion des feux en bout de voie. Les 47 quais doubles ont été élargis pour réduire l’écart avec les trains. Les tracés et horaires sont approximatifs. Quatre rames de métro parcourent les sections visibles de la ligne 1 à Bastille et de la ligne 5 à Austerlitz.

**Météo** · À Paris, **F5** alterne entre ciel dégagé, pluie, neige et météo variable dans les deux moteurs. Le cycle variable dure trois minutes en pilotage manuel et 30 secondes en démo Vulkan avec circulation.

[Comparer 33 monuments et ponts](docs/v17/monuments.html) · [Vols conseillés, données IGN et limites du calage](docs/v17/README.md)

[Comparer le relief, les ponts et les passages inférieurs](docs/v18/relief.html) · [Contrôles LiDAR et limites](docs/v18/README.md)

Choisis **Vol → Paris → Vol libre** ou lance `./jouer.sh --paris` pour voler directement avec OpenGL. La carte hors ligne propose **95 départs** sur environ **62,85 km²** de zone de vol. Les départs **10**, **11** et **14** te rapprochent du Louvre, de la Conciergerie et de l’Opéra Garnier. Les 30 premiers départs gardent leurs numéros de la 0.22. Pour voir Paris depuis le parvis du Sacré-Cœur, choisis le départ **42** avec `./jouer.sh --vulkan --balanced --paris 42`. Le départ **15** reste orienté vers la basilique.

**Où passer en FPV** · Choisis un repère sur la carte. Les départs 21 à 30 datent de la 0.22. La 0.40.0 ajoute les départs 44 à 59. En vol libre, les sites 56 à 95 affichent un plan rapproché à la place de l’aperçu vidéo.

| Départ | À essayer en FPV |
| --- | --- |
| [21 · Les Halles](docs/v57/halles.md) | Traverse le jardin Nelson-Mandela, plonge sous la Canopée et passe sous les deux passerelles du patio. |
| [22 · Centre Pompidou](docs/v58/beaubourg.md) | Remonte la Chenille rouge depuis la Piazza et vire vers la fontaine Stravinsky. |
| [23 · Sainte-Chapelle](docs/v60/cite.md) | Franchis le porche inférieur, puis longe les vitraux en remontant vers la flèche. |
| [24 · République](docs/v61/sculptures.md) | Pars du lion et monte en spirale jusqu’au rameau d’olivier de Marianne. |
| [25 · Bourse de Commerce](docs/v60/cite.md) | Frôle la verrière et fais le tour de la colonne Médicis. |
| [26 · Fontaine Saint-Michel](docs/v61/sculptures.md) | Aligne-toi entre les chimères, puis remonte vers l’archange. |
| [27 · Saint-Germain-l’Auxerrois](docs/v61/rives.md) | Traverse le porche et vire vers le beffroi. |
| [28 · Palais-Royal · Colonnes](docs/v61/rives.md) | Slalome entre les colonnes rayées de Buren. |
| [29 · Palais-Royal · Bassin](docs/v61/rives.md) | Rase le bassin et reviens le long des arcades du jardin. |
| [30 · Jardin du Luxembourg](docs/v61/rives.md) | Suis la margelle octogonale au ras des petits voiliers. |
| [31 · Palais d’Antin](docs/v63/reperes.md) | Longe la galerie vitrée, puis remonte au-dessus de la rotonde. |
| [32 · Saint-Gervais](docs/v63/reperes.md) | Remonte le long des colonnes de la façade avant de contourner le clocher. |
| [33 · Saint-Sulpice](docs/v63/reperes.md) | Entre sous une arcade et ressors de la loggia par une autre baie. |
| [34 · Tour Jean-sans-Peur](docs/v63/reperes.md) | Remonte le long des mâchicoulis vers les pignons de brique. |
| [35 · Saint-Germain-des-Prés](docs/v63/reperes.md) | Glisse sous le porche, puis contourne le clocher roman. |
| [36 · Val-de-Grâce](docs/v63/reperes.md) | Depuis la cour, grimpe vers la coupole et contourne le lanternon. |
| [37 · Chapelle de la Sorbonne](docs/v63/reperes.md) | Rejoins la cour et passe sous la galerie nord. |
| [38 · Saint-Étienne-du-Mont](docs/v63/reperes.md) | Suis les trois frontons avant de virer vers la tour Clovis. |
| [39 · Arènes de Lutèce](docs/v63/reperes.md) | Pars de la piste et ressors entre les gradins. |
| [40 · Place de la Nation](docs/v63/paris-est.md) | Contourne les lions du Triomphe de la République et vise les colonnes du Trône. |
| [41 · Place de la Bastille](docs/v63/paris-est.md) | Descends le grand escalier vers le port de l’Arsenal et suis le métro dans la courbe. |
| [42 · Parvis du Sacré-Cœur](docs/v73/butte.md) | Descends vers les fontaines du square Louise-Michel et remonte avec le funiculaire. |
| [43 · Place du Tertre](docs/v73/butte.md) | Passe entre les chevalets et les terrasses, puis dirige-toi vers la Maison Rose. |
| [44 · Canal Saint-Martin](docs/v82/canal.md) | Décolle quai de Jemmapes face à la passerelle Arletty et remonte les Récollets vers Louis-Blanc. |
| [45 · Grand-Cerf](docs/v85/vol.md) | Depuis la rue Dussoubs, suis les passerelles vers la rue Saint-Denis. |
| [46 · Bourg-l’Abbé](docs/v85/vol.md) | Entre depuis la rue de Palestro et négocie le coude sous le porche. |
| [47 · Panoramas](docs/v86/vol.md) | Pars de la rue Saint-Marc et longe Stern vers le boulevard Montmartre. |
| [48 · Jouffroy](docs/v86/vol.md) | Vire à gauche devant l’hôtel, puis à droite en bas des marches. |
| [49 · Verdeau](docs/v86/vol.md) | Vire à gauche sous le porche et rejoins Jouffroy par le sud. |
| [50 · Galerie Vivienne](docs/v88/README.md) | Depuis la rue des Petits-Champs, descends les marches et tourne à gauche devant la librairie Jousseaume. |
| [51 · Galerie Colbert](docs/v88/README.md) | Rejoins la rotonde, contourne la statue puis tourne à gauche pour sortir rue Vivienne. |
| [52 · Passage Brady](docs/v89/brady.md) | Entre côté faubourg Saint-Denis. À Strasbourg, décale-toi vers le sud pour rejoindre le passage piéton, puis poursuis vers le porche Saint-Martin. |
| [53 · Passage du Caire](docs/v91/caire.md) | Entre sous les trois reliefs puis prends la fourche à droite vers la rue Saint-Denis. |
| [54 · Galerie Véro-Dodat](docs/v93/vero.md) | Suis le damier de la rue du Bouloi à la rue Jean-Jacques-Rousseau. |
| [55 · Passage du Prado](docs/v93/prado.md) | Vire à gauche sous la coupole et sors rue du Faubourg-Saint-Denis. |
| 56 · Montorgueil | Remonte la rue Montorgueil depuis les Halles. |
| 57 · Rue Montmartre | Longe les devantures vers les Grands Boulevards. |
| 58 · Saint-Eustache | Contourne l’église en direction du jardin Nelson-Mandela. |
| 59 · Porte du Louvre | Descends vers le Forum des Halles. |
| 60 à 64 · Seine et Rambuteau | Rase l’eau aux Invalides ou survole les terrasses de la rue Rambuteau. |
| 65 à 68 · Rive gauche | Traverse Dauphine, Nevers et la cour du Commerce, puis remonte la rue de Seine. |
| 69 et 70 · Montmartre | Franchis la voûte des Abbesses ou fais demi-tour dans la cité Germain-Pilon. |
| 71 à 74 · Pont Neuf | Compare les deux trottoirs hauts avec les deux chemins au bord de l’eau. |
| 75 à 82 · Ternes et Batignolles | Explore les cours, les grilles et les marches des Tapisseries. |
| 83 à 86 · 14ᵉ | Passe devant la mosaïque des Portiques d’Orléans et sous les baies de la rue Vercingétorix. |
| 87 à 94 · Ponts ferroviaires | Retrouve les Batignolles aux départs 87, 88 et 90 à 92. Essaie la Petite Ceinture aux départs 89, 93 et 94. |
| [95 · Tunnel des Tuileries](docs/v147/README.md#voler-dans-le-tunnel) | En vol libre, descends la rampe et suis les fresques en GPS. Pour le chrono jusqu’à Notre-Dame, choisis **C** depuis l’accueil. |

Pour voir les cinq entrées de Vivienne et Colbert dans les deux sens, lance `./jouer.sh --vulkan --visite-vivienne`.

**Du Louvre à l’Étoile** · Décolle au **10 · Louvre** pour repérer les [onze passages des guichets](docs/v78/README.md). Depuis le pont du Carrousel, passe sous les voûtes côté Seine, laisse la pyramide à droite et traverse le pavillon de Rohan pour ressortir rue de Rivoli. Au **8 · Concorde**, remonte les Champs-Élysées vers l’Arc de triomphe. À l’approche de l’Arc, la rampe nord mène au [tunnel cyclable sous la place de l’Étoile](docs/v77/README.md), avec 2,40 m de hauteur libre.

**Du Châtelet à la Bastille en 0.31** · Au départ **19 · Rivoli · Châtelet**, gagne la Seine puis suis la rive droite vers l’est. Au départ **32 · Saint-Gervais**, remonte la rue François-Miron vers les [deux maisons à pans de bois et l’hôtel de Beauvais](docs/v81/miron.md). Pour accéder à la cour de Beauvais, entre par le haut. La porte sur rue reste fermée.

Depuis la rue du Figuier, franchis la [voûte de l’hôtel de Sens](docs/v81/sens.md). Plus à l’est, les [quatre porches du Village Saint-Paul](docs/v81/village.md) relient la rue des Jardins-Saint-Paul à la rue Saint-Paul. À l’entrée de la [rue Éginhard](docs/v81/passages.md), vise l’arc puis tourne à gauche avant la fontaine. Du départ **41 · Bastille**, rejoins le boulevard Morland pour traverser le [passage de l’Île-Louviers](docs/v81/morland.md) vers la Seine.

[Les Halles et Châtelet](docs/v79/README.md) · [Le Marais](docs/v80/README.md) · [Lumière sous les porches](docs/v81/lumiere.md)

**Les ponts de la Seine** · Les [21 ponts retravaillés et le viaduc d’Austerlitz](docs/v76/README.md) se distinguent au ras de l’eau. Observe les nervures du pont de la Tournelle ou les deux niveaux de la passerelle Senghor. Une partie des ouvrages aux extrémités de la carte reste hors de la zone de vol.

Pour prolonger le vol, rejoins [les Tuileries depuis le Châtelet](docs/v59/coeur.md) par la Seine et le Louvre. Les jets d’eau sont traversables. Les margelles et la surface de l’eau restent des obstacles.

Pour rejoindre **Beaugrenelle**, lancer `./jouer.sh --paris 2 100 5` depuis l’île aux Cygnes et se tourner vers la rive bordée de tours. [Comparer les façades du Front de Seine](docs/v12/comparatif.html) et [consulter les mesures du mode Sport](docs/v12/README.md).

Pour survoler **la fontaine de Varsovie**, lancer `./jouer.sh --paris 2 100 2` et décoller avec **Espace**. Depuis le Trocadéro, viser la tour Eiffel. Les jets sont traversables, l’eau des bassins et les margelles arrêtent le vol. Le départ **8** donne accès aux deux fontaines de la Concorde.

Pour voler devant les arcades des Tuileries, lancer `./jouer.sh --paris 2 100 17`. Les étages de 58 immeubles rue de Rivoli et rue du Louvre reprennent les photos d’Immergis pour la Ville de Paris diffusées par Panoramax IGN. Ailleurs, le jeu adapte les façades aux informations disponibles dans la BD TOPO. Les galeries de Rivoli sont ouvertes au vol. Attention aux piliers.

**Les toits de Paris** · Au départ 17, monte à 35 m au-dessus de la Seine pour longer les corniches, puis tourne à droite vers la colonne Vendôme. Les premiers travaux à Rivoli, au Louvre et à Châtelet ont porté sur 4 001 toitures. Depuis la 0.22, les [relevés LiDAR HD de l’IGN](docs/v63/toitures.md) ont servi à revoir la forme de 91 124 toitures de bâtiments ou de parties de bâtiments. Parmi elles, 61 733 ont leur centre dans la zone de vol et 29 391 dans le décor extérieur. Le drone peut se poser sur les parties dégagées de faible pente. Les combles et les ornements restent approximatifs. [Voir les captures avant/après et les mesures](docs/v15/README.md) · [Comparatif interactif à ouvrir en local](docs/v15/comparatif.html)

[Captures du défi de Rivoli](docs/v16/README.md) · [Comparer les routes avant et après](docs/v16/comparatif.html) · [Régler le profil Acro](#profil-acro-en-jeu)

**OpenGL · Démonstration et contre-la-montre de la Seine**

- **C** puis **Entrée** lance la démonstration en FPV. Sur DualSense, utiliser **Triangle** puis **Croix**. Une nouvelle pression sur **Entrée** ou **Croix** rend les commandes au pilote.
- **Espace** permet de décoller manuellement pour le contre-la-montre. Passer les 37 balises sous les deux arches d’Iéna et revenir se poser sur le H. **G** masque le guidage.
- **N** ou **L1 + droite** avant le décollage fait défiler les sites. Choisir **10** pour la pyramide du Louvre, **17** pour Rivoli face aux Tuileries, **18** pour la rue du Louvre ou **19** pour Rivoli côté Châtelet. **B** active le mode Sport. **L** change l’éclairage en qualité Élevé.
- Sur Radeon 780M à 1 920 × 1 200, lance `python3 tools/mesurer_780m.py` dans ta session graphique pour mesurer les deux parcours parisiens trois fois en qualité Élevé fixe. Ajoute `--passes 1` pour un seul passage par parcours. Résultats dans `runs/bilan-780m-*.txt`.
- **F9** affiche les FPS. `./jouer.sh --benchmark-rivoli 2 100 1` mesure 30 secondes au ras des immeubles. `./jouer.sh --benchmark-paris 2 100 1` conserve le parcours d’Iéna.

[Avant et après au Trocadéro et à la Concorde](docs/v11/comparatif.html) · [Vérifications du rendu et du scintillement](docs/v11/README.md) · [Comparer les façades](docs/v10/comparatif.html) · [Préparation des façades](docs/v10/README.md) · [Monuments et circuit de la Seine](docs/v09/README.md) · [Crédits](assets/paris/NOTICE.txt)

## Voler à Perth

Pour explorer la ville loin du quai, choisis **Rive Sud (4)** ou **Horizon Est (6)**. Les voitures et les piétons suivent des [trajets simulés](tools/perth_traffic.py) sur la voirie de Perth. Ils se déplacent même quand le drone est posé. **Parc Ouest (2)** se trouve dans les arbres, à plus de 120 m de la route. Les branches et les feuilles gagnent en détail à proximité sous Vulkan et en qualité élevée sous OpenGL. [Données et limites](assets/perth/NOTICE.txt)

À [Elizabeth Quay](docs/v76/README.md), longe les deux arcs inclinés de la passerelle ou glisse entre ses quatre appuis. Sur Murray Street, le [livreur à pied](docs/v68/README.md) dépasse un groupe de visiteurs puis consulte son téléphone. Sur Walcott Street, la [circulation entre les feux](docs/v69/README.md) se fait à gauche.

En mode automatique OpenGL sur la Radeon 780M à 1 920 × 1 200, Perth utilise le profil **Élevé à 100 %** et la lumière **Soleil**. Passer en plein écran avec **F11** pour exploiter les 1 920 × 1 200 de la dalle. À cette échelle, le reflet de la ville démarre à la définition de l’image. Avec la cible à 60 FPS, le jeu peut réduire temporairement la définition des reflets en priorité. Le profil inclut le MSAA jusqu’à 4×, les ombres de contact, les vitrages et les arbres détaillés. Le choix explicite d’un profil au lancement ou dans les réglages a priorité.

Choisis **Vol → Perth → Vol libre** et le premier départ, **Elizabeth Quay**, ou utilise la commande OpenGL ci-dessous. Le pont blanc est devant le ponton. Le décollage est manuel par défaut. Le simulateur charge le secteur local au premier affichage de Perth. Il n’a besoin d’aucun téléchargement au lancement.

```bash
./jouer.sh --perth
```

- **L** ou **L1 + flèche gauche** fait défiler Soleil → Heure bleue → Classique en profil Élevé. Pour voir le pont illuminé dès le départ, appuie une fois. Sur la manette, maintiens L1, appuie à gauche sur la croix directionnelle, puis relâche les deux. [Comparer les ambiances](docs/v07/comparatif.html).
- **N** ou **L1 + flèche droite** avant de décoller fait défiler six départs. Essaie **03 · Terrasse Est** pour voir les tours du centre ou **06 · Horizon Est** pour démarrer à 5,24 km du pont. La démo OpenGL part d’Elizabeth Quay. En vol libre OpenGL depuis le lanceur, **R** conserve le départ et le mode de vol en cours.
- **Espace** ou stick gauche vers le haut pour décoller en GPS. Viser 2 m au-dessus de la Swan. Le cercle or marque la prochaine balise, les points turquoise indiquent la sortie du virage. La route suit un huit de 37 balises sous le pont. Après la dernière, revenir sur le H. Le barème réserve 900 points au huit et 100 au posé.
- **B** ou **L1 + flèche haut** active le [mode Sport](#mode-sport) en pilotage manuel. Répéter pour revenir en GPS. Relâcher L1 après la bascule pour sortir du mode précision.
- **Entrée** ou **Croix** au départ lance la démonstration. Appuyer à nouveau pour piloter immédiatement. Le pilote automatique utilise les quatre axes de commande. Les vols assistés sont marqués dans la Blackbox.
- **G** masque ou réaffiche le guidage. On peut explorer librement dans un rayon de 6 km autour du pont, jusqu’à 1 500 m au-dessus de la Swan. Les escales sur les toits, les pelouses et les quais conservent les balises déjà franchies.
- **C** ou **Triangle** alterne poursuite, FPV et cinéma. **R** ou **Carré** ramène au départ. **X** ou **L3** termine le vol. **J** ouvre la Blackbox au bilan. **P** lance la relecture.
- **F9**, **Fn + F9**, **I** ou **R3** affiche les FPS. **Maj + I** affiche les 240 dernières images. À Paris et Perth, **F6** alterne les cibles 60 et 25 FPS et active l’adaptation. **F7** alterne entre échelle adaptative et fixe. Le graphe indique `A60`, `A60/R` (reflets réduits), `A25` ou `FIXE`. Le réglage de la vallée reste indépendant.

Le [guide de Perth 0.4.0](docs/v04/README.md) présente la zone de 113 km², les six sites, les voitures animées et les limites des données. Le relief et les bâtiments des quartiers extérieurs se chargent localement pendant le vol. Une courte pause peut survenir lors du passage à un site éloigné. Les alertes s’affichent à moins de 180 m de la limite horizontale ou à moins de 80 m du plafond en poursuite, FPV et vue verticale.

### Faire escale sur un toit ou une pelouse

En GPS, essaie la pelouse près du pont, à environ 75 m sur la droite du ponton et légèrement en avant. Monte d’abord à une trentaine de mètres pour passer au-dessus des obstacles. Relâche le stick droit pour freiner, puis centre le stick gauche.

1. **V** ou **L1 + Triangle** ouvre la vue verticale. Le nez du drone pointe vers le haut de l’écran. **V**, **C** ou **Triangle** rétablit la caméra précédente.
2. Surveille la distance sous les patins, au centre en bas. **ALT. SWAN** à droite reste l’altitude du drone au-dessus de la rivière. Vise **APPUI STABLE** en turquoise et garde de la marge autour des hélices.
3. En GPS, Sport ou Altitude, maintiens **L2** avec le stick gauche centré, ou **Maj gauche + Ctrl** au clavier, jusqu’à **POSÉ**. Les moteurs se coupent.
4. Relâche la commande de descente. Pousse le stick gauche vers le haut ou appuie sur **Espace** pour redécoller sur place. **Carré** ou **R** ramène au ponton et réinitialise le vol.

Le sol doit soutenir les quatre patins sur une pente de 10° au maximum. Une arrivée trop rapide, un rebord ou une façade peuvent toujours provoquer un choc. En Élevé, le souffle couche les brins d’herbe à proximité. Consulte les [captures, limites et essais de la version 0.3.1](docs/v031/README.md).

### Choisir le niveau de détail

En **Soleil** et à l’**Heure bleue**, la Swan reflète les tours, les lumières du quai et le drone visible. Les vitrages, le métal et les zones humides de la chaussée peuvent refléter ce que la caméra voit. Le choix de lumière reste actif pendant la session, y compris en photo et en relecture. **Classique** retrouve le rendu précédent, avec un reflet à 1 440 × 900 pour un écran de 1 920 × 1 200 à 100 %. Éco et Équilibré gardent leur rendu habituel. Voir les [captures et les limites techniques](docs/v07/README.md).

**Y** permet de comparer les textures simples et détaillées pendant le vol à Perth. Les profils Équilibré et Élevé démarrent avec les nouveaux matériaux. Le profil Éco conserve le rendu simple. Le choix reste valable pendant la session. Pour voir le détail des toitures et des vitrages, essaie **05 · Toit Nord** ou **06 · Horizon Est**. Ouvre le [comparatif local](docs/v05/comparatif.html) ou consulte les [captures et les limites de la version 0.5.0](docs/v05/README.md).

En Élevé, **U** passe de 100 % à 125 % et inversement. Essaie la touche depuis le ponton. La première activation charge une texture de sol supplémentaire et compile le programme de rendu. Pour l’activer dès le départ, utilise `./jouer.sh --perth 2 125`.

En plein écran à 1 920 × 1 200, le réglage fixe à 125 % calcule l’image et les reflets à 2 400 × 1 500. Il améliore le détail du sol, la végétation au loin et la diffusion de la lumière entre les tours. La vue finale conserve la définition de l’écran. Si la résolution adaptative descend à 100 % ou moins, le moteur repasse au rendu natif ou réduit. **Maj + I** affiche le pourcentage effectif.

### Mesurer le chargement des quartiers

```bash
./jouer.sh --benchmark-metro 2 100
python3 -B tools/analyse_perth.py
```

La caméra parcourt 4,5 km vers l’est en 30 secondes. Le profil de rendu est fixe. Le trajet accéléré met à l’épreuve les transferts de géométrie et les mises à jour des ombres. Les rapports portent la mention IKS1. Les deux parties Est 1 et Est 2 couvrent respectivement les 22 premières et les 8 dernières secondes.

### Vérifier les 25 FPS sur la machine de jeu

```bash
./jouer.sh --benchmark-perth 2 100
./jouer.sh --benchmark-perth 2 125
```

Le dernier argument facultatif après le pourcentage règle la lumière pour les deux parcours de Perth. Utiliser `0` pour Classique, `1` pour Soleil par défaut ou `2` pour Heure bleue. Par exemple, `./jouer.sh --benchmark-perth 2 100 2` mesure le passage sous le pont à l’heure bleue. Le rapport indique la variante réellement utilisée dans le champ `Lighting`.

Ce test graphique de 30 secondes utilise une caméra pilotée par le programme, en plein écran sur le bureau local. Il mesure un passage bas et un survol de la ville à échelle fixe, après préchauffage. La mesure recommence après une perte de focus ou un changement de taille. Échap annule. Le terminal et les fichiers `runs/benchmark-perth-*.txt` et `.csv` donnent le GPU, la résolution réelle, la moyenne, le 1 % bas, la pire image et le nombre d’images dépassant 40 ms. Pour valider le seuil strict sur le parcours, ce dernier nombre doit être nul. Le test ne mesure ni la latence manette-écran ni tous les trajets possibles.

Une vue du jeu est sauvegardée dans `captures/perth-test-*.png` pendant le préchauffage. Si le pilote fournit un chronomètre OpenGL, la colonne `gl_ms` isole le temps des commandes de rendu. Lancer `python3 -B tools/analyse_perth.py` pour contrôler les données de la dernière mesure et séparer les deux passages. La colonne `ms` reste la référence pour comparer au seuil de 40 ms.

Si les temps dépassent régulièrement 40 ms, essayer `./jouer.sh --perth 1 85` pour le profil Équilibré, puis `./jouer.sh --perth 0 67` pour le profil Éco. Avec la cible de 25 FPS, toutes les 15 images, trois durées supérieures à 35 ms font baisser l’échelle de 5 points, dix de 10 points. Six groupes rapides permettent de récupérer 2,5 points. Le HUD reste natif. La définition interne ne descend pas sous 50 %.

Données © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright). Base adaptée de [Perth Synthetic Reality](https://github.com/elcronos/perth-synthetic-reality), sous ODbL 1.0. Voir les [attributions](assets/perth/NOTICE.txt) et la [fiche technique et les résultats](docs/v03/README.md).

## Quand le drone heurte un obstacle

**En pilotage manuel**, une voiture peut heurter le drone même s’il est posé. À Paris, surveille les cyclistes, les parapluies et les bateaux de promenade. Les portes des trains, les cabines du funiculaire et les ailes du Moulin Rouge se déplacent aussi pendant le vol. À Perth, sous Vulkan avec la circulation activée, attention au ferry et aux voiliers. Au Val d’Or, les pagaies des kayaks et la bouée peuvent aussi accrocher le drone. La vitesse relative influence les dégâts, les vibrations et le rebond. Seul le drone réagit au choc. Les volumes de contact restent approximatifs. Les [collisions avec la circulation](tests/actor_contacts.cpp) sont désactivées en démo. Les oiseaux et les décorations restent traversables.

**Sous OpenGL**, la [relecture](tests/actor_replay.cpp) tient compte du mouvement de l’obstacle. Sur les trois cartes, un choc solide déclenche une séquence de **1,45 s** avant le bilan. L’angle du contact, la vitesse, le régime des hélices et la masse influencent le rebond, la rotation et les projections. En vue extérieure, la caméra suit le châssis. En FPV, les impacts les plus violents fissurent la protection de l’objectif pour la durée de la séquence. Si le drone retombe dans l’eau pendant ce délai, l’immersion prend le relais.

**R** ou **Carré** relance le vol tout de suite. **Entrée** ou **Croix** passe au bilan. **C** ou **Triangle** change la caméra. **O** ou le pavé tactile fige la scène pour la photographier. **P** ou **Create** ouvre la relecture. **J** ou **L1** ouvre la Blackbox.

La Blackbox des nouveaux vols mémorise la normale de la surface et le régime juste avant la coupure. La relecture reconstruit le mouvement après le choc. Le temps de vol, la consommation et les dégâts s’arrêtent au premier contact. Les anciens journaux sans ces informations s’arrêtent au choc solide comme auparavant.

[Voir le choc à Beaugrenelle en FPV et au ralenti, puis le rebond sur un anneau au-dessus du lac](docs/v13/collisions.mp4) · [Crédits des images et de la carte de Paris](CREDITS.md)

## Quand le drone touche le lac

**Dans les deux moteurs**, stabilise le drone en GPS à environ un mètre au-dessus de l’eau et appuie sur **V**. Observe les rides se décaler avec le vent. À plat, l’effet disparaît à 3,5 m. [Comparer les reflets avec et sans souffle](docs/v28/comparaison.html)

**Sous OpenGL**, le premier contact coupe la poussée et fige le temps de vol. Pendant les 2,2 secondes qui suivent, le châssis freine et s’enfonce. Les hélices ralentissent. La vue extérieure suit les gerbes et les ondes. En FPV, la ligne d’eau traverse la lentille, le son s’étouffe et le jeu affiche « IMMERSION ». Le bilan distingue la descente de la vitesse horizontale.

Utiliser **C** ou **Triangle** pour changer de caméra, **O** ou le pavé tactile pour figer l’action, **Entrée** ou **Croix** pour passer au bilan et **R** ou **Carré** pour repartir. **Retour arrière** reprend en pause jusqu’à cinq secondes avant l’impact si le vol le permet. La reprise est assistée.

Les anciens vols terminés par « Amerrissage » sont compatibles. Dans la Blackbox (**J** depuis le menu classique), sélectionner le vol avec Haut ou Bas, puis **P**. Le jeu reconstitue la séquence à partir du dernier état enregistré. Les 2,2 secondes supplémentaires appartiennent à la relecture. Le CSV, le temps de vol et les scores s’arrêtent au contact.

## Photographier le Val d’Or, Perth et Paris

**OpenGL** · En vol, en démonstration ou pendant une relecture, appuyer sur **O** ou **F8**. La simulation et le soleil s’arrêtent. Le cadrage se fait à la résolution de la fenêtre. La capture PNG exclut la grille, les instruments, le fantôme et la trajectoire. Le profil de vol retrouve son échelle précédente à la sortie. Le mode Photo est désactivé pendant une mesure de performances.

| Commande photo | Clavier et souris | DualSense | Xbox expérimental | [Steam Deck](#steam-deck) expérimental |
|---|---|---|---|---|
| Ouvrir ou fermer | O ou F8 | Clic du pavé tactile | RB | R1 |
| Tourner autour du drone | Glisser avec le bouton gauche ou utiliser les flèches | Stick droit | Stick droit | Stick droit |
| Se rapprocher et s’éloigner | Molette ou Page haut et Page bas | Stick gauche vertical | Stick gauche vertical | Stick gauche vertical |
| Parcours entier, drone seul, paysage | V | Carré | X | X |
| Val d’Or, heure du vol, 05 h 47, 06 h 20, 07 h 00 | T | Triangle | Y | Y |
| Perth et Paris en Élevé, Soleil, Heure bleue, Classique | T ou L | Triangle ou L1 + flèche gauche | Y ou LB + flèche gauche | Y ou L1 + flèche gauche |
| Météo à Paris | F5 | L1 + flèche bas | LB + flèche bas | L1 + flèche bas |
| Grille et indications | H | Gauche | Gauche | Gauche |
| Mise au point sur le drone, hors profil Éco | C | Droite | Droite | Droite |
| Enregistrer dans `captures/` | Entrée ou F12 | Croix | A | A |
| Revenir au même instant du vol | Échap | Rond | B | B |

Les deux chalets sur pilotis sont des obstacles. La plateforme turquoise reste le point d’arrivée. La lumière des fenêtres, les reflets des crêtes et les sillages au pied des anneaux aident à lire les distances. Le profil Équilibré conserve la brume volumétrique. Élevé ajoute la diffusion des hautes lumières, les rayons de soleil calculés au quart de la résolution par axe et les ombres filtrées des anneaux, pontons, sapins et chalets sur le lac. Le feuillage et les matériaux en bois sont plus détaillés dans ce profil. Le mode Paysage de la caméra photo cache le drone et les éléments du parcours uniquement pendant le cadrage.

## Second Wind

**OpenGL** · La **Blackbox** relit les vols antérieurs. Ouvre **Outils → Blackbox** ou appuie sur **J** dans le menu classique. Choisis un vol avec Haut et Bas ou la molette, puis clique sur un instant de la courbe. Les trois grandeurs sont chacune rapportées à leur propre maximum, avec les valeurs physiques sous le graphe. Les repères verticaux correspondent aux anneaux. La ligne or dessine un itinéraire de référence et le tracé vert indique la trajectoire effectivement parcourue. Les écarts aux anneaux sont interpolés entre les échantillons, à distinguer du score calculé à chaque pas de simulation.

**P** lance le replay trois secondes avant le point sélectionné. Les commandes apparaissent en bas au format Mode 2. Essayer Haut et Bas pour la vitesse de 0,25× à 2×, Espace pour arrêter ou repartir à 1× et C pour la caméra. En vol, le meilleur parcours réussi sans assistance apparaît en turquoise. Le fantôme suit le temps écoulé depuis le décollage. Un record n’est enregistré qu’après un atterrissage réussi.

**N** lance la leçon proposée. Un passage trop excentré déclenche une répétition 13 m avant l’anneau en reprenant le décalage constaté. L’objectif est de ramener l’écart à 65 % du précédent, entre 0,55 et 1,70 m. Un contact brutal déclenche un exercice de posé sous 1 m/s. La touche R permet de réessayer cet exercice. Les répétitions assistées ne modifient aucun record.

Ouvre **Outils → Atelier du drone** ou appuie sur **Tab** depuis le menu classique ou la pause. Utiliser Haut et Bas pour parcourir les paramètres, puis Gauche et Droite pour les modifier. Le profil, les neuf gains PID, la masse de la batterie et la température prennent effet au prochain départ manuel. Les réglages sont conservés dans `local/atelier.cfg` à la sortie de l’atelier. R restaure le châssis sélectionné et répare les hélices. La conservation des dégâts au prochain départ en vol libre est facultative. Le soleil progresse de 05 h 47 à 07 h 00 en 7 min 18 s de vol à partir du réglage initial.

Après un choc à l’école, la reprise automatique remonte jusqu’à cinq secondes dans le passé et attend une validation en pause. L’instantané contient les régulateurs, le vent, la batterie, les moteurs et la progression. Le vol original reste dans `runs/`. Une reprise est marquée assistée. Au bilan, J permet de garder le choc à l’écran pour l’analyser avant la reprise. La touche Retour arrière restaure un instantané disponible hors école également.

## Lancer le jeu

Pour l’AppImage ou le Flatpak, suis les [instructions de lancement du paquet](#jouer-sans-compiler). Depuis les sources, `./jouer.sh` et `./jouer.sh --menu` ouvrent le [lanceur bilingue](#lanceur-bilingue). Le script compile le jeu dans `build/` au premier lancement. Pour forcer la recompilation après une modification, lance `IKAROS_REBUILD=1 ./jouer.sh`.

Le jeu fonctionne hors ligne, sans compte ni accès administrateur.

- **Jeu** · OpenGL 3.3, SDL 3.2 ou plus récent, libepoxy, EGL, FreeType, libpng, libjpeg-turbo, zlib, libcurl et json-c.
- **Polices** · Open Sans et Fira Code sont incluses.
- **Compilation** · GCC ou Clang avec C++20, GLM, pkg-config, CMake 3.20 ou plus récent et Ninja.
- **Vulkan en option** · SDL 3.4 ou plus récent et `glslc` à la compilation, pilote Vulkan pour jouer.
- **Cinématique** · Pour lire le film depuis les sources, installe dav1d et Vorbisfile avec leurs en-têtes avant de compiler (`libdav1d-dev` et `libvorbis-dev` sur Debian). Si le décodage est indisponible, la préparation continue sur un écran statique.
- **Export vidéo uniquement** · FFmpeg.

## Le premier quart d’heure

Pour suivre ce parcours, ouvre **Outils → Menu classique** dans le lanceur ou lance `./jouer.sh --opengl`.

1. Lance **Vol de démonstration**. Change de caméra avec C ou Triangle. Appuie sur Entrée ou Croix en plein vol pour prendre les commandes. Sur Xbox, utilise Y pour la caméra et A pour prendre les commandes. Le bandeau passe à **PILOTAGE MANUEL** et deux cadrans montrent les commandes. Si « Relâche les sticks » apparaît, les laisser revenir au neutre. Il est aussi possible de cliquer sur la consigne. Les commandes de la démonstration entrent dans le même contrôleur de vol que les tiennes.
2. Ouvre **École de pilotage**. La première leçon demande de monter à 6 m puis de se reposer sur le ponton. La deuxième vise un vol stationnaire à 7 m au-dessus du lac. Le ponton culmine déjà à 3 m.
3. En **Premier vol**, franchis les trois cercles du côté du départ vers l’arrivée. Essaie de faire passer le drone par le losange. Après le troisième anneau, aligne le H du petit radar avec la flèche. Ralentis avant de descendre.
4. Appuie sur P en pause ou au bilan pour revoir la trajectoire. Les flèches gauche et droite déplacent la lecture de trois secondes. Appuie sur **Échap** pour quitter la relecture puis sur **R** pour recommencer le vol.

Le contact doit se faire à 1,65 m/s de descente maximum, avec une vitesse horizontale de 2,25 m/s maximum et une inclinaison inférieure à environ 29°. Le parcours vaut 1 000 points. Chaque anneau peut en rapporter 230 selon le centrage, la douceur du contact 210 et la précision sur le ponton 100.

## Commandes

Dans le [lanceur](#lanceur-bilingue), **Tab** change d’onglet et **L** de langue. Les exemples de ce guide utilisent le Mode 2 par défaut. Le stick gauche commande les gaz et le lacet, le droit le tangage et le roulis. Le menu [Radio](docs/joysticks/README.md) propose les quatre dispositions dans les deux moteurs. Au clavier AZERTY, utilise **Espace / Ctrl** pour monter et descendre, **A / E** pour pivoter et les **flèches** pour incliner le drone.

### Musique en vol

GPS, Altitude et Angle partagent quatre titres. Sport et Acro en ont quatre autres. Après trois secondes dans l’autre groupe, le jeu passe à la nouvelle sélection en fondu. Changer de caméra conserve le morceau. Le mode **Adaptative** laisse davantage de place aux hélices à haute vitesse et ménage quinze secondes d’ambiance entre deux pistes en vol manuel. [Sélections et durées](docs/v29/README.md)

| Dans les deux moteurs | Clavier | DualSense | Xbox |
|---|---|---|---|
| Piste suivante | Maj + N | L1 + L3 | LB + LS |
| Musique adaptative, coupée ou constante | Maj + M | L1 + R3 | LB + RS |
| Couper ou rétablir tout le son | M (ouvre la carte si la navigation est disponible) | | |

### Commandes Vulkan

[Comparer les vues Poursuite et Cinéma sur les trois cartes](docs/v35/README.md)

| En vol | Clavier | DualSense | Xbox |
|---|---|---|---|
| Pause / reprise depuis le lanceur | Échap ou P | Options | Start |
| Quitter le vol et revenir aux paramètres du lanceur | Échap puis B | Options puis Carré | Start puis X |
| Basculer entre démo et vol manuel au sol | Entrée | Croix | A |
| Départ suivant avant de décoller | N | L1 + droite | LB + droite |
| Repartir du même site | R | Carré en vol | X en vol |
| Mode suivant / bascule Sport et GPS | F / B | Droite / L1 + haut | Droite / LB + haut |
| Poursuite → FPV → Cinéma | C | Triangle | Y |
| Vue verticale / revenir à la vue précédente | V | L1 + Triangle | LB + Y |
| Météo / éclairage | F5 / L | L1 + bas / L1 + gauche | LB + bas / LB + gauche |
| Afficher les instruments | H | Gauche | Gauche |

Si tu as décollé depuis le lanceur, **Rond** sur DualSense et **B** sur Xbox permettent aussi de revenir aux paramètres depuis la pause Vulkan. **R** au clavier recommence le vol, même en pause.

Tu peux changer de vue en vol libre et en démonstration. Depuis la verticale, **C**, **Triangle** ou **Y** rétablit aussi la vue précédente. La caméra ne change pas le mode de pilotage.

En lancement direct depuis le terminal, **P** met en pause et **Échap** quitte le jeu. **F6** active ou masque les décorations de Noël avec la circulation activée (tous les profils Vulkan du lanceur sauf Éco). **T** bascule le filtre temporel. **F9** affiche les FPS avec les instruments visibles. **F11** change le plein écran et **F12** enregistre une capture PNG. À Perth, la météo passe directement de la pluie au temps variable. [Décoller en Vulkan](docs/v27/README.md#décoller)

### Commandes OpenGL

Sous OpenGL, **Échap** ouvre la pause. **T** règle le vent et **F6** change la cible de FPS en ville.

Sur Steam Deck, le jeu affiche les noms des boutons Xbox. Lis la dernière colonne pour trouver la touche physique. **LB/RB** correspondent à **L1/R1**, **LT/RT** à **L2/R2** et **LS/RS** au clic des sticks **L3/R3**.

| Action | AZERTY | Mode 2 DualSense | Xbox expérimental | [Steam Deck](#steam-deck) expérimental |
|---|---|---|---|---|
| Menu | Flèches, Entrée, Échap | Croix directionnelle, Croix, Rond | Croix directionnelle, A, B | Croix directionnelle, A, B |
| Gaz ou montée et descente | Espace, Ctrl | Stick gauche vertical | Stick gauche vertical | Stick gauche vertical |
| Lacet | A, E | Stick gauche horizontal | Stick gauche horizontal | Stick gauche horizontal |
| Tangage | Z, S ou flèches verticales | Stick droit vertical | Stick droit vertical | Stick droit vertical |
| Roulis | Q, D ou flèches horizontales | Stick droit horizontal | Stick droit horizontal | Stick droit horizontal |
| Précision | Maj gauche | L1 | LB | L1 |
| Sport / retour GPS en vol manuel | B | L1 + flèche haut | LB + flèche haut | L1 + flèche haut |
| Freiner en GPS ou Sport | Relâcher la direction | Centrer le stick droit ou maintenir R2 à fond | Centrer le stick droit ou maintenir RT à fond | Centrer le stick droit ou maintenir R2 à fond |
| Descente douce en GPS, Sport ou Altitude | Maj gauche et Ctrl | L2 avec les gaz au neutre | LT avec les gaz au neutre | L2 avec les gaz au neutre |
| Poursuite, FPV, cinéma | C | Triangle | Y | Y |
| Départ suivant avant le décollage | N | L1 + flèche droite | LB + flèche droite | L1 + flèche droite |
| Vue verticale en ville | V | L1 + Triangle | LB + Y | L1 + Y |
| Textures en ville en Équilibré ou Élevé | Y | Clavier | Clavier | Clavier |
| Éclairage en Élevé, en vol ou en relecture | L | L1 + flèche gauche | LB + flèche gauche | L1 + flèche gauche |
| Météo à Paris, en vol ou en relecture | F5 | L1 + flèche bas | LB + flèche bas | L1 + flèche bas |
| Orientation de la vue FPV |  | Pavé tactile ou R1 et gyroscope | Non disponible | Non disponible |
| [Mode de vol suivant](#modes) | F | Croix directionnelle droite | Croix directionnelle droite | Croix directionnelle droite |
| Vent | T | Bas | Bas | Bas |
| Afficher le HUD | H | Gauche | Gauche | Gauche |
| Télémétrie | F2 | Haut | Haut | Haut |
| Pause | Échap | Options | Menu | Menu |
| Recommencer | R | Carré en vol | X en vol | X en vol |
| Terminer le vol libre | X | L3 | LS | L3 |
| Relecture en pause, pendant la collision ou au bilan | P | Create | Affichage | Affichage |
| En pause, revenir aux paramètres du lanceur ou au menu classique selon le démarrage | B | Carré | X | X |
| Guide | F1 | Create en vol | Affichage en vol | Affichage en vol |
| Réglages | K dans le menu ou la pause | R1 en pause | RB en pause | R1 en pause |
| Afficher ou masquer les FPS et le temps moyen par image | F9, I ou F3 | R3 | RS | R3 |
| Graphique de temps de trame | Maj + F9 ou Maj + I | | Clavier | Clavier |
| Mesure automatique depuis le menu | F10 | | Clavier | Clavier |
| Atelier depuis le menu | Tab | L1 | LB | L1 |
| Blackbox au bilan, pendant la collision ou en pause | J | L1 | LB | L1 |
| Relecture depuis la Blackbox | P ou Entrée | Croix | A | A |
| Exercice conseillé depuis la Blackbox | N | Carré | X | X |
| Demander un conseil à Qwen4 | Q dans la Blackbox | Triangle | Y | Y |
| Photo en vol ou en relecture | O ou F8 | Clic du pavé tactile | RB | R1 |
| Plein écran, capture PNG | F11, F12 | | Clavier | Clavier |
| Couper le son | M (carte si navigation disponible) | | Clavier | Clavier |

Les touches de direction utilisent leur position physique. Les légendes correspondent à un clavier AZERTY français. La version clavier des gaz est filtrée pour éviter des impulsions brutales.

Le compteur apparaît en haut à droite, sous le chrono. Si le clavier utilise les touches multimédias, essaie **Fn + F9**, la lettre **I** ou clique sur **FPS** en bas du menu principal. Le compteur reste visible quand tu masques le HUD.

## Calibration et essais DualSense

Les commandes de la manette sont implémentées. Seule une manette virtuelle a servi aux tests automatisés. Pour contrôler le matériel, commencer en USB avec un câble de données, puis répéter en Bluetooth.

1. Aller dans **Manette et réglages**. Vérifier le nom, le type de liaison et le mouvement des deux points. Choisir **Calibrer les sticks** ou presser K ou Carré.
2. Lâcher les deux sticks jusqu’à 24 échantillons, puis valider. Faire deux tours complets en butée avec chaque stick, puis valider. Le profil de chaque identifiant SDL est conservé dans `local/`.
3. Tester le neutre, les directions et l’amplitude, puis modifier la zone morte et l’exponentielle. La commande de vol attend le retour au neutre après connexion ou calibration.
4. Appuyer sur V ou Triangle dans les réglages pour demander une vibration. Vérifier physiquement l’effet. Sur une DualSense reconnue, essayer la résistance des gâchettes, désactivée par défaut. La désactiver pour revenir au fonctionnement standard.
5. Contrôler les valeurs du gyroscope et le contact du pavé dans les réglages. Essayer leur action en FPV. Contrôler les changements de couleur avec les modes de vol, puis tester une déconnexion et une reconnexion en vol. Le jeu doit passer en pause lors du retrait.
6. Si un périphérique manque, consulter les lignes SDL3 du terminal. Vérifier la détection depuis la session de bureau avec `lsusb -d 054c:` en USB et `grep -iE 'sony|054c|dualsense' /proc/bus/input/devices`. Une capacité annoncée par le pilote ne suffit pas à valider un effet physique.

## Modes

En haut à gauche, le premier mot indique le mode de vol, le second la caméra. **SPORT / FPV** conserve les aides du mode Sport. La disposition des manches reste la même dans les cinq modes. En Mode 2, le stick gauche horizontal commande le lacet. En Sport, le drone pivote plus vite qu’en GPS.

| Mode | Stick droit | Stick gauche vertical | Quand tu relâches les sticks |
|---|---|---|---|
| GPS | Vitesse horizontale | Vitesse de montée ou de descente | Le drone freine et tente de garder sa position et son altitude. |
| Altitude | Inclinaison | Vitesse de montée ou de descente | Il revient à plat et tient sa hauteur. Le vent peut le déporter. |
| Angle | Inclinaison | Poussée manuelle | Il revient à plat. À toi de gérer la hauteur et la dérive. |
| Acro | Vitesse de rotation en roulis et tangage | Poussée manuelle | Il cesse de tourner et reste incliné. Il peut accélérer et perdre de la hauteur. |
| Sport | Vitesse horizontale accrue | Montée et descente plus rapides | Comme en GPS, il freine et tente de tenir sa position et son altitude. |

### FPV Freestyle & Acro

**Voir le vol Paris → Perth sur Radeon 780M.** `./jouer.sh --vulkan --freestyle` lance 2 min 38 s en caméra embarquée. Le drone enchaîne Split-S, Power Loop, Matty Flip et plongée entre les façades dans chaque ville. Les deux cartes sont chargées avant le départ. Elles se relaient quand la caméra pointe vers le ciel, sans réinitialiser le drone.

Sur le profil de test Wayland/RADV en plein écran 1 920 × 1 200, garde la fenêtre au premier plan. **Échap** arrête le vol. Ajoute `--record` pour enregistrer dans `captures/` un MP4 à 60 images/s avec le son des moteurs et du vent. Cette option utilise FFmpeg avec libx264.

**ACRO / FPV fonctionne en vol libre dans le Val d’Or, à Perth et à Paris.** La caméra FPV est disponible dans les [cinq modes](#modes). En Acro, le drone ne se remet pas à plat et ne maintient ni sa position ni son altitude. Le profil **Freestyle** de l’atelier change la réponse du châssis. Tu peux garder le profil **École** pour apprendre.

1. Décolle en GPS au-dessus du lac du Val d’Or. Monte à environ 30 m et laisse le drone se stabiliser.
2. Avec les deux moteurs, sélectionne **FPV** avec **Triangle** sur DualSense, **Y** sur Xbox ou Steam Deck, ou **C** au clavier. Si le HUD indique déjà FPV, garde cette vue.
3. Sans maintenir L1 ou LB, appuie **trois fois à droite sur la croix directionnelle** ou **trois fois sur F**. Tu passes de GPS à Altitude, puis Angle et Acro. Depuis Sport, compte **quatre pressions**. Vérifie **ACRO / FPV** en haut à gauche.

**Revenir à plat.** Donne une petite impulsion à droite avec le stick droit, puis recentre-le. L’horizon reste penché. Donne une brève impulsion à gauche pour revenir à plat, puis recentre le stick. Dose les gaz au stick gauche pour garder ta hauteur. En Acro, les gâchettes de freinage et de descente douce sont inactives.

**Premier tonneau.** Reprends de la hauteur au-dessus du lac. Maintiens le stick droit sur le côté pendant la rotation, puis recentre-le juste avant que l’horizon revienne à plat. Corrige l’inclinaison et remets des gaz. Pour revenir en GPS depuis Acro, appuie **deux fois** à droite sur la croix ou sur **F**. Tu passes par Sport.

Pour t’entraîner à l’**École de pilotage**, l’exercice 8 **Immersion FPV** garde le GPS. L’exercice 9 **Premiers pas en Acro** te demande de tenir cinq secondes à plat entre 5 et 12 m. Tu peux y activer la caméra FPV. Les exercices imposent leur mode de vol.

#### Profil Acro en jeu

Dans le lanceur, choisis **Commandes → Calibration et profil Acro**, puis appuie sur **Tab**. Le profil est commun aux deux moteurs. Sous OpenGL, tu peux aussi ouvrir **Pilotage Acro** depuis les réglages en pause. Tu peux modifier la caméra FPV, la vitesse de rotation et la réponse du roulis, du tangage et du lacet. La courbe à droite suit les mouvements du stick. Les exercices de l’école conservent leurs réglages.

| Depuis la pause | Clavier | DualSense | Xbox ou Steam Deck |
|---|---|---|---|
| Ouvrir les réglages puis l’onglet Acro | K puis Tab | R1 puis R1 | RB puis RB |
| Choisir une ligne et la régler | Flèches | Croix directionnelle | Croix directionnelle |
| Inverser l’axe sélectionné | V | Triangle | Y |
| Rétablir la ligne sélectionnée | K | Carré | X |
| Revenir aux réglages | Échap | Rond | B |

Pour un premier essai, règle la caméra à 20° et garde les gaz centrés. Si le drone réagit trop vite autour du neutre, augmente l’expo de l’axe concerné. La mention **châssis** conserve la vitesse d’origine du modèle choisi dans l’atelier. L’enregistrement est automatique, avec un profil clavier et un par identifiant de manette SDL. Deux manettes de même identifiant partagent leurs réglages. [Aperçu de la caméra](docs/v16/acro-camera.png) · [Courbe de réponse](docs/v16/acro-courbe.png).

#### Régler les gaz en Angle et en Acro

Dans **Commandes → Calibration et profil Acro**, appuie sur **Tab**. Le réglage **Gaz en Acro** permet de choisir **Centrés**, **Bruts** ou la valeur du **fichier**. Ce choix concerne uniquement l’Acro. Le réglage du fichier décrit ci-dessous continue de s’appliquer en Angle et sert de valeur initiale en Acro.

- **`raw_throttle = 0`** par défaut. Garde ce réglage sur DualSense, Xbox et Steam Deck. Au centre, la poussée compense le poids du drone à plat. Dès que tu l’inclines, tu dois ajuster les gaz.
- **`raw_throttle = 1`** active les gaz bruts expérimentaux pour une radiocommande sans ressort de rappel sur les gaz. Le centre ne correspond plus automatiquement à la poussée de vol stationnaire. Si SDL3 reconnaît la radio comme un joystick, configure ses quatre axes dans [Radio](docs/joysticks/README.md). Le choix **Repos en bas** laisse le réglage de poussée inchangé.

Après le premier lancement, ferme le jeu, modifie la ligne `raw_throttle` dans le fichier de ton installation, puis relance IKAROS. Remets la valeur à `0` pour retrouver le réglage initial.

| Installation | Fichier à modifier |
|---|---|
| Depuis les sources | [flight.cfg](flight.cfg) à la racine du dépôt |
| AppImage | `$XDG_DATA_HOME/ikaros/flight.cfg` ou, par défaut, `~/.local/share/ikaros/flight.cfg` |
| Flatpak | `~/.var/app/io.github.Nide96.IKAROS/data/ikaros/flight.cfg` |

Le même fichier contient les paramètres mécaniques et les gains du PID. Tu peux les laisser tels quels pour apprendre l’Acro.

### Mode Sport

Pour un premier essai à Perth, décolle en GPS et tourne le dos au pont pour avoir la rivière devant toi. Passe en FPV avec **C** ou **Triangle**, puis active Sport avec **B** ou **L1 + flèche haut**. Relâche L1 et pousse le stick droit vers l’avant ou maintiens **Z**. La vue s’élargit avec la vitesse et la caméra compense une partie du tangage. La barre dorée sous le compteur indique la vitesse horizontale par rapport à la consigne maximale du châssis.

En air calme, le profil École atteint **75,6 km/h** et parcourt encore **23 m** après le retour au neutre. Garde de la marge avant le pont. **R2** freine tant que tu le maintiens. Si le stick reste poussé quand tu relâches R2, le drone réaccélère. Pour repasser en GPS, utilise le même raccourci qu’à l’aller.

En Sport, le stick gauche à fond ou **Espace** et **Ctrl** visent **+12 m/s** et **−8 m/s**. La réponse est progressive autour du neutre. Pour poser le drone, relâche le stick vertical et maintiens **L2** (environ **−0,86 m/s** en air calme) ou **Maj gauche + Ctrl**. Laisse plusieurs mètres pour freiner avant le sol.

Sport fonctionne aussi dans le Val d’Or. Le profil Racing reste un choix de châssis dans l’atelier. L’école et les démonstrations conservent leurs modes imposés. Voir la [capture FPV sur la Swan](docs/v06/perth-sport-fpv.png) et les [mesures par châssis](docs/JOURNAL.md#sport).

## Filmer les trois cartes

Le [film de 2 min 58 de la 0.19](docs/media/flight-019/README.md) alterne pilotage par script et mouvements de caméra autour des monuments. Les commandes ci-dessous reproduisent la [séquence originale de 2 minutes](https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/ikaros-tour.mp4) sur la musique de Grieg.

[Le script de capture](tour.sh) filme le jeu en plein cadre, sans menu, titre, HUD ni prise de vue du bureau. Les 18 chapitres du MP4 permettent de retrouver les vols dans un lecteur compatible. Les commandes du drone sont scriptées à 480 Hz. La vue FPV correspond à la caméra embarquée et peut se combiner avec les cinq modes.

En plus des dépendances du jeu, prévoir FFmpeg avec libx264 et AAC, Python 3, NumPy et SciPy. Sur CachyOS, les paquets correspondants sont `ffmpeg`, `python`, `python-numpy` et `python-scipy`.

```bash
./tour.sh              # Radeon 780M, 1 920 × 1 080, 60 images/s
./tour.sh --apercu     # Moteur OpenGL actif, 1 280 × 720, 30 images/s
./tour.sh --verifier   # Contrôle des vols et des contacts, sans rendu ni encodage
```

La commande `./challenge.sh --tour` lance le même film. Le rendu par défaut vérifie la présence de la 780M dans le nom du moteur OpenGL. Il calcule les 7 200 images une par une en qualité élevée à 100 %. L’encodage H.264 utilise le processeur. La cadence de lecture du MP4 ne mesure donc pas le débit en jeu. Le mode de diagnostic `--controle` réduit la qualité et conserve seulement deux images par seconde en 480 × 270 avec tout le son pour vérifier le montage.

| Repère | Séquence |
|---|---|
| 0 min 00 | Val d’Or en mode Angle, slalom GPS, tonneau Acro en FPV et reprise au ralenti |
| 0 min 22 | Perth depuis la Swan, vol urbain, posé sur un toit, maintien d’altitude et passage en Sport sous la passerelle d’Elizabeth Quay |
| 0 min 54 | Trocadéro, Louvre, Notre-Dame, pont d’Iéna, Arc de triomphe et tour Eiffel à l’heure bleue |
| 1 min 42 | Impact en FPV puis en vue extérieure, collision avec un anneau, chute dans le lac et plongeon dans la Seine |

Le [rendu musical de Grieg](tools/grieg.py) se fait hors ligne. Le mixage stéréo à 48 kHz conserve le vent, les rotors, les chocs et les immersions du jeu. Les [crédits des cartes et de la musique](CREDITS.md) accompagnent le MP4 dans ses métadonnées et dans le rapport. Conserve les attributions dans la description si une plateforme retire les métadonnées.

Le film aboutit dans `captures/IKAROS-Tour-Radeon780M.mp4`, avec son rapport `.txt`. Le script contrôle la durée, la définition, les pistes, les chapitres et le nombre d’images avant de déposer ces fichiers. Un suffixe protège les prises précédentes.

## Enregistrer le challenge 04 d’Astra 6.3

Avec une Radeon 780M, choisis la durée dans ton terminal.

```bash
./challenge.sh --long   # Val d’Or et Perth, 1 min 48 s
./challenge.sh          # Bande-annonce de Perth, 26 s
```

Le script vérifie que le moteur OpenGL actif indique bien **Radeon 780M**. Il filme le jeu en profil Élevé à 100 %, en 1 920 × 1 080 à 60 images/s, sans ouvrir de fenêtre. Chaque prise conserve les fichiers précédents. Le rapport du même nom en `.txt` indique le périphérique et le format.

**Film de 1 min 48 s** · `captures/IKAROS-Astra63-04-long-Radeon780M.mp4`. Les 14 chapitres permettent de retrouver les séquences dans les lecteurs compatibles. Le slalom s’achève sur le ponton du Val d’Or. La Blackbox montre la trajectoire de ce vol. L’atelier et le mode photo précèdent un tonneau en Acro, son ralenti et une immersion. À partir de 1 min 04 s, le drone parcourt Perth, fait escale sur un toit et passe sous le pont en Sport à l’heure bleue.

**Bande-annonce de 26 s** · `captures/IKAROS-Astra63-04-Radeon780M.mp4`. Le drone survole la Swan au soleil, suit un virage du parcours GPS, accélère en Sport puis passe sous le pont en FPV. Le dernier plan survole Elizabeth Quay.

Les deux films utilisent les commandes scriptées du simulateur à 480 Hz. Les incrustations affichent la vitesse horizontale et l’altitude simulées. Le son vient du jeu. L’export utilise un dossier temporaire isolé et ne lit ni le bureau, ni le microphone, ni les journaux de vol personnels.

Le rendu avance image par image. Les 60 images/s correspondent à la cadence de lecture du MP4. Pour mesurer la vitesse réelle du jeu, utilise `--benchmark-perth`. FFmpeg encode l’image en H.264 sur le processeur et le son en AAC stéréo à 48 kHz. Les [crédits de Perth](assets/perth/NOTICE.txt) accompagnent la vidéo dans ses métadonnées.

Si la Radeon est inaccessible, le script interrompt l’export avant de publier le MP4. Pour produire une version de contrôle à 1 280 × 720 et 30 images/s avec le moteur OpenGL disponible, lance `./challenge.sh --long --apercu` ou `./challenge.sh --apercu`. Le film et son rapport portent alors le suffixe `apercu`.

## Essais et mesures

Pour vérifier le jeu sans lancer de vol, compile les cibles disponibles et lance CTest.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
```

`menu_window` simule les commandes et le retour au lanceur. `menu_display` teste l’affichage avec le pilote factice de SDL. Pour vérifier ton bureau, lance `./jouer.sh --menu --check-display`. Ce contrôle du menu 2D ne mesure pas les performances 3D.

Le [contrôle de l’éclairage des passages](docs/v81/lumiere.md) compare douze paires de points à l’ombre et à découvert. Il s’exécute sur CPU avec Embree 4 et les grilles précalculées. Pour le lancer séparément après compilation, utilise `ctest --test-dir build -R '^local_bake$' -V`. Vérifie que le test est présent et que le journal liste les zones contrôlées.

### Mesures Vulkan

**Repères historiques** · Les chiffres ci-dessous portent sur les versions 0.18 à 0.20. Les rapports des étapes suivantes, dont les [reflets en virage](docs/v74/README.md) et le [chargement initial](docs/v75/README.md), décrivent les versions de travail testées avant les dernières modifications de Paris. Pour évaluer la 0.40.0, vérifie la version et le GPU indiqués dans un nouveau rapport.

**[Phase 5 sur Radeon 780M](docs/v43/README.md#mesure-sur-radeon-780m)** · En Moyen limité à 60 FPS, les sept figures Acro atteignent 59,98 à 59,99 FPS en moyenne selon la carte. Aucune des 6 480 images de phase 5 ne dépasse 20,83 ms. Le [détail par figure](docs/v43/vols.csv) couvre le Val d’Or, Perth et Paris en 1 920 × 1 200 hors écran.

**[Phase 4 sur Radeon 780M](docs/v42/README.md)** · À Paris, en Moyen, le pire intervalle mesuré sur deux séries de flips passe de 29,32 à 20,61 ms. Aucune des 480 images avec adaptation ne dépasse 20,83 ms. La scène et les reflets passent brièvement à 70 % par dimension pendant la rotation. Le jeu reste en 1 920 × 1 200 en sortie. Ces mesures Vulkan ont été réalisées hors écran. Les [essais plein écran de phase 3](docs/v41/README.md) restent disponibles.

**Contrôle 0.19.0-dev sur Radeon 780M** · Un passage par trajet avec Vulkan RADV sous Wayland, en 1 920 × 1 200, profil Moyen limité à 60 FPS. Les [quatre vols FPV](docs/v37/vols-780m.csv) atteignent 59,98 à 59,99 FPS en moyenne. Une image sur 7 200 dépasse 20,83 ms, à Perth. Les [16 séquences de caméra](docs/v37/cameras-780m.csv) restent sous ce seuil sur 4 800 images. Ces mesures concernent le jeu en vol.

[Campagne 0.18 sur Radeon 780M](docs/v36/README.md) · Paris, Perth et Val d’Or, quatre parcours et quatre caméras. Le profil Moyen limite le jeu à 60 FPS. Compare aussi le temps de travail avant l’attente du limiteur.

Avec le [relais local de mesure](docs/v16/relais-780m.md) actif, lance `python3 tools/campagne_780m.py` pour trois passages par trajet ou ajoute `--passes 1` pour un tour rapide. Le rapport local `runs/campagne-780m-*.html` regroupe les courbes et les 16 captures.

Sans relais, utilise les deux commandes suivantes dans une session graphique Wayland sur Radeon 780M. Garde le jeu au premier plan.

```bash
python3 tools/mesurer_780m.py --sdl-gpu --medium --passes 1
python3 tools/mesurer_780m.py --sdl-gpu --medium --mondes --passes 1
```

Archives · [Résultats par parcours](docs/v27/mesures-780m.csv) · [Survols de l’eau](docs/v28/survols-780m.csv)

### Mesures OpenGL

Avant chaque benchmark, y compris avec **F10**, IKAROS lit le moteur du contexte OpenGL actif et refuse le rendu logiciel, notamment `llvmpipe`, `softpipe` et `Lavapipe`. Pour réserver les mesures à un GPU, inscris son nom sur une ligne dans `local/benchmark-gpu.txt`. Reprends le nom affiché par `./jouer.sh --diagnostic` sans les précisions du pilote entre parenthèses, par exemple `AMD Radeon 780M Graphics`. L’analyse de Perth respecte aussi ce réglage local. Les rapports indiquent le moteur réel, la version du jeu et le pilote vidéo SDL.

```bash
./verifier.sh
./jouer.sh --benchmark 1
./jouer.sh --benchmark 2 85
./jouer.sh --profile 2 85
./jouer.sh --profile 0
./jouer.sh --gallery 1920
./jouer.sh --film
```

Le premier script compile, exécute les tests CTest disponibles et les tests Python du relais, simule une navigation SDL, dessine les galeries hors écran et relit le journal du vol témoin. Pour reproduire les mesures de vitesse et de freinage, lancer `ctest --test-dir build -V -R '^sport$'` après compilation.

Les options `--profile` et `--benchmark` acceptent un second nombre facultatif de 50 à 125 pour définir le pourcentage de rendu par axe. Sur un écran 1 920 × 1 200, `--profile 2 85` active les effets Élevé à 1 632 × 1 020 en plein écran, avec un HUD à la résolution de l’écran. Sans argument, le GPU et la taille de l’écran déterminent la qualité. Sur la 780M à 1 920 × 1 200, le Val d’Or ouvre en Équilibré à 85 %, Perth et Paris en Élevé à 100 %. En passant par le menu, choisir K puis modifier les deux premières lignes. Pour comparer à résolution identique, mesurer les profils 1 et 2 à 85 %, avec la même alimentation et les mêmes applications ouvertes.

Pour le benchmark, garder la fenêtre au premier plan pendant tout le vol de démonstration. Le programme demande le plein écran et la désactivation de la synchronisation verticale, ignore les deux premières secondes, puis sauvegarde un rapport `runs/benchmark-<date>.txt` et une série `runs/benchmark-<date>.csv`. Chaque campagne conserve ses fichiers. F10 déclenche le même parcours depuis le menu et revient au jeu. Le test neutralise la résolution dynamique et les aides visuelles du parcours. Le bandeau BENCHMARK identifie le test automatique. Toute prise de contrôle avec Croix sur DualSense, A sur Xbox ou Entrée au clavier pendant la mesure annule le relevé et rend la main au pilote. La perte de focus suspend la mesure. La reprise relance le parcours depuis le début. Vérifier le nom du pilote et la résolution avant d’interpréter les résultats. Les durées reflètent la boucle de l’application, y compris les attentes du pilote. Le compositeur peut toujours imposer une cadence. Le profil 0 utilise 67 % de la résolution par axe, le 1 utilise 85 % et le 2 utilise 100 %. Le curseur permet de modifier cette échelle séparément. La cible de 60 images/s donne 16,67 ms par image. Regarder aussi le 95e et le 99e centiles.

La galerie enregistre les vues PNG dans `captures/`. Pour forcer le rendu sur CPU, utiliser `LIBGL_ALWAYS_SOFTWARE=true ./jouer.sh --gallery 1920`. La commande de film échantillonne la simulation à 30 images/s pendant 34 secondes, synthétise le vent et les moteurs à 48 kHz, puis écrit `captures/IKAROS-Premier-vol.mp4`. Elle remplace le film précédent. Aucune musique ni ressource distante.

Le graphique Maj + F9 suit jusqu’à 240 images. Le « 1 % bas » est le nombre de FPS associé à la moyenne des durées du centième le plus lent, arrondi au nombre d’images supérieur. Les temps de trame incluent les attentes de présentation. Dans le Val d’Or, l’échelle adaptative est facultative. Deux groupes consécutifs de 45 images comportant au moins six durées supérieures à 18,3 ms réduisent l’échelle de 5 points. Cinq groupes stables la remontent de 2,5 points jusqu’au plafond choisi. La limite basse est de 50 %. L’interface conserve la résolution de la fenêtre.

## Instructeur local

Le débriefing par règles fonctionne sans service. Pour l’option IA, charger le modèle principal Qwen4 dans EXL3 Studio avec TabbyAPI sur `127.0.0.1:5000`. La touche Q dans la Blackbox demande un avis. L’atelier propose aussi le bilan automatique, désactivé au départ. Si TabbyAPI exige une authentification, fournir uniquement la clé API utilisateur dans la variable d’environnement `IKAROS_TABBY_KEY` du processus. Éviter la clé d’administration. Pour saisir la clé au lancement sous zsh sans la placer dans l’historique, exécuter dans le répertoire du jeu

```zsh
(read -rs 'IKAROS_TABBY_KEY?Clé API locale de Studio : ' && export IKAROS_TABBY_KEY && ./jouer.sh)
```

IKAROS vérifie le nom dans `/v1/models` et ne charge ni ne décharge aucun modèle. Seules les mesures agrégées du vol sélectionné partent vers `/v1/chat/completions`, sans fichier, proxy ni redirection. Une réponse valide contient un conseil et un numéro de leçon compris entre 1 et 10. Les consignes ne pilotent jamais les moteurs. Si la connexion échoue, si le modèle est absent ou si le format est invalide, les conseils par règles restent affichés. L’intégration réelle avec le service et la validation physique des retours DualSense restent à faire.

## Données

Le fichier local `local/commandes.txt` indique le départ des démonstrations et le passage au pilotage manuel, avec la méthode de détection et l’état du neutre. Le journal d’un vol contient un CSV à 30 Hz et un résumé JSON de schéma `ikaros.flight.v1` dans `runs/`. Pour un très long vol, le CSV et la relecture conservent les 20 dernières minutes. Le résumé porte sur la session entière. Conserver les paires CSV et JSON pour relire les sessions. Le terme Blackbox désigne ici le lecteur interne IKAROS. Les enregistrements Betaflight ne sont pas encore importés.

Le modèle de vol est empirique. La logique de simulation tourne sur un fil indépendant à pas fixe de 1/480 s, les entrées SDL restant lues par trame. Les scénarios hors écran utilisent le même intégrateur de façon déterministe. Pour régénérer le modèle 3D avec Blender, lancer `./tools/blender.sh`. Le jeu charge directement `assets/IK04.mesh`. La scène source se trouve dans `assets/IK04.blend`.

L’état de validation et les limites du modèle sont détaillés dans [le journal de développement](docs/JOURNAL.md).
