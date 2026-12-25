# Demander un benchmark IKAROS à Codex

Le relais transmet les demandes à une session Codex autorisée sur le ThinkPad. Les deux sessions doivent partager le même dossier `/data/drone` et ses fichiers `runs/`. Le relais utilise la commande locale `codex queue` avec `--resume`. Il ne lance jamais le jeu et ne modifie aucune autorisation.

## Activer le relais sur le ThinkPad

Depuis un terminal où Codex est connecté, lance la commande suivante. Garde ce terminal ouvert pendant le développement.

```bash
cd /data/drone
python3 tools/codex_780m.py relais
```

Le fichier privé `local/codex-780m.txt` contient l’identifiant de la session destinataire. Sur une nouvelle installation, ajoute `--session UUID` à la commande en remplaçant UUID par l’identifiant de cette session. Le relais affiche la destination, puis envoie un test sans GPU. Il attend au maximum cinq minutes que Codex confirme le jeton depuis le dossier partagé. Le message **Session confirmée** valide la liaison. Seul un benchmark terminé valide le rendu matériel.

**Ctrl+C** arrête l’écoute. Le relais ne démarre pas automatiquement à l’ouverture de session. Un message déjà transmis peut rester dans la file de Codex. Utilise `annuler` pour invalider une demande en attente.

## Envoyer et suivre une demande

Ces commandes s’exécutent dans le dossier du jeu depuis la session de développement, sans accès au GPU.

| Action | Commande |
|---|---|
| Vérifier le relais et la dernière demande | `python3 tools/codex_780m.py etat` |
| Vérifier Rivoli et la Seine une fois chacun | `python3 tools/codex_780m.py demander --passes 1 --attendre` |
| Mesurer trois fois chaque trajet et calculer les médianes | `python3 tools/codex_780m.py demander --attendre` |
| Tester la variante [SDL GPU / Vulkan](../v22/README.md) une fois par trajet | `python3 tools/codex_780m.py demander --sdl-gpu --passes 1 --attendre` |
| Mesurer le [démarrage à froid puis à chaud](../v75/README.md) des trois cartes hors écran, Extrême 110 % | `python3 tools/codex_780m.py demander --sdl-gpu --demarrage --passes 1 --attendre` |
| Mesurer trois fois chaque trajet en Vulkan | `python3 tools/codex_780m.py demander --sdl-gpu --attendre` |
| Mesurer les mêmes trajets avec le filtre temporel Vulkan | `python3 tools/codex_780m.py demander --sdl-gpu --taa --attendre` |
| Tester [Perth et le lac alpin](../v27/README.md) une fois chacun | `python3 tools/codex_780m.py demander --sdl-gpu --medium --mondes --passes 1 --attendre` |
| Voir et enregistrer le vol FPV Paris → Perth sur la 780M | `python3 tools/codex_780m.py demander --sdl-gpu --medium --freestyle --enregistrer --passes 1 --attendre` |
| Voir la [visite de Beaubourg](../v58/beaubourg.md) pendant 90 s, clavier libre sur le second écran | `python3 tools/codex_780m.py demander --sdl-gpu --medium --visite-pompidou --passes 1 --attendre` |
| Chronométrer le vol de Beaubourg en gardant le jeu au premier plan | `python3 tools/codex_780m.py demander --sdl-gpu --medium --pompidou --passes 1 --attendre` |
| Suivre le [vol Cœur de Paris](../v59/coeur.md) en plein écran pendant 3 min 50 | `python3 tools/codex_780m.py demander --sdl-gpu --medium --visite-coeur --passes 1 --attendre` |
| Chronométrer ce vol sur une texture Vulkan, sans présentation à l’écran | `python3 tools/codex_780m.py demander --sdl-gpu --medium --rendu-coeur --passes 1 --attendre` |
| Suivre le [vol Cité, Bourse et République](../v60/cite.md) en plein écran pendant 4 min 15 | `python3 tools/codex_780m.py demander --sdl-gpu --medium --visite-cite --passes 1 --attendre` |
| Chronométrer ce vol sur une texture Vulkan, sans présentation à l’écran | `python3 tools/codex_780m.py demander --sdl-gpu --medium --rendu-cite --passes 1 --attendre` |
| Suivre le [vol du Luxembourg au Palais-Royal](../v61/rives.md) en plein écran pendant 4 min 55 | `python3 tools/codex_780m.py demander --sdl-gpu --medium --visite-rives --passes 1 --attendre` |
| Chronométrer le même trajet sans présentation à l’écran | `python3 tools/codex_780m.py demander --sdl-gpu --medium --rendu-rives --passes 1 --attendre` |
| Voir le [grand tour de Paris](../media/paris-022/README.md) en plein écran pendant 11 min 30 | `python3 tools/codex_780m.py demander --sdl-gpu --medium --visite-monuments --passes 1 --attendre` |
| Chronométrer les 41 400 images du grand tour sans occuper l’écran | `python3 tools/codex_780m.py demander --sdl-gpu --medium --rendu-monuments --passes 1 --attendre` |
| Comparer les phases 4 et 5 en [vol Acro](../v43/README.md) sur les trois cartes, profil Moyen | `python3 tools/codex_780m.py demander --sdl-gpu --acro --medium --passes 1 --attendre` |
| Refaire cette série Acro en Standard sans limiteur | `python3 tools/codex_780m.py demander --sdl-gpu --acro --passes 1 --attendre` |
| Tester le rendu Acro Moyen sur une texture Vulkan, sans présentation | `python3 tools/codex_780m.py demander --sdl-gpu --acro --hors-ecran --medium --passes 1 --attendre` |
| Tester le rendu Acro Standard sur texture, sans limiteur | `python3 tools/codex_780m.py demander --sdl-gpu --acro --hors-ecran --passes 1 --attendre` |
| Mesurer le [profil moyen dynamique](../v23/README.md) à 60 FPS | `python3 tools/codex_780m.py demander --sdl-gpu --medium --attendre` |
| Relire une demande précise | `python3 tools/codex_780m.py attendre IDENTIFIANT` |
| Annuler avant la prise en charge | `python3 tools/codex_780m.py annuler IDENTIFIANT` |

