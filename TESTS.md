# MOOGER V0.7 — vérifications

## Linux

- Six tests moteur/catalogue historiques et test processeur combiné : **7/7 réussis**, 7,23 s. Après les corrections de l’interface et de sauvegarde MIDI, le test processeur combiné a été réexécuté avec succès (3,51 s).
- Le test processeur conserve les vérifications V0.2–V0.6 et ajoute le nouvel atelier.
- Catalogue : 84 factories DSP réelles ; index JSON contrôlé contre les identifiants disponibles.
- Création, préparation et traitement de chacun des 84 types à 48 kHz, y compris les anciens moteurs complets.
- Démarrage vide/silencieux, VCO non raccordé silencieux, VCO → OUT audible.
- Déplacement libre, duplication indépendante, remplacement par noms de prises et paramètres, suppression sans câble orphelin et annulation.
- Sauvegarde/restauration XML des modules, coordonnées, motifs, câbles et affectation MIDI ; refus d’un type inconnu en conservant l’atelier courant.
- MIDI : début de note à l’offset 64 d’un bloc de 128, sans son avant l’événement ; voix FM audible après l’événement.
- Restauration du projet du DAW et bascule entre ancien rack et nouvel atelier.
- Captures du plan vide et des faces avant/arrière inspectées. Accents, symboles et valeurs lisibles ; prises/câbles séparés des potards.
- Compilation native du Standalone et des moteurs importés, vérification syntaxique C++20, `git diff --check`.

## Windows x64

- [Compilation réussie](https://github.com/olivershadd-star/MOOGER/actions/runs/50610951318), commit `c27701bc15460cdb4b16f9cc04244b01f4158663` : **7/7 tests réussis**, 6,91 s.
- VST3 et Standalone construits sous MSVC x64. Le test processeur inclut l’atelier, les 84 factories, le MIDI, la sauvegarde et les régressions historiques.
- Captures Windows vide / avant / arrière inspectées et archivées dans `Docs/Images/`.
- [ZIP V0.7.0 publié](https://github.com/olivershadd-star/MOOGER/releases/tag/v0.7.0), téléchargé et contrôlé : archive intègre, application et VST3 PE x64, catalogue de 84 entrées, licences et crédits présents.
- SHA-256 du ZIP : `6dfce7a01a094beefbbb6849aa0261286d4339946245f04ba81b79c0c97443e6`.

## Limites de validation

Ces tests vérifient la création et le traitement des moteurs ; ils ne constituent pas une écoute de chaque mode/preset, une mesure CPU maximale, un scan VST3 dans Ableton ou une validation ergonomique de chaque commande. Le scan, l’écoute réelle et la charge CPU dans Ableton restent à vérifier sur la machine utilisateur.
