# Bibliothèque MOOGER

## Atelier V0.7

`workbench-modules.json` indexe les **84 types** enregistrés par le snapshot de RANDOMIZER X : identifiant, fonction et fichier source. Régénération : `python Tools/index_workbench.py`.

Le catalogue exécuté est construit dans `Source/Workbench.cpp` à partir des véritables descriptors/factories de `Vendor/RandomizerX/Source/Core/Modules.h` et `Vendor/RandomizerX/Source/Engines`. Les paramètres, banques et prises sont ceux de ces implémentations. Le test processeur vérifie les 84 identifiants de l’index contre ce catalogue.

Les modules fonctionnent hors ligne. Ajouter une ligne dans le JSON n’ajoute pas un moteur : il faut une implémentation DSP enregistrée et recompilée. Les instances et leurs réglages sont conservés dans le fichier `.mooger` ou dans l’état du DAW.

## Ancien rack V0.6

`modules.json` reste le miroir de `Source/ModuleRegistry.h`, conservé pour les anciens projets et leurs tests. Il décrit les 16 types historiques, leurs plages et leurs prises. Ses unités de pitch MIDI sont celles de cet ancien moteur.

Régénération historique : `mooger_rack --catalog > Library/modules.json`. Contrôle : `mooger_rack --check-catalog Library/modules.json`.

Dans le nouvel atelier importé, **PITCH est exprimé en octaves** : 1 unité = 12 demi-tons, note MIDI 60 = valeur 5. Les deux formats ne sont pas mélangés.
