# IKAROS 0.60-dev · 10 000 façades à Paris

## Où voler

Dans **Ma rue**, appuie sur **N**. Cherche la **rue de Miromesnil** pour voir 60 nouvelles façades, la **rue Condorcet** pour 45, l’**avenue Bosquet** pour 41 ou le **boulevard Haussmann** pour 40. Vole de biais, à quelques mètres du mur, autour du troisième étage. Les appuis et les linteaux sont les plus lisibles en lumière rasante.

Le [catalogue](facades.csv) conserve en tête les 5 000 façades précédentes. Les lignes d’identifiant 5 001 à 10 000 correspondent aux ajouts. La longitude et la latitude indiquent le milieu du pan. Les noms de rues proviennent des voies proches et peuvent différer de la recherche dans le jeu, surtout aux carrefours.

## Détail et couverture

Les 5 000 ajouts se répartissent sur 734 voies dans les arrondissements 7 à 19. Les bâtiments éligibles des six premiers arrondissements étaient déjà traités. Le jeu compte désormais 186 852 baies sur 1 395 voies, dont 658 nouvellement couvertes. La couverture reste partielle et le 20ᵉ ne figure pas dans cette série.

La sélection utilise la géométrie existante et la BD TOPO IGN. Le catalogue local de métadonnées Panoramax n’a donné aucun panorama candidat pour les 5 000 ajouts. Le relief procédural suit l’emplacement, les proportions et les matériaux des baies du jeu. Aucune nouvelle photographie n’est plaquée sur les murs. Voir les [crédits](../../CREDITS.md). Les rez-de-chaussée, les entrées et les toits gardent leur géométrie.

Sur les 4 452 nouvelles façades traditionnelles, les mains courantes passent devant les montants des fenêtres. Les 21 585 garde-corps galbés sont complétés par 63 192 mains courantes droites. Le contrôle lance trois rayons par baie à la hauteur du garde-corps. La géométrie des façades modernes et celle du lot précédent restent inchangées.

## Construire et vérifier

CMake réassemble automatiquement les 15 fragments de l’archive de façades. Le jeu lit les 20 050 pages à la demande. Les 50 pages historiques et les 10 000 pages de la 0.59 sont conservées à l’octet près. Les 10 000 nouvelles pages se répartissent en paires, une pour le relief de rue à 132 m et une pour les détails à 58 m. Les portées sont nominales et le moteur regroupe les pages par tuiles de 64 m. Les contacts suivent le maillage complet à proximité.

Les [ancrages de la carte](../../tools/paris_10000.csv) sont inclus. Aucune dépendance à DuckDB ou au réseau en vol. Après configuration CMake, pour vérifier la géométrie et reproduire l’archive sur CPU depuis la racine des sources, utiliser les commandes ci-dessous.

```bash
python3 -B tools/paris_ornements.py
python3 -B tools/check_paris_modenatures.py
tmp=$(mktemp)
python3 -B tools/paris_modenatures.py "$tmp"
cmp "$tmp" assets/paris/modenatures.ikd
rm -f -- "$tmp"
```

La cuisson de référence utilise Python 3.14.10, NumPy 2.6.0 et zlib 1.3.1.zlib-ng. Toute modification des octets de la 0.59 interrompt le générateur. La lecture en jeu et la compilation depuis les fragments ne dépendent pas de cette version du compresseur. Pour renouveler les fragments après une modification volontaire, lancer `python3 -B tools/paris_modenatures.py assets/paris/modenatures.ikd --parts`. Mettre ensuite à jour la lumière locale, le manifeste Linux et les tests.

## In English

Open **My street** and press **N** to search for Rue de Miromesnil, Rue Condorcet, Avenue Bosquet or Boulevard Haussmann. Fly at upper-floor height at a shallow angle to see the sills and lintels. The [catalogue](facades.csv) locates every front, with IDs 5,001 through 10,000 added in 0.60. All geometry is precomputed and streamed locally. CMake verifies and joins the 15 source fragments automatically. On new traditional fronts, straight handrails cover the sash where there is no bowed guard. The geometry test checks clearance at the centre and on both sides of each rail.
