# Saint-Lazare · relevé sommaire

Le [modèle](../../tools/paris_lazare.py) comprend 12 quais centraux de 4 m de large, 24 voies de 100 à 163 m et cinq verrières principales. Les [deux rames régionales](../../src/rail.hpp) parcourent environ 55 et 65 m. Trois express stationnent. Conserver le décalage de la rame centrale sur la voie voisine, car son emplacement d’origine coupe six poteaux.

Le 26 décembre, le [test CPU](../../tests/rail.cpp) `build/rail_test` a réussi sur les 54 314 blocs de Paris. Aucun blocage majeur détecté sur les flancs, bogies, portes et marchepieds contrôlés. Les voies inoccupées et le rendu visuel restent hors de ce contrôle.
