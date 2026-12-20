# MOOGER — attribution et composants

Aniki Shad / ANKS Labs — MOOGER et contributions originales de RANDOMIZER X.
La V0.7 intègre les 84 modules du snapshot de RANDOMIZER X indiqué dans
`Vendor/RandomizerX/ORIGIN.md`. Le générateur, les recettes et l'arrangeur ne sont pas importés.

La distribution combinée inclut des composants AGPL-3.0 et est distribuée sous
AGPL-3.0 ; les notices et licences propres aux composants sont conservées.
Voir `LICENSE`, `Vendor/RandomizerX/LICENSE`, et
`Vendor/RandomizerX/External/SOURCES.md` pour les origines et versions exactes.

- RMC7, MS1, MODULAR, FRAGMENT ENGINE : ANKS Labs ; notices dans les sources.
- Surge XT / sst : Surge Synth Team, GPL-3.0 ; `External/surge/licenses`.
- Plaits et stmlib : Émilie Gillet / Mutable Instruments, MIT ; licences dans `External/plaits`.
- JUCE 8.0.17-security : Raw Material Software, AGPLv3 ou licence commerciale ; récupéré par CMake.

Le code source correspondant à la version publiée est disponible dans le tag de
cette version à https://github.com/olivershadd-star/MOOGER . Les sources importées,
leurs licences, les fichiers de compilation et les modifications locales sont dans ce dépôt.
Aucun binaire de plugin tiers n'est chargé : les moteurs importés sont compilés dans MOOGER.