Avec `--attendre`, la commande exige une liaison confirmée, affiche l’identifiant et suit la même demande pendant dix minutes. Le délai de lecture n’annule aucune mesure. Sans cette option, une demande peut attendre le démarrage du relais pendant quinze minutes. Une demande identique déjà active reprend le même identifiant. Le relais ne renvoie pas un message dont la livraison reste incertaine.

## Contrôler le résultat

Pour Beaubourg, le jeu vérifie la Radeon active, le plein écran et la trajectoire des 5 400 images. Le mode `--visite-pompidou` affiche le vol tant que la fenêtre reste visible, même si le clavier est sur un autre écran. Sa trace `pompidou-visite-*.csv` contient uniquement la physique et les commandes. Le mode `--pompidou` chronomètre le vol avec le clavier sur la fenêtre du jeu et produit une trace distincte `pompidou-ecran-*.csv`. Chaque demande utilise un seul mode. Pour quitter la visite, sélectionne la fenêtre du jeu et appuie sur Échap.

Pour les vols **Cœur de Paris** (13 800 images), **Cité, Bourse et République** (15 300 images), **du Luxembourg au Palais-Royal** (17 700 images) et **Grand tour de Paris** (41 400 images), envoie une demande à la fois. Les modes `--visite-coeur`, `--visite-cite`, `--visite-rives` et `--visite-monuments` affichent les lieux en plein écran et enregistrent les commandes et la trajectoire, sans mesurer la cadence. Laisse la fenêtre visible. La ligne `Focused frames` du rapport indique sur combien d’images le jeu avait aussi le clavier.

