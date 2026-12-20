<div align="center">

# ANKS LABS / MOOGER
### 84 MODULES · FREE WORKSPACE · LEARN MODULAR

![Status](https://img.shields.io/badge/STATUS-PROTOTYPE_V0.7-EF343E?style=for-the-badge&labelColor=10151E)
![Audio](https://img.shields.io/badge/AUDIO-DEVELOPMENT-19B9FF?style=for-the-badge&labelColor=10151E)

**BUILD. BREAK. REWIRE. LISTEN.**

[![ANKS LABS](https://img.shields.io/badge/ANKS_LABS-GITHUB_PROFILE-19B9FF?style=for-the-badge&labelColor=10151E)](https://github.com/olivershadd-star)

</div>

---

## ⬇ TÉLÉCHARGER ET INSTALLER — DOWNLOAD

[![TÉLÉCHARGER LA DERNIÈRE VERSION](https://img.shields.io/github/v/release/olivershadd-star/MOOGER?include_prereleases&sort=date&display_name=tag&style=for-the-badge&logo=github&logoColor=F7FAFF&label=T%C3%89L%C3%89CHARGER&labelColor=10151E&color=EF343E)](../../releases) [![TOUTES LES VERSIONS](https://img.shields.io/badge/TOUTES_LES-VERSIONS-F5C343?style=for-the-badge&labelColor=10151E)](../../releases)

1. Clique sur **TÉLÉCHARGER**, puis, dans la rubrique *Assets*, télécharge `MOOGER-Windows-x64-X.Y.Z.zip` (X.Y.Z = numéro de version : prends toujours le plus grand).
2. Clic droit sur le ZIP → **Extraire tout**.
3. **Plugin pour Ableton** : copie le dossier `VST3\MOOGER.vst3` dans `C:\Program Files\Common Files\VST3`.
4. Dans Live : **Préférences → Plug-ins → Dossier système VST3 = On**, puis **Relancer l'analyse**.
5. **Sans Ableton** : lance `Application\MOOGER.exe`. Aucune installation.

*Windows peut afficher « Windows a protégé votre ordinateur » : clique sur **Informations complémentaires → Exécuter quand même** (programme gratuit non signé, c'est normal).*

**EN —** Click **DOWNLOAD**, get `MOOGER-Windows-x64-X.Y.Z.zip` from *Assets*, extract it and copy `VST3\MOOGER.vst3` to `C:\Program Files\Common Files\VST3`, then rescan plug-ins. Or run `Application\MOOGER.exe` without any DAW.

---

## MOOGER V0.7 — l’atelier modulaire

MOOGER ouvre un **plan de travail vide**. Choisissez vos modules dans la bibliothèque à gauche, posez-les où vous voulez et construisez vous-même le trajet du son. L’inspecteur explique chaque module ; **APPRENDRE** affiche un parcours progressif qui coche les premiers branchements réalisés.

![Plan de travail vide — capture de l’éditeur Windows](Docs/Images/workbench-empty.png)

[Voir la face avant avec modules](Docs/Images/workbench-front.png) · [Voir la face arrière câblée](Docs/Images/workbench-back.png)

Les **84 types de modules de RANDOMIZER X** sont intégrés avec leurs véritables moteurs, leurs réglages et leurs prises. Le générateur de morceaux, les recettes et l’arrangeur ne sont pas importés. Les modes et presets internes ne sont pas comptés séparément : Plaits compte pour un module et propose 24 moteurs.

| Fonction | Types |
|---|---:|
| Séquenceurs / horloge | 8 |
| Sources sonores | 16 |
| Batteries | 6 |
| Filtres | 6 |
| Modulation / VCA | 6 |
| Effets | 41 |
| Sortie | 1 |
| **Total** | **84** |

Le catalogue consultable est dans [Library/workbench-modules.json](Library/workbench-modules.json). Les moteurs sont compilés dans le plugin ; aucune connexion Internet n’est nécessaire à l’utilisation.

## Construire sa première vibration

1. Glissez **VCO** depuis la bibliothèque, puis **OUT**. Double-cliquer ou **POSER** place le module dans la zone visible.
2. Cliquez **FACE ARRIERE**. Cliquez la sortie **MIX** de VCO puis l’entrée **IN** de OUT, ou tirez un câble entre les deux.
3. Cliquez **ECOUTER**, puis revenez en face avant. Le VCO crée l’onde ; OUT l’envoie à la sortie du plugin. Le niveau général commence à 20 %.
4. Ajoutez **VCF**. Raccordez `VCO MIX → VCF IN`, puis `VCF OUT → OUT IN`. La nouvelle connexion remplace l’ancienne sur OUT IN. Tournez CUTOFF pour entendre le filtre.
5. Ajoutez **LFO**, raccordez `LFO OUT → VCF CV`, puis réglez CVAMT sur VCF. Vous venez de construire une modulation de timbre.

Poser un module le prépare dans le moteur audio. **Aucun câble sonore n’est créé automatiquement** : un VCO non raccordé à OUT ne s’entend pas. Plusieurs OUT peuvent se mélanger vers la sortie générale.

Pour une voix articulée : `STEPSEQ PITCH → VCO PITCH`, `STEPSEQ GATE → ADSR GATE`, `ADSR ENV → VCA CV`, puis `VCO MIX → VCF IN → VCA IN → OUT IN` (chaque flèche audio part de la sortie du module précédent). Les 16 premiers pas des STEPSEQ/TRIGSEQ et du STEPLFO se règlent dans l’inspecteur ; les boutons numérotés de STEPSEQ activent leurs gates.

Pour la FM : `VCO SIN → autre VCO FM`, montez FMAMT sur le second puis raccordez son MIX à OUT. FMVOICE et FM3 sont aussi disponibles comme voix FM complètes.

## Les gestes de l’atelier

- **Recherche et catégories** dans la bibliothèque ; l’origine de chaque module est affichée.
- **Glisser le titre** déplace le module librement, sans grille. Les positions sont conservées. Les barres de défilement et **− / +** permettent de parcourir et zoomer le plan.
- **Face avant** : commandes principales ; l’inspecteur donne tous les paramètres visibles du module. **Face arrière** : seulement les prises et câbles, avec leurs noms.
- Une sortie alimente plusieurs entrées. Chaque entrée reçoit une source ; une nouvelle connexion la remplace. Cliquer une entrée seule débranche son câble. **Échap** annule un câble en cours.
- **2×** copie un module et ses réglages dans une nouvelle instance, sans ses câbles. **×** le retire avec ses connexions.
- **Clic droit** sur un module : dupliquer, retirer ou remplacer par le type choisi dans la bibliothèque. Les connexions et paramètres de même nom sont conservés quand ils existent.
- **ANNULER / Ctrl+Z** restaure les modifications structurelles et les gestes de paramètres. **Suppr** retire le module sélectionné. **NOUVEAU** vide le plan (annulable).
- **MIDI** sur une carte affecte les notes MIDI du DAW/clavier matériel à ses prises PITCH/GATE/TRIG non câblées. **IMPULSION** envoie un déclenchement court. Le MIDI ne remplace jamais un câble déjà posé.
- **ENREGISTRER / OUVRIR** conserve l’atelier dans un fichier `.mooger` ; le projet du DAW conserve aussi modules, positions, paramètres, motifs et câbles. La lecture locale reprend à l’arrêt ; le transport du DAW reste maître lorsqu’il joue.
- Dans un DAW en lecture, l’horloge suit son tempo et sa position. **ECOUTER** permet la lecture locale, notamment en Standalone.

## Capacité et état de développement

Première capacité : **64 instances, 256 câbles**, coordonnées libres jusqu’à 12 000 par axe. Au maximum quatre modules lourds MS1/RESO simultanés ; ces anciens moteurs complets sont disponibles en plus des modules unitaires. Les boucles sont autorisées : les liaisons de retour utilisent le sous-bloc précédent (jusqu’à 32 échantillons), et les signaux sont bornés. Les chemins sans boucle suivent l’ordre des dépendances.

Les éditions de topologie reconstruisent le graphe hors du callback audio et peuvent redémarrer les phases/queues ; déplacer un module et retourner le plan ne reconstruisent pas l’audio. Le niveau général est lissé, la sortie limitée par saturation douce. La charge dépend des moteurs choisis : 64 modules lourds ne sont pas une cible de performance.

Les envois de bus et la pompe automatique de l’ancien mixeur Randomizer ne sont pas des modules autonomes ; leurs réglages OUT sont masqués dans cet atelier. Créez vos chemins d’effets explicitement. Les paramètres du nouvel atelier sont sauvegardés mais ne sont pas encore des automations individuelles exposées au DAW. La V0.7 ne charge pas de plugins tiers et n’importe pas les projets Randomizer.

Les projets MOOGER V0.2–V0.6 rouvrent leur éditeur et leur moteur historiques (fermer et rouvrir l’éditeur si sa fenêtre était déjà ouverte) ; ils ne sont pas convertis automatiquement. Les fichiers `.mooger` ouverts dans le nouvel atelier sont ceux du nouveau format. Archives : [V0.6](Docs/LegacyV06.md), [V0.5](Docs/LegacyV05.md).

Voir [TESTS.md](TESTS.md) pour ce qui a réellement été testé et ce qui reste à vérifier dans Ableton.

## Compiler

Visual Studio 2022 avec C++, CMake 3.22+, C++20. `compile_windows.bat` compile le VST3, le Standalone et les tests. JUCE 8.0.17-security est téléchargé ; `-DANKS_JUCE_DIR=C:/JUCE` permet une copie locale.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel 2 --target MOOGER_VST3 MOOGER_Standalone anks_audio_smoke mooger_modules mooger_percussion mooger_modulation mooger_rack mooger_processor_tests
ctest --test-dir build -C Release --output-on-failure
```

Les tests des anciens moteurs sans JUCE restent disponibles avec `-DANKS_BUILD_PLUGIN=OFF`.
`python Tools/index_workbench.py` régénère l’index des 84 modules depuis les inscriptions du snapshot importé.

**Aniki Shad / ANKS Labs — MOOGER et RANDOMIZER X.** Origines, versions et licences : [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md), [Vendor/RandomizerX/ORIGIN.md](Vendor/RandomizerX/ORIGIN.md). La distribution combinée inclut des composants AGPL-3.0 ; les notices GPL/MIT et les crédits des tiers sont conservés. [Licence](LICENSE).
