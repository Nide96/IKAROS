# Paris 9ᵉ · Les cinq chantiers du 26 décembre 2026

[Relevé initial](../v95/README.md) · [Mesures aux mêmes positions](bilan.csv) · [Caméras de contrôle](vues.txt)

Le calque `neuf.ikh` vient après `verdunbis.ikh`. La carte passe de 54 109 à 54 178 blocs, dont 46 blocs existants repris et 69 nouveaux. Les identifiants 01 à 29 renvoient au registre du 9ᵉ. Les cas 30 à 34 restent à part. Ce travail local ne crée ni départ, ni défi, ni version publique.

## Périmètre

| Sites | Travail sur le maillage et limites |
|---|---|
| 01, 02, 03, 27, 29 | Les deux cuvettes sont reprises depuis les niveaux périphériques. Les deux rampes de Garnier suivent les axes OSM 775712921 et 775712923, avec soutènements courbes et rampe métallique. L’accès au parking et la sortie du métro gardent chacun une pente, des parois et une limite de galerie. Les souterrains ne se prolongent pas au-delà. |
| 04, 05, 13 à 15, 26 | Reprise de la rue Godon, fosse et grille devant le tronc décalé dans le renfoncement. Le pont de Bellefond garde la rue basse et sa structure. Les bandes latérales remplacent des parties du tablier. Profil de Charras, pavage de Choron et Chaptal, reprises locales des pointes de Maubeuge, Richer et Clichy. |
| 06 à 09, 16 | Galerie du Havre au niveau rue avec trois accès, rotonde, plafond rayonnant et vitrines. Porches de Coquatrix et Louis-Jouvet, Collin, Briare et Ambroise-Thomas. Les portails ouverts en jeu ne préjugent pas de l’accès public réel. |
| 10 à 12, 24, 25 | Les coordonnées verticales des textures suivent les seuils locaux au lieu de prendre une hauteur commune pour tout le bloc. Près de Grévin, seule la façade sur boulevard est concernée. Les accès de Jouffroy sont conservés. |
| 17 à 23, 28 | Fontaine Gavarni, cavalier d’Édouard VII, fontaine Pigalle, monument Moncey, volumes hauts du Printemps et façades des Folies Bergère, de Mogador et du théâtre Saint-Georges. Silhouettes sculptées et décors interprétés. |

## Sources et hypothèses