Les modes `--rendu-coeur`, `--rendu-cite`, `--rendu-rives` et `--rendu-monuments` rejouent les commandes en dessinant sur une texture Vulkan, sans présentation à l’écran. Ils vérifient le périphérique actif et comparent les données de chaque image à la référence physique. Les temps comprennent la simulation, les attentes et le limiteur. Ils ne mesurent ni la latence de l’écran ni le seul temps du GPU. Le rapport par secteur et les traces correspondantes sont décrits dans [Cœur de Paris](../v59/coeur.md), [De la Cité à République](../v60/cite.md), [Du Luxembourg au Palais-Royal](../v61/rives.md) et [Grand tour de Paris](../v62/monuments.md).

Avec `--freestyle`, la session affiche un vol continu en plein écran de 9 480 images. Les deux cartes sont chargées avant le départ. Le changement de ville se fait caméra levée, sans relancer la physique. Une perte de focus suspend la lecture au maximum une minute, sans recommencer la figure. **Échap** interrompt le vol. Le bilan compare chaque pose affichée à la référence CPU et indique les pauses ainsi que le temps de présentation au changement de carte.

L’option `--enregistrer` ajoute un MP4 dans `captures/` avec les images du jeu et le son synthétisé des moteurs et du vent. Elle demande FFmpeg avec libx264 et FFprobe. Le bilan vérifie les deux pistes et conserve l’empreinte du fichier. Omettre cette option pour voir le vol seul. La copie des images et l’encodage ajoutent du travail pendant le vol.

Avec `--acro`, le parcours v3 alterne les phases 4, 5, 5 et 4. Le relais conserve son format de demande v2. Le champ `acro_course = 3` identifie les sept figures et les colonnes du sillage et du gyroscope. Après une simulation sur processeur, la session GPU vérifie 4 320 images par carte et une capture de contrôle hors chronométrage. Elle ajoute 480 images de flip à Paris en Moyen pour isoler l’effet du rendu à physique de phase 4 identique. Le bilan distingue ces quatre passages des vols principaux. Les anciens parcours v1 et v2 restent lisibles avec leurs propres références et leurs propres en-têtes.

Par défaut, garder la fenêtre au premier plan. Une interruption fait reprendre la figure concernée depuis le début. Après 30 secondes sans fenêtre active, la tentative s’arrête sans publier de résultat. Le jeu peut placer sa fenêtre sur un écran déjà actif à 1 920 × 1 200. Il vérifie la définition obtenue à chaque image.

Avec `--acro --hors-ecran`, le jeu crée directement une texture Vulkan de 1 920 × 1 200 sur la Radeon sélectionnée et attend la fin de chaque image, y compris en Standard. Ce mode explicite garde les mêmes contrôles de périphérique et de pilote. Il mesure le rendu sans l’acquisition et la présentation de l’image, sans fenêtre et sans interaction. Une demande plein écran ne peut jamais basculer automatiquement dans ce mode. Les bilans `bilan-acrotexture-780m-*.txt` restent séparés de `bilan-acro-780m-*.txt`. La relecture `attendre IDENTIFIANT` revérifie les données et le mode de présentation sans lancer le jeu.

Codex reçoit une commande de mesure fixe avec un identifiant à usage unique. La session GPU doit obtenir l’autorisation d’exécution hors sandbox. Le jeu reste au premier plan pendant les passages de 30 secondes. Le profil de référence utilise la Radeon 780M en 1 920 × 1 200, qualité Élevé, Soleil, MSAA 4× et VSync désactivée.

Le script contrôle les sources avant et après la mesure. Il compare le contenu de `src/`, les fichiers de compilation et les scripts concernés, ainsi que les tailles et dates des ressources. Il vérifie le moteur OpenGL au diagnostic, pendant chaque parcours et dans chaque rapport. Un moteur logiciel, un autre GPU, une trace incomplète ou un rapport antérieur à la demande invalident le résultat.

Avec `--sdl-gpu`, la session du ThinkPad lit le moteur demandé dans le dossier de la demande. Elle conserve sa commande habituelle avec `--demande IDENTIFIANT`. Le jeu vérifie le périphérique Vulkan sélectionné par SDL avant et après le parcours. Le relais contrôle aussi le pilote RADV, Wayland et les captures PNG de chaque passage. À partir de la 0.17.1-dev, le protocole sans limite produit quatre images par trajet, dont deux prises à la même position avec et sans filtre temporel après le chronométrage. L’option `--taa` active aussi le filtre pendant les 30 secondes mesurées. Le bilan correspondant indique combien de trames disposaient d’un historique. Conserver les PNG avec les rapports pour permettre leur vérification ultérieure.

