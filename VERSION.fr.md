# CyNDOF 0.1.0 · Expérimental

Première distribution des sources sous [licence MIT](LICENSE). Le manuel bilingue utilise CyDoc 0.2.0. Les interfaces CPU et Vulkan facultative ciblent CyNNL 0.4.x. Les captures utilisent CNF1 et les fichiers de modèles CNDF v1.

## Limites connues

- Le modèle Realtime manque la cible de 10 % de gain spatial et augmente l’erreur temporelle médiane sur les deux scènes réservées.
- Avec historique, le modèle par tirage réduit l’erreur logarithmique de 13,93 à 33,31 % face au témoin analytique sur les deux séquences synthétiques. À 1 tirage sans historique, la médiane temporelle augmente.
- Le jeu d’apprentissage utilise une visibilité analytique et une lumière directe. Le transport indirect, le verre et les scènes réelles restent à évaluer.
- L’exécution Vulkan, la durée GPU et la parité restent à vérifier. Le premier essai RayXel a dépassé son délai. Les interfaces hôtes restent expérimentales.

[Prise en main](README.fr.md) · [Mesures](results/metrics.csv) · [English](VERSION.md)
