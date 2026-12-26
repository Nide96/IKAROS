# Gare du Nord

Dans la scène, neuf quais doubles desservent dix-huit voies d’environ 219 m. Un express et deux trains régionaux parcourent chacun entre 114 et 133 m en navette. Trois autres rames restent garées.

Le contrôle CPU `./build/rail_test` passe sur la carte de 54 314 blocs, y compris les appuis des bogies, les dégagements latéraux et les seuils de quai. La principale simplification est visible au nord. Les voies de la gare s’arrêtent environ 50 m après la verrière.

Sources du modèle dans [paris_gares.py](../../tools/paris_gares.py), [paris_quais.py](../../tools/paris_quais.py) et [rail.hpp](../../src/rail.hpp).