Les bilans `bilan-sdlgpu-780m-*.txt` comptent les intervalles entre soumissions, avec l’attente de fin du trajet comprise dans le dernier échantillon. Ils ne mesurent pas la durée GPU de chaque trame. Les séries OpenGL et Vulkan restent séparées.

Avec `--mondes`, le relais réserve une demande distincte aux parcours de Perth et du lac, en Vulkan avec le profil Moyen. Les bilans `bilan-sdlgpu-mondes-780m-*.txt` séparent ces parcours de Paris. Les CSV indiquent les promeneurs, oiseaux et bateaux sélectionnés pour le rendu. Un compteur nul peut correspondre à un acteur hors du champ de vision. Le lac ne comporte aucune voie automobile et le cycle estival de Perth exclut la neige.

Les bilans `bilan-sdlgpu-medium-780m-*.txt` concernent le profil moyen, avec TAA et cycle météo de 30 secondes. La colonne `ms` inclut l’attente du limiteur à 60 FPS. Le bilan compte les images qui dépassent 20,83 ms, seuil des 48 FPS. La colonne `work_ms` mesure la durée du travail CPU et de l’attente de fin des commandes Vulkan, hors limiteur et acquisition de surface. Les colonnes `quality`, `rain` et `snow` permettent de relier les changements de détail aux conditions de vol. Depuis l’ajout de la réserve GPU, `tiles_staged` compte les dalles préparées, `tiles_reused` les copies sur GPU et `tiles_uploaded` les chargements immédiats. Deux vues supplémentaires, `-bleu` et `-vie`, complètent les captures du profil moyen.

Les demandes et leur état restent dans `runs/codex-780m/`. La commande `attendre` relit les CSV et les TXT associés, contrôle les temps OpenGL et les compteurs, recalcule le bilan et affiche son chemin dans `runs/`. Les [résultats de référence](README.md) restent séparés de cette file locale.

En cas d’erreur de messagerie, vérifie la destination affichée et la présence de `codex queue --help` dans le terminal du ThinkPad. En cas de refus d’autorisation, arrête la mesure. Pour tester la logique sans Codex ni GPU, lance `python3 -B -m unittest discover -s tests -p test_codex_780m.py`.

## Campagne automatisée Vulkan 0.18

Une fois le relais confirmé, lance la campagne depuis la racine du dépôt.

```bash
python3 tools/campagne_780m.py
```

Le réglage par défaut effectue trois passages. Pour un contrôle rapide, ajoute `--passes 1`. Le script enchaîne les deux itinéraires de Paris, puis Perth et le Val d’Or. Il vérifie que les deux lots utilisent les mêmes sources, le même profil et le même nombre de passages. Il refuse un changement de GPU ou de pilote, un rendu logiciel, les captures manquantes et les traces de caméras modifiées. Garde le jeu au premier plan. Une interruption de focus fait recommencer la séquence concernée.

- Si l’attente s’interrompt avant la demande de Perth, utilise `python3 tools/campagne_780m.py --reprendre ID_PARIS`. Le script vérifie le premier lot avant de demander le second.
- Dès que les deux identifiants sont connus, utilise `python3 tools/campagne_780m.py --bilan ID_PARIS ID_MONDES`. Cette commande relit les mesures existantes et ne soumet aucun travail.
- Si une demande est refusée, la campagne s’arrête. Ne renvoie pas la demande.

Le rapport `runs/campagne-780m-*.html` réunit les courbes des vols et les 16 vues. Garde le dossier `captures/` à côté de `runs/` pour que les images s’affichent. Les liens du rapport ouvrent le bilan texte, le CSV des vues et le fichier `runs/vols-campagne-780m-*.csv` des vols de 30 secondes. Les [résultats commentés](../v36/README.md) détaillent le protocole.
