# Vérification du 17 décembre 2026

Les résultats de compilation et de rendu se trouvent dans `verification.txt`. Les contrôles spécifiques de la V0.2 figurent dans `tests.txt`. Le benchmark et sa série temporelle proviennent du même parcours automatisé en rendu logiciel Mesa. Aucun résultat de ce répertoire ne mesure la Radeon.

Les tests du contrôleur utilisent un périphérique virtuel SDL et vérifient numériquement les valeurs demandées pour le mélange des effets. Le test du connecteur vérifie la sélection du modèle et la validation de la réponse JSON sur des exemples construits à cet effet. Aucune réponse du modèle n’est simulée pour le pilote.
