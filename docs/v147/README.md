# IKAROS 0.62.1 · Du tunnel des Tuileries à Notre-Dame

**Français** · [English](README.en.md) · [Accueil du projet](../../README.md) · [Commandes et chronos](../../README.md#défis-chrono-à-paris-et-perth)

Le chrono part entre les fresques des Tuileries et se termine au-dessus du parvis de Notre-Dame. Le virage à préparer se cache juste après le tunnel. À la sortie du Louvre, il faut déjà ralentir pour rejoindre la Seine sur la droite.

[**Voir le défi complet · 2 min 04 · 720p60**](https://github.com/Nide96/IKAROS/releases/download/v0.62.1/IKAROS-Tuileries-Notre-Dame.mp4) · [Assembler depuis les sources](film/README.md)

Le simulateur pilote le drone avec la physique et les balises du jeu. Ce vol assisté reste hors classement. On entend les hélices, le vent et la réverbération du tunnel. La vidéo est encodée à 60 images par seconde. Les performances du jeu sont mesurées sur des vols séparés.

**00:01** Fresques · **00:37** Méandre · **00:46** Louvre · **01:20** Pont Neuf · **01:49** Petit-Pont · **02:01** Notre-Dame

© IGN · Immergis / Ville de Paris · © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright) · © 2026 Codriver / 9570-6198 Québec inc. ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)). [Crédits de Paris](../../CREDITS.md) · [Données adaptées](../../assets/paris/NOTICE.txt) · [ODbL](../../assets/paris/)

## Lancer le parcours complet

1. À l’accueil, appuie sur **C** pour ouvrir **Contre-la-montre**. Si la carte affiche Perth, appuie à nouveau sur **C** pour passer à Paris.
2. Appuie sur **Ctrl + F** et saisis `cathédrale`. Sélectionne **Tuileries · Notre-Dame** et valide avec **Entrée**.
3. Dans le plan de vol, appuie sur **Espace**. Le chrono démarre au passage de la première porte.

Depuis les sources, `./jouer.sh --cathedrale` ouvre directement le plan de vol avec le parcours complet sélectionné.

## Trois secteurs, 12 balises, 2 021 m

| Secteur | Repères | Le geste à retenir |
| --- | --- | --- |
| 1 · Tunnel | Fresques → Tunnel → Galerie → Méandre | Regarde au-delà du prochain anneau. Les deux rangées de lampes dessinent déjà la courbe. |
| 2 · Île de la Cité | Louvre → La Seine → Vert-Galant → Pont Neuf | Freine à la sortie, vire à droite et contourne la pointe de l’île. Aligne-toi avec l’arche du Pont Neuf. |
| 3 · Parvis | Orfèvres → Saint-Michel → Petit-Pont → Notre-Dame | Garde une trajectoire basse sur la Seine. Attends d’avoir franchi le Petit-Pont pour remonter vers l’anneau doré. |

[![Le dernier anneau doré devant la façade de Notre-Dame, en entraînement hors classement](images/arrivee.jpg)](images/arrivee.jpg)

*Dernière balise, secteur 3. La mention « Hors classement » indique un vol d’entraînement.* Pour travailler cette montée en vol, **R** reprend le secteur en cours. **Entrée** relance le parcours complet.

## Voler dans le tunnel

[![Un joggeur à droite des potelets, entre les fresques et les deux rangées de lampes](images/tunnel.jpg)](images/tunnel.jpg)

*Vol libre dans la galerie des Tuileries.* Depuis l’accueil, appuie sur **U** pour ouvrir **Entrer dans le tunnel**. Choisis ton vol, puis valide avec **Espace**.

| Touche | Vol | À quoi t’attendre |
| :---: | --- | --- |
| **G** | Vol libre animé | En GPS, suis les fresques à ton rythme parmi les cyclistes et les joggeurs. |
| **S** | Chrono dégagé | En Sport, franchis huit portes jusqu’à la sortie du tunnel. La piste est libre de vélos et de joggeurs. |

