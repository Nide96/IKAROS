# IKAROS 0.54 · Paris à hauteur de quai

**Français** · [English](README.en.md) · [Installation](../../README.md#jouer-sans-compiler) · [Crédits](../../CREDITS.md#paris-et-radiocommandes-051-à-054) · [Version précédente](../v119/RELEASE.md)

**35 nouveaux départs à Paris**, soit 94 au total. Pour un premier vol, choisis **60 · Port des Invalides**. Longe les péniches au niveau des tables, puis descends au ras de la Seine pour observer les reflets. Pour suivre un train, pars du **91 · Pont de la rue Legendre**. Les voitures ont des collisions.

> **Premier lancement** · Depuis les sources, la compilation peut prendre quelques minutes selon ta machine. Le premier vol peut aussi prendre plus de temps pendant la mise en cache des shaders par le pilote graphique, y compris avec l’AppImage et le Flatpak.

![Le port des Invalides, les promenades, les passages sous les ponts et les oiseaux dans le jeu](quais.webp)

## Ce qui a changé depuis la 0.50

| Étape | Travaux et portée |
|---|---|
| 0.51 · Premier vol | À Iéna, le bandeau du chrono devient opaque et « Repartir » indique comment recommencer. Un protocole de dix minutes suit le trajet du premier décollage au premier chrono. L’étude avec cinq débutants reste à mener. |
| 0.52 · Prévol | Outils de développement pour contrôler les manches, les interrupteurs et le retour au neutre après une coupure, puis comparer trois chronos avec les journaux de vol. Les essais automatiques ont couvert 32 configurations et 64 reprises simulées. La comparaison entre deux pilotes reste ouverte. |
| 0.53 · Vol rasant | Caméra FPV stabilisée en GPS, reflets retravaillés dans les deux moteurs, nouvelles traversées et décors de proximité à Paris. |
| 0.54 · Radiocommandes | Diagnostic USB dans le lanceur, accès Linux guidé et première utilisation des RC-N sans étalonnage obligatoire. Décollage et vol confirmés avec une RC-N3 physique. |

Les numéros 0.51 à 0.53 désignent des étapes de développement. La [0.50.0](https://github.com/Nide96/IKAROS/releases/tag/v0.50.0) reste disponible avec ses paquets d’origine.

## Les passages retrouvés

Les numéros correspondent au plan de vol de Paris. Les tests de franchissement contrôlent à la fois l’espace libre et les parois qui doivent arrêter le drone.

| Secteur | Où passer et ce qui a été corrigé |
|---|---|
| **6ᵉ** | **65 à 68**. Passage Dauphine, rue de Nevers et cour du Commerce Saint-André retrouvent sept porches et six liaisons à ciel ouvert. Rue de Seine, l’aile de l’Institut a été recalée. À l’Odéon, huit colonnes délimitent sept ouvertures. |
| **Île de la Cité** | **71 à 74**. Les trottoirs des quais de l’Horloge et des Orfèvres rejoignent le pont Neuf. Les chemins bas nord et sud sont dégagés. Essaie le passage à 1,60 m au-dessus des pavés. Près de Notre-Dame, le presbytère retrouve son pignon, sa toiture et son jardin planté. |
| **18ᵉ** | **69 et 70**. La voûte du passage des Abbesses et le porche de la cité Germain-Pilon sont ouverts. Germain-Pilon reste une impasse. Les marches et les rampes des rues Foyatier et Chappe suivent la pente de Montmartre. |
| **15ᵉ** | **Pont de Grenelle**. Dans l’eau, le bord du tablier et les lignes des façades se déformaient en dents de scie. Le filtrage réduit le déplacement des reflets par les petites rides tout en conservant les détails de lumière. |
| **14ᵉ** | **83 à 86, 89, 93 et 94**. Reprise des passages Fernand-Holweck, Moulin-des-Lapins, Portiques d’Orléans et Vercingétorix. La Petite Ceinture offre 748 m de voies entre Jean-Moulin et Didot, sous la rue des Plantes. Aucun service régulier n’est simulé ici. |
| **17ᵉ** | **75 à 82, 87, 88, 90 à 92**. Porches, escaliers des Tapisseries et tranchée des Batignolles. Sous Legendre et Cardinet, deux rames de cinq et six voitures circulent sur deux tracés d’environ 1,87 km chacun, vers Berthier et Saint-Lazare. Les horaires sont fictifs. |

![Comparaisons avant et après à Montmartre, à l’Odéon et au presbytère de Notre-Dame](patrimoine.webp)

[Voir les trains en jeu et la Petite Ceinture](trains.webp) · [Comparer les vitrines rue Rambuteau](rambuteau.webp)

### Quais, rues et commerces

Sur 2,16 km de promenade, 241 marcheurs et 63 coureurs se répartissent sur 29 tronçons. Aux Invalides, deux péniches, une vedette et un kiosque accueillent les clients. Les colverts et les bernaches réagissent au passage du drone. La distance et la météo influencent les apparitions.

Sous les ponts Royal, du Carrousel et des Arts, les appuis, les bordures et l’éclairage aident à lire les ouvertures. Le tunnel des Tuileries est accessible sur **52 m**. La grille de chantier signale la limite du décor.

**64 · Rue Rambuteau** donne accès aux terrasses et aux commerces. Onze vitrines gagnent en profondeur et 31 stores portent des enseignes fictives. Les seuils des galeries, le pavage vers Beaubourg, le mobilier, les arbres et les passants ont été retravaillés. Les façades proches gagnent du relief, notamment à Haussmann et Rivoli. Le niveau de détail varie selon le moteur et le quartier.

## Piloter avec une radio DJI sous Linux

| Modèle | Connexion et essais |
|---|---|
| **RC-N3** | Liaison série USB testée sous CachyOS. Manches, molette, sélecteur et quatre boutons détectés. Reconnexion USB, décollage et vol confirmés par le pilote. |
| **RC-N1 et RC-N2** | Essais simulés. Le profil RC-N2 accepte aussi cinq axes sans boutons. Essais physiques à faire. |
| **DJI FPV Remote Controller 2 et 3** | Linux doit exposer un joystick à au moins quatre axes. Sélection et étalonnage dans **Radio**. Essais sur joysticks SDL virtuels uniquement. |

Pour les **RC-N**, privilégie la compilation depuis les sources. L’AppImage dépend de l’accès de ta session aux ports série. Le Flatpak garde son isolation et ne donne pas accès aux ports série RC-N par défaut. Les essais matériels ont été menés depuis les sources. L’accès aux joysticks SDL reste distinct.

1. Laisse le drone éteint. Branche le port USB-C inférieur de la RC-N3 avec un câble de données et allume la radio.
2. Ouvre **Radio → Diagnostic USB**, choisis **RC-N3** et sélectionne **Activer les RC-N**. Cette activation vaut pour la session. Si Linux refuse l’accès, ouvre **Accès USB des RC-N**. L’installation facultative de la règle utilise Python 3, Polkit et udev. Débranche et rebranche la radio après installation.
3. Vérifie les jauges, puis quitte le diagnostic avec **Échap**. Sans choix enregistré, le jeu adopte le Mode 2 avec rappel au centre et 5 % de zone morte. Un profil enregistré, y compris « Auto · Manettes », reste prioritaire. Au besoin, choisis la RC-N dans **Périphérique**, étalonne et enregistre.
4. Lance un vol GPS. Centre les deux manches, puis pousse le gauche vers le haut. En vol libre, **B** passe en Sport puis revient en GPS. **F** fait défiler les modes. Pour le faire depuis la radio, utilise **Interrupteurs → Mode suivant**. Le sélecteur physique n’est pas affecté d’office.
5. Après perte du signal, vérifie le retour au neutre avant de reprendre manuellement. La mise en pause et la reconnexion en vol ont été vérifiées avec une radio simulée.

Depuis les sources, lance `./jouer.sh --rc-n3` pour activer la RC-N3 dès l’ouverture du lanceur. Avec l’AppImage, passe `--rc-n3` en premier argument. Le réglage vaut pour cette session.

![Onglet Radio du lanceur avec une RC-N3 simulée, gaz à gauche](radio.webp)

## Ce que mesurent les essais

**Caméra.** Sur 528 vues d’une traversée guidée sous le pont d’Iéna, l’amplitude verticale de la visée en GPS passe de 2,083° à 0,129° entre les prototypes 0.51 et 0.53. La correction concerne la caméra. Sur le banc Acro, les 1 728 lignes des deux versions sont identiques. Les 18 enregistrements TII Racing et les 96 tonneaux simulés constituent deux jeux de données distincts.

**Radeon 780M.** Sur le parcours de développement « Paris en vol rasant », 16 séquences de 180 intervalles ont été mesurées sous Wayland en 1 920 × 1 200, Vulkan Extrême 110 %, TAA et MSAA 4×. Moyenne de **59,17 i/s**, 1 % bas de **44,67 i/s**, minimum de **41,23 i/s** près de la terrasse. Aucun des 2 880 intervalles ne dépasse 25 ms. Cette passe de la 0.53 ne garantit pas 40 i/s partout et ne constitue pas un test des paquets 0.54.

Les mesures de la 0.53 sur les ponts utilisent d’autres profils. Médianes de trois passages par trajet sur la même machine, en images par seconde.

| Trajet | Vulkan Équilibré | OpenGL Élevé 100 % |
|---|---:|---:|
| Iéna en GPS | 69,52 | 83,93 |
| Grenelle | 70,08 | 75,31 |
| Seine | 87,39 | 92,36 |
| Rivoli | 80,40 | 62,69 |

Les réglages diffèrent. Ces valeurs aident à choisir un profil sur cette machine. Elles ne permettent pas de classer les deux moteurs à qualité identique.
