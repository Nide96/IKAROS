# Gare de l’Est · relevé sommaire

Dans le [modèle](../../tools/paris_gares.py), 13 quais centraux de 224 m desservent 26 voies. Les [trains](../../src/rail.hpp) occupent sept voies. Deux rames régionales de quatre voitures et un express de cinq voitures circulent. Quatre autres express restent au garage.

Le 26 décembre, `build/rail_test` a réussi sur CPU avec les 54 314 blocs de Paris. Aucun blocage majeur détecté sur les rames testées, leurs portes et leurs marchepieds. Les 1 794 120 contrôles de gabarit concernent le réseau entier. Le hall transversal est modélisé en volume plein, donc ne pas prévoir de traversée en drone du parvis aux quais. Aucun contrôle visuel GPU.