- Les [repères](../v95/reperes.txt) conservent les positions, blocs, vues, mesures et références OSM par lieu. Les [tracés](https://www.openstreetmap.org/copyright) sont adaptés de l’extrait local © contributeurs OpenStreetMap sous ODbL 1.0. Les hauteurs proviennent des coupes du [LiDAR HD IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0. Voir les [dalles et comparaisons](../v95/README.md). Le Printemps reprend les maxima des deux coupoles latérales et du corps central sur une grille de quatre mètres. Le profil de chaque lanterne est estimé.
- Les coupes des porches croisent les segments couverts OSM avec les plans des façades et les niveaux des deux côtés. Les cotes libres, la position des grilles et le rythme des devantures sont estimés. [Histoire de la galerie du Havre](https://www.passageduhavre.com/notre-histoire) et [accès](https://www.passageduhavre.com/horaires-acces). Le plafond radial évoque la verrière sous les toitures conservées. Les étages inférieurs, le jardin et les correspondances souterraines restent à modéliser. Les enseignes sont génériques. [Briare](https://commons.wikimedia.org/wiki/Category:Passage_Briare_(Paris)), [Collin](https://rues-de-paris.fr/rue/passage-collin), [rue Ambroise-Thomas](https://parismamanetmoi.com/2014/11/30/rue-ambroise-thomas/) et [rue Bruno-Coquatrix](https://fr.wikipedia.org/wiki/Rue_Bruno-Coquatrix).
- Adresses et repères photographiques consultés le 26 décembre 2026. [Folies Bergère](https://www.foliesbergere.com/fr/comment-venir) et [relief doré](https://www.hotelmaximopera.com/fr/page/quartier-hotel-proche-opera.26313.html), [Mogador](https://www.theatremogador.com/cgv) et [marquise](https://www.routard.com/fr/guide/france/ile-de-france/paris/9eme-arrondissement/theatre-mogador), [Saint-Georges](https://theatre-saint-georges.com/faq/) et [enseigne](https://audiala.com/fr/france/paris/theatre-saint-georges). Les affiches et ornements ne reproduisent pas les œuvres originales.
- Références de volume et de teinte consultées à la même date, sans redistribution des images. [Gavarni](https://parisjetaime.com/eng/article/a-walk-in-the-nouvelle-athenes-a1094), [Printemps](https://www.groupe-printemps.com/en/article/printemps-haussmann-guided-tours), [bassin Pigalle](https://www.tripadvisor.com/Attraction_Review-g187147-d15026208-Reviews-La_Fontaine_Pigalle-Paris_Ile_de_France.html), [place de Clichy](https://www.pointdevente.fr/fr/commerce/murs-libres/paris/la-fourche-place-clichy/p329608). Vue de la statue équestre d’Édouard VII via Getty Images. Les dates de prise de vue ne sont pas toutes connues.

## Reproduction

Le [générateur](../../tools/paris_neuf96.py) relit la dernière version de chaque bloc partagé. Le [second module](../../tools/paris_neuf96_detail.py) génère les monuments. Les 25 dalles de terrain contrôlent les bords non appariés et les aires après conversion en flottants 32 bits. Les niveaux de détail utilisent les portées existantes.

```sh
py=python3
export PYTHONPATH="tools${PYTHONPATH:+:$PYTHONPATH}"
mkdir -p .work/neuf96
"$py" tools/paris_neuf96.py --out .work/neuf96/neuf.ikh
cmp .work/neuf96/neuf.ikh assets/paris/neuf.ikh
ctest --test-dir build -R '^neuf96$' --output-on-failure
```

Pour une nouvelle géométrie, suivre [la procédure lumière](../v82/controle.md) après intégration du calque. Pour rejouer le bilan, compiler [la sonde v88](../v88/sonde.cpp) sur la carte actuelle et [la sonde v90](../v90/sonde.cpp) sur chacune des deux cartes. Passer au [script](controle.py) le PBF, puis ces trois exécutables dans cet ordre. Les positions non arrondies sont extraites du même PBF.

## Contrôles sur la carte intégrée

Le [bilan par station](bilan.csv) compare les 15 891 positions du 9ᵉ sans position incomplète. Les signaux passent de 76 à 16, les contacts de 48 à 15. Les 60 signaux levés se répartissent sur plusieurs rues. Aucune nouvelle alerte. Le relevé de 48 826 positions des 1ᵉʳ, 2ᵉ, 3ᵉ et 10ᵉ conserve ses 474 positions incomplètes et produit exactement le [même fichier](../v94/alertes.csv) de 165 signaux dont 57 contacts.

| Signaux maintenus dans le 9ᵉ | Interprétation et suite |
|---|---|
| 7 rue Chaptal et 3 rue Choron | Arbres conservés sur les espaces piétons. Contourner les troncs. |
| 2 rue de Bellefond | Rue basse et pont superposés. Vérifier chaque étage séparément. |
| 2 passage E/9 | Cour à documenter avant d’ouvrir une éventuelle sortie. |
| 1 rue Scribe | Contrôler le pied du réverbère au bord du caniveau. |
| 1 passage Jouffroy | Variation transversale du niveau du sol, sans contact de la sonde. |

Agent-Bailly et Victoire restent à vérifier sur photo. L’escalier du cours Paul-Ricard relève du 8ᵉ. Les marquages aux raccords de Charras et Bellefond restent visibles dans les vues 13 et 32. Les vues rapprochées montrent aussi les limites de la modélisation des sculptures et des intérieurs.

Les 179 vérifications [du test local](../../tests/neuf96.cpp) incluent les sols, les socles et le balayage du gabarit du drone le long de neuf itinéraires dans les deux sens à 0,55 m, 1,80 m et 2,52 m au-dessus des profils. Elles portent sur les axes indiqués et les obstacles fixes. Les 177 tests CTest et 191 tests Python réussissent. Les 25 fichiers d’éclairage de Paris, Perth et du Val d’Or ont été recalculés et les 273 empreintes du manifeste vérifiées.

## Vérification visuelle sur Radeon

Le rapport du relais confirme la Radeon 780M Graphics (RADV PHOENIX), Vulkan sous Wayland en Extrême 110 %, 2112 × 1320 en interne et 1920 × 1200 en sortie, TAA, MSAA 4× et circulation active. La première demande a échoué au contrôle des cadrages, faute de rotation. La série validée reprend les mêmes 52 vues et ajoute la rotation au nord du passage Jouffroy. Les 52 images fixes sont identiques octet par octet entre les deux séries. La liste habituelle des caméras a été restaurée.

Le comparatif présente 40 paires à pose identique et 12 vues inédites. Les images sont réduites à 1200 × 750 pour cet album autonome. Les deux clips standard et la rotation de contrôle sont exclus de l’album. Ces captures hors écran ne mesurent ni la fluidité en vol libre ni le scintillement sur tout le trajet.

Pour recréer l’album depuis les PNG conservés, exécuter `python3 docs/v96/comparer.py quartiers-paris-1798286130990` à la racine du dépôt avec ImageMagick disponible.
