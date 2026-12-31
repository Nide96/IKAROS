# Gare de Lyon, Ledru-Rollin et Aligre · Paris 12ᵉ

## En vol

Avec Vulkan, l’option `--gare-de-lyon` aligne le drone sur la porte centrale en mode GPS. **R** ramène au départ.

Dans le plan de vol, choisis **Gare de Lyon** comme destination. Depuis la place Louis-Armand, place le drone devant la pancarte du hall 1. La rampe monte légèrement sous la marquise. Garde environ deux mètres de dégagement au-dessus du sol. Le portail central donne sur le quai transversal. Un demi-tour à la hauteur des panneaux révèle le double escalier du Train Bleu. Les chemins proches de la tour et de la rue de Chalon passent eux aussi sous la façade.

À Beauvau, les quatre portes de la halle débouchent sur les allées du marché. La fontaine se trouve au croisement. Côté avenue Daumesnil, cherche les deux escaliers du viaduc, la traversée du passage Hennel puis la promenade surélevée.

## Sources et échelle

Le repère local est en mètres. Pour une position Lambert-93, x = E − 647 900, z = 6 862 100 − N et y = altitude IGN69 − 26,9. Les géométries utilisent la BD TOPO et les nuages LiDAR HD © IGN sous Licence Ouverte 2.0, les tracés et relevés © contributeurs d’OpenStreetMap sous ODbL 1.0, et les ressources existantes de la carte. Les photographies ont servi de références visuelles. Aucune texture photographique supplémentaire n’est fournie.

- [Bâtiment des voyageurs et tour de l’Horloge](../paris_douze_lyon/README.md). [Vue aérienne de la gare et du boulevard Diderot](https://www.parismuseescollections.paris.fr/fr/musee-carnavalet/oeuvres/vue-aerienne-de-paris-la-gare-de-lyon-la-rue-de-bercy-et-le-boulevard), [photographie de la façade](https://www.sncf-connect.com/article/paris-que-faire-autour-de-la-gare-de-lyon) et [coupe visuelle du hall 1](https://www.bahnbilder.de/1200/querschnitts-blick-ueber-halle-1-des-1166018.jpg).
- La grande halle reprend le bâtiment IGN BATIMENT0000000240741455. Les profils transversaux placent les deux faîtages à 21,8 et 65,4 m de la rive sud-ouest. La toiture repose à 25,3 m et culmine vers 34,65 m dans le repère du jeu. Les deux nefs s’étendent sur environ 200 m. Les rails, les sept quais, les fermes et les quatre rames sont une interprétation visuelle. Les rames restent à quai. Les vitrages de toiture ont deux faces opaques de teintes différentes. Les intérieurs du restaurant, du métro et des trains restent inaccessibles.
- [Saint-Antoine-des-Quinze-Vingts](https://www.paris.fr/lieux/eglise-st-antoine-des-quinze-vingts-19509), au 66 avenue Ledru-Rollin, reprend l’emprise OSM 94236417. [Description architecturale et photographies](https://fr.geneawiki.com/wiki/Paris_-_%C3%89glise_Saint-Antoine-des-Quinze-Vingts). La flèche de 43 m est estimée à partir de la documentation et des photos, le profil local du nuage ne permettait pas de la retrouver. Le portail, les trois grandes baies, la tour, la nef et le lanternon sont modélisés. Les proportions des détails et l’arrière du bâtiment sont simplifiés.
- [Halle Beauvau, place d’Aligre, Viaduc des Arts et promenade plantée](../paris_douze_aligre/README.md).
- [Relevé des rues, façades et piétons](../paris_douze_axes/README.md). Les étages réemploient le générateur du 11ᵉ. Les positions des boutiques suivent les façades disponibles. Les enseignes, vitrines et terrasses ne constituent pas un annuaire à jour.

## Reproduction des calques

Dans la racine des sources, placer le dossier tools sur PYTHONPATH. Les entrées de voirie sont décrites dans le dossier des axes. Utiliser une copie de travail de la carte complète. Chaque génération reprend la carte jusqu’à voltaire.ikh. Le montage doit suivre les cinq générations et précéder toute compilation d’éclairage.

```sh
export PYTHONPATH="$PWD/tools:$PYTHONPATH"
python3 tools/paris_douze_lyon/build.py
python3 tools/paris_douze/build.py
python3 tools/paris_douze_aligre/build.py
# Construire daumesnil.ikh et les tables de marche suivant paris_douze_axes.
python3 tools/paris_douze/upper.py "$dossier_axes"
python3 tools/paris_douze/lamps.py "$dossier_axes/items.csv"
python3 tools/paris_douze/assemble.py
python3 tools/paris_douze_lyon/build.py --check
python3 tools/paris_douze/build.py --check
python3 tools/paris_douze_aligre/build.py --check
python3 tools/paris_douze_aligre/verify.py
```

Le corps de nef de Saint-Antoine partage les blocs 16079 et 16121 avec les bâtiments d’Aligre. Son retrait se fait lors de la génération d’aligre.ikh. Le calque bercy.ikh remplace le portail et ajoute la nouvelle nef. Les cinq calques sont à utiliser ensemble. Les tests de trajectoires du moteur se lancent avec `--douze-poses` et `--halles-poses`. Les sept vues complémentaires sont séparées des dix-sept parcours comparatifs car certains points de vue intérieurs traversaient des volumes pleins dans la version précédente.

`bash tools/paris_douze/check.sh` compile le contrôle CPU des trois portes. Il sonde les 150 traversées dans les deux sens et 12 contacts attendus, puis effectue six allers-retours avec les commandes de vol, en GPS et en Sport, vent coupé et trafic actif.