Le sprint **Tunnel des Tuileries** a son propre record. Le raccourci `./jouer.sh --tuileries` le présélectionne. Pour continuer jusqu’à la cathédrale, choisis le [parcours complet](#lancer-le-parcours-complet) depuis l’accueil.

## Revenir en vol libre

| 12 · Notre-Dame | 73 · Pont Neuf, bas sud |
| :---: | :---: |
| [![Les trois portails sculptés, la galerie des rois et les lignes du nouveau dallage](images/parvis.jpg)](images/parvis.jpg) | [![Les panneaux éclairés du chemin bas sous la voûte du Pont Neuf](images/pont-neuf.jpg)](images/pont-neuf.jpg) |

À **Notre-Dame**, suis une bande de pierre du parvis jusqu’à la porte centrale. Sous Vulkan, repère la balance du Jugement dernier, puis décale-toi de chaque côté pour voir le Couronnement de Marie à gauche et la Vierge à l’Enfant à droite.

Au **Pont Neuf**, le départ **73** te place face au chemin bas. Entre sous la petite voûte à l’heure bleue et longe les panneaux éclairés. Pendant le chrono, la trajectoire passe au-dessus de l’eau.

| Pont d’Iéna · Sous la voûte | Port de Suffren · Les Hirondelles |
| :---: | :---: |
| [![La pierre de la pile et l’échelle de crue au ras de la Seine](images/iena.jpg)](images/iena.jpg) | [![Les hublots de la péniche Les Hirondelles se reflètent sous la tour Eiffel à l’heure bleue](images/peniche.jpg)](images/peniche.jpg) |

Depuis l’accueil, **I** ouvre **Découvrir Iéna**. Appuie sur **Espace** pour lancer le vol guidé en GPS. Passe sous l’arche de gauche et cherche l’échelle graduée sur la pile. Côté tour Eiffel, approche de la péniche **Les Hirondelles** et suis la ligne peinte au-dessus de l’eau.

## Changements du rendu

<details>
<summary>Pierre, ombres et reflets sous Vulkan</summary>

Les 101 sections de fresques restent préparées au chargement de Paris.

- **Pont d’Iéna.** Les pierres de la voûte ont un grain fixe filtré selon leur taille à l’écran et des teintes distribuées irrégulièrement. Le moteur Vulkan renseigne la profondeur avec le parement sélectionné avant d’éclairer la ville. Il réutilise les vrais triangles du décor, y compris les espaces entre pierres. Le miroir peut traiter 19 660 des 20 676 triangles proches du pont comme des surfaces opaques. Les fondations qui rencontrent le fleuve gardent la découpe par pixel.
- **Pont Neuf.** À l’entrée sud, 177 triangles du mur de droite partagent maintenant la même pierre et la même projection. Les normales des 109 positions communes sont pondérées par l’angle des faces. La lumière des lampadaires décroît progressivement sur la pierre inclinée. Le correctif ne s’applique qu’au bloc relevé, après contrôle de son empreinte. En virage à moins de quatre mètres au-dessus de l’eau, une grille exclut les zones du miroir dont aucun rayon ne peut atteindre le fleuve. La marge de sécurité couvre le déplacement des vagues et le filtrage.
- **Parvis de Notre-Dame.** Dans le lanceur, choisis Paris en vol libre, départ 12. Suis à faible hauteur les lignes de dalles devant les trois portes. Les dalles de 80 × 50 cm suivent l’axe de la nef. Les bandes de pierre de 13 cm passent par les trois portails. Le sol conserve une pente longitudinale de 1,315 % au centre avec un raccord progressif à la rue et aux berges. Le jeu utilise la même surface pour le rendu et les atterrissages. Les hauteurs des deux parcours piétons suivent cette surface.
- **Cathédrale.** Les tympans, les trumeaux, quatre niches et les 28 rois sont des reliefs originaux adaptés au vol. Sur la copie graphique Vulkan, ils ajoutent 28 330 triangles nets, soit 2 039 760 octets de sommets. Le modèle lointain, le maillage de collision et les dimensions de l’édifice sont conservés. Les visages et les plis sont stylisés. Les sujets s’appuient sur les descriptions de la cathédrale pour le [portail de la Vierge](https://www.notredamedeparis.fr/comprendre/architecture/le-portail-de-la-vierge/), le [Jugement dernier](https://www.notredamedeparis.fr/comprendre/architecture/le-portail-du-jugement-dernier/) et [Sainte-Anne](https://www.notredamedeparis.fr/comprendre/architecture/portail-sainte-anne/).
- **Péniches.** À l’heure bleue, les ombres d’arbres lointains se diffusent sur les bordés avec douze échantillons fixes. La projection dynamique conserve les ombres proches des pare-battages. La vue directe et le miroir emploient le même filtre. Aucun déplacement de la coque ni des contacts.

</details>

## Contrôles sur CPU

Les tests `paris_life` vérifient les plages d’indices utilisées à Iéna, aux trois niveaux de détail. Les tests `gpu_city` vérifient le mur, la séparation entre pierre et fondations, les autres monuments et les modèles lointains. Les tests `gpu_reflections` couvrent des roulis des deux côtés, plusieurs assiettes et des tailles de cible non divisibles par le pas de la grille. Les parcours à l’écran et la consommation de mémoire sont mesurés séparément sur le ThinkPad.

Le [relevé du parvis](parvis-notre-dame.md) donne les écarts de hauteur devant les trois portes et jusqu’à 60 m de la façade. Le test `parvis_notre_dame` vérifie les contacts, la jonction des deux secteurs et les trajectoires des piétons.
