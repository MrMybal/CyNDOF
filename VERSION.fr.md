# CyNDOF 0.1.0 · Expérimental

Première distribution des sources sous [licence MIT](LICENSE). Le manuel bilingue utilise CyDoc 0.2.0. Les interfaces CPU et Vulkan facultative ciblent CyNNL 0.4.x. Les captures utilisent CNF1 et les fichiers de modèles CNDF v1.

## Non publié

Corrections de l’audit du 22 décembre 2026. Les captures CNF1 et les modèles CNDF v1 ne changent pas, les poids fournis restent valables.

- **B1, un déplacement lent ne rend plus floue une image nette.** L’historique était lu au pixel le plus proche. Un mouvement de 0,4 px par image mélangeait donc une image décalée à la nouvelle : 16 à 23 % du contraste d’une texture de 6 pixels disparaissait, dans les deux modes. Il est maintenant interpolé (Catmull-Rom, ou bilinéaire au bord d’une autre surface) entre des pixels de la même surface, ce qui laisse 1 à 2 %. En Realtime, une couche nette (rayon jusqu’à 0,5 px) n’a plus d’historique : le résultat est l’entrée, et `nearHistory` ou `farHistory` y vaut 0. **Les résultats changent** avec historique quand le mouvement n’est pas un nombre entier de pixels, et dans le plan net.

## Limites connues

- Le modèle Realtime manque la cible de 10 % de gain spatial et augmente l’erreur temporelle médiane sur les deux scènes réservées.
- Avec historique, le modèle par tirage réduit l’erreur logarithmique de 13,93 à 33,31 % face au témoin analytique sur les deux séquences synthétiques. À 1 tirage sans historique, la médiane temporelle augmente.
- Le jeu d’apprentissage utilise une visibilité analytique et une lumière directe. Le transport indirect, le verre et les scènes réelles restent à évaluer.
- L’exécution Vulkan, la durée GPU et la parité restent à vérifier. Le premier essai RayXel a dépassé son délai. Les interfaces hôtes restent expérimentales.

[Prise en main](README.fr.md) · [Mesures](results/metrics.csv) · [English](VERSION.md)
