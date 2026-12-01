# CLK-04-B0 — fondation `TIME` native C99 à ticks injectés (CORE-only)

**Mandat :** [#312, GO nominatif DEV2 du 01/12/2026](https://github.com/Kharn27/ESP32-Locomotive-Basic/issues/312#issuecomment-7306681226). Base GitHub vérifiée `main@a08d842b981b7d58e83ec4bddd0369801d5e8043`. Branche `core/clk-04-b0-injected-time-real5`. **B0 uniquement : `TIME` n'est pas activé dans le langage.** Aucune décision sur B1, cadence, reset ou wrap n'est prise ici.

## 1. Audit réel de la chaîne manquante

```text
ROM CPC6128 (preuve historique, non code hôte)
  TIME texte -> second token FF 46 (basic.asm, table E493/6217)
  D117 table fonctions -> D139 -> BD0D KL TIME PLEASE -> FEA5 conversion
       |
       | non implémenté dans le CORE C99 actuel
       v
source BASIC -> core/basic_tokenizer.c -> core/basic_program.c
                               |              |
                     core/basic_listing.c     | (octets du programme)
                               |              v
                               |       core/basic_executor.c -> PRINT
                               |              |       |
                               |              |       +-- INTEGER16 / cas REAL5 fixés
                               |              +-- BasicVariableStore (BVT_REAL)
                               |
                     PAS de tokenisation/LIST TIME `FF 46`

B0 isolé : `const uint32_t *ticks` -> `basic_time_real5_from_ticks()`
                                           -> cinq octets REAL5 candidats
         PAS de liaison vers source, expression, variables, RUN ou PRINT.
```

- **ROM :** `basic.asm` table `d117` référence `d139` pour `TIME` ; `d13a call $bd0d` (`KL TIME PLEASE`) ; `d13d call $fea5`. La chaîne ROM n'impose **aucune** fréquence ni origine sur l'horloge hôte. Token interne CPC `FF 46` repéré dans la table des mots clés (`"IM","E"+&80,&46`).
- **Source/token :** `core/basic_tokenizer.c` possède une table fermée de commandes (`PRINT`, `RUN`, etc.), pas d'entrée `TIME`; il sait émettre `FF 00` pour le cas borné `ABS`, pas `FF 46`. Il n'existe pas de parseur général d'expression REAL.
- **LIST :** `core/basic_listing.c` sait détokeniser des formes fermées, `FF 00` pour `ABS`; les autres `FF` dans `PRINT` ne constituent pas une voie générique de détokenisation `TIME`.
- **Exécution :** `core/basic_executor.c` traite `PRINT` INTEGER16, `ABS` INTEGER16 et quelques valeurs REAL5 déjà stockées pour des scénarios très limités (octets reconnus par comparaison), mais n'exécute ni TIME, ni un `PRINT REAL5` général. Les octets de `TIME` ne doivent pas transiter par `int16_t` : un témoin historique 50376 dépasse déjà 32767.
- **Stockage :** `core/basic_variable_store.h` a `BasicVariableValue.data.real5[5]` pour `BVT_REAL=0x05` propre au C99 ; le type RAM CPC historique est `04`, *distinct*. Le stockage de cinq octets existe, pas les opérations REAL et pas le binding implicite TIME.
- **Preview/commit :** `be_preview_step_events()` et `be_step_events()` existent ; deux lectures libres d'une horloge feraient diverger une prévisualisation et la validation. Le futur raccord doit fournir **le même échantillon** à toute la transaction ; B0 ne lit aucune horloge.
- **ABI/mémoire :** `core/basic_executor.c:19–22` vérifie déjà, pour `ESP_PLATFORM`, `sizeof(BEWhileFrame)==24` et `sizeof(BasicExecutor)==796` à la compilation. B0 ne modifie aucun header struct ni le code de l'exécuteur. Aucun nouvel état persistant, BSS ou champ ABI ; la bibliothèque statique B0 n'est liée qu'au test CMake hôte. Un futur changement Xtensa devra revérifier sa pile/IRAM, mais aucune consommation cible ne peut être extrapolée du binaire hôte.

## 2. Contrat C99 borné

Fichiers `core/basic_time.h` et `core/basic_time.c` :

```c
BasicTimeStatus basic_time_real5_from_ticks(const uint32_t *ticks,
                                              uint8_t *real5,
                                              size_t real5_capacity);
```

Statuts **internes, non CPC** : `BASIC_TIME_OK`, `BASIC_TIME_UNSUPPORTED`, `BASIC_TIME_INVALID`. Le pointeur est un échantillon `uint32_t` **déjà pris par l'appelant**, lu exactement une fois. Le module n'a ni horloge système, ni HAL, ni `float`/`double`, ni heap, ni état global. Les cinq octets vont dans un buffer fourni et disjoint, capacité vérifiée avant tout accès ; toute erreur préserve entrée, sortie et sentinelles. Les alias partiels et chevauchements de la **capacité complète** sont refusés à l'aide de `uintptr_t` avec garde d'overflow. B0 exige `CHAR_BIT=8`, `sizeof(uint32_t)=4` et un `uintptr_t` sur les plateformes cibles, sans comparaison relationnelle UB de pointeurs C99 distincts. L'appelant garantit des objets réellement accessibles sur toute l'étendue déclarée.

Pour `n=0` : `00 00 00 00 00`. Pour `n>0` (`n` **uint32**), `k=floor(log2(n))` calculé par décalages entiers ; `E=0x81+k` ; `M=(n << (31-k)) - 0x80000000`. Quatre octets de `M` little-endian (bit de signe nul), suivis d'un octet d'exposant. Les décalages et soustractions `uint32_t` sont exacts pour `k` de 0 à 31 ; aucune réduction INTEGER16 et aucun arrondi flottant.

Le modèle peut représenter exactement chaque valeur **mathématique** `uint32_t`, même celles jamais données à `TIME` sur CPC. Cette propriété **CANDIDATE_C99_MODEL** ne constitue PAS une preuve de compatibilité CPC généralisée, ni que `TIME` lui-même peut prendre toutes ces valeurs. `BASIC_TIME_UNSUPPORTED` est réservé aux futurs domaines formellement refusés : il est intentionnellement **inaccessible pour une entrée `uint32_t` valide** dans le contrat B0, donc aucune fausse plage d'interdiction n'est fabriquée.

## 3. Comparaison des preuves CPC indépendantes

### Provenance et méthodologie

1. **A2 original/repeat, données RAM** : [run #42653720557](https://github.com/Kharn27/ESP32-Locomotive-Basic/actions/runs/42653720557), HEAD historique `a9355e507ad17531163c8d578cc3f451c63f5dad`, RAW ZIP `13692283699`, sceau externe `13692103933`. `manifest.json` SHA256 **`aaa77eed457f51d28e7eee7d06e17d2457cf3c5fb95ae6bfafabbe2db2202014`**, corpus SHA256 `9c36655e872f0a4d2af423f242c8185dfb7053fa418bf81e4ac608f1b5588d53`. Localement, les 360 membres ont été vérifiés (taille/SHA256) et le sceau comparé au ZIP externe. Les témoins dans `tests/basic_time_cpc_ram_vectors.inc` ont été extraits des **fichiers `window.bin` originaux au STOP**, vérifiés contre `stop.json` (type CPC `04`, offset de scalaire `+4`, cinq octets), sans faire appel au modèle de conversion. Les 37 valeurs x deux processus distincts donnent **74 comparaisons REAL5 octet/octet concordantes**. A2 porte la qualification historique **`VERIFIED_CPC_SAMPLES_ONLY`** et **`RANGE_UNVERIFIED`**. Les sorties `PRINT` n'ont pas servi à fabriquer ces octets.
2. **A1** : [run #42588114812](https://github.com/Kharn27/ESP32-Locomotive-Basic/actions/runs/42588114812), HEAD `5ff95c76166f69375e7cfbc12c6472f368ea89c1`, document `docs/CLK-04-A1-real5-time-oracle.md` : zéro, un, `TIME→T!` 5256 et 50376. RAW ZIP `13660069804` vérifié : sceau manifeste `366c5caaf7276d8e9ed8a11aa986982f1234e21a8cf530b32028d36553c0e19b` et **226 membres taille/SHA256** ; 4 valeurs × deux fenêtres RAM originales, **8/8** correspondances octet/octet.
3. **A3, lifecycle** : [acquisition #42783257852](https://github.com/Kharn27/ESP32-Locomotive-Basic/actions/runs/42783257852), HEAD `ad999682e025086d2080915d22afbf7355c25a82`, doc `docs/CLK-04-A3-time-lifecycle.md` : trois RAM T! authentiques aux STOP, 12934, 14350, 27664. RAW ZIP `13747337365` vérifié : manifeste SHA256 `53acb97545806c830ccb2810e666327a58fe425f202ec55c9d8b55e2a64f9945` et **80 membres taille/SHA256** ; trois STOP par session originale et répétée, **6/6** correspondances sur les fenêtres RAM. **Réserve historique :** le rejeu initial de ce run échouait sur la gestion de `stderr.bin` vide ; ce test local ne transforme pas ce run en validation CI finale A3. La chronologie `BOOT`, `RUN`, `NEW`, `CLEAR`, `STOP/CONT` garde ses conclusions limitées, aucune politique globale de reset/wrap.
4. **A5** : [#394](https://github.com/Kharn27/ESP32-Locomotive-Basic/issues/394), `docs/CLK-04-A4-A5-product-ram.md` : les **huit valeurs d'entrée T!** (`0`, `1`, `32767`, `32768`, `65536`, `8388608`, `2147483648`, `4294967295`) ont été comparées **directement** aux 16 champs **T!** originaux des deux sessions de l'archive A5 C1 [run #44520635627](https://github.com/Kharn27/ESP32-Locomotive-Basic/actions/runs/44520635627), RAW `14528866213`, sceau externe `14528911175` : manifeste SHA256 `e6af41ce2e6fcccee1446216bb5f9a1a44e5d21cf9a39f966cbf2d3943ae6b1a`, **270 membres contrôlés**, **16/16** cinq octets T! identiques au C99. Les octets **U!** du produit T!*2 **ne sont ni générés ni requalifiés** par B0 ; la qualification historique distincte A5 conserve son HEAD. Les sorties `PRINT` n'ont pas servi à fabriquer ces octets.
5. **A6/A7 PRINT** : `docs/CLK-04-A6-real5-print-lab.md`, `docs/CLK-04-A7-a2-print-crosscheck.md` : PRINT est une preuve séparée, avec des valeurs `UNSUPPORTED` historiques. Aucun texte imprimante n'est interpolé dans un REAL5 de B0.

### Extraits du registre des octets RAM comparés

| Source | Valeur | Cinq octets CPC originaux | Qualification B0 |
|---|---:|---|---|
| A1/A2 | 0 | `00 00 00 00 00` | CPC_SAMPLE_MATCH |
| A1/A2 | 1 | `00 00 00 00 81` | CPC_SAMPLE_MATCH |
| A2 | 32767 | `00 00 FE 7F 8F` | CPC_SAMPLE_MATCH |
| A2 | 32768 | `00 00 00 00 90` | CPC_SAMPLE_MATCH |
| A2 | 32769 | `00 00 01 00 90` | CPC_SAMPLE_MATCH |
| A2 | 50375 | `00 00 C7 44 90` | CPC_SAMPLE_MATCH |
| A1/A2 | 50376 | `00 00 C8 44 90` | CPC_SAMPLE_MATCH |
| A2 | 50377 | `00 00 C9 44 90` | CPC_SAMPLE_MATCH |
| A2 | 65536 | `00 00 00 00 91` | CPC_SAMPLE_MATCH |
| A2 / A5 valeurs | 8388608 | `00 00 00 00 98` | CPC_SAMPLE_MATCH **A2 + A5 RAM** |
| A2 / A5 valeurs | 2147483648 | `00 00 00 00 A0` | CPC_SAMPLE_MATCH **A2 + A5 RAM** |
| A2 / A5 valeurs | 4294967295 | `FF FF FF 7F A0` | CPC_SAMPLE_MATCH **A2 + A5 RAM** |
| A3 STOP 1 | 12934 | `00 00 18 4A 8E` | CPC_SAMPLE_MATCH (RAW A3) |
| A3 STOP 2 | 14350 | `00 00 38 60 8E` | CPC_SAMPLE_MATCH (RAW A3) |
| A3 WAIT | 27664 | `00 00 20 58 8F` | CPC_SAMPLE_MATCH (RAW A3) |

**Séparation stricte :** `CPC_SAMPLE_MATCH` s'applique **uniquement** aux octets de l'échantillon réellement comparé ; `CANDIDATE_C99_MODEL` aux autres entrées du domaine uint32 ; `HOST_VERIFIED` au test compilé ; `TIME_ORIGIN_UNVERIFIED`, `TIME_CADENCE_UNVERIFIED`, `TIME_RESET_UNVERIFIED` et `TIME_WRAP_UNVERIFIED` à la sémantique matérielle non observée.

## 4. Tests de falsification, sécurité et exécution hôte

`tests/test_basic_time.c` compare **104 témoins individuels REAL5 RAM historiques** scellés et revérifiés : **A1 8 + A2 74 + A3 6 + A5 16** (936 membres RAW taille/SHA256, deux sessions indépendantes par source) ; balaye 65 537 valeurs synthétiques puis des voisins de puissances de deux, contrôles exacts de décodeur **interne au modèle**, stabilité à répétition, discontinuités synthétiques et présence des cinq octets ; refuse capacité 0..4, null, recouvrement total/partiel de la capacité, vérifie les sentinelles et la non-mutation. Le contrôle négatif `--falsify` corrompt **seulement une copie locale du témoin** et doit quitter avec code non nul (`WILL_FAIL` CTest). Aucun fichier oracle historique n'est modifié.

Exécution portable, seule dans le CORE C99 :

```sh
cmake -S . -B /tmp/clk04-b0-gcc -DCMAKE_C_COMPILER=gcc -DBP_SANITIZERS=OFF
cmake --build /tmp/clk04-b0-gcc --target test_basic_time
ctest --test-dir /tmp/clk04-b0-gcc -R clk_04_b0 --output-on-failure
# Refaire clang, puis ON avec BP_SANITIZERS=ON (ASan + UBSan).
```

La bibliothèque `basic_time` est une cible statique hôte non reliée à `basic_executor`, `loco_basic_cli`, firmware ou HAL. Les tests de non-régression existants restent inchangés ; la CI du HEAD de PR reste à constater séparément sur GitHub.

## 5. Étapes bloquantes futures — soumises au Pilotage, NON démarrées

1. **Tokens/LIST** : preuve RAM `FF 46` et syntaxe/détokenisation dans les formes BASIC réellement observées ; le tokenizeur et le lister actuels ne prennent pas TIME.
2. **Expression/REAL5** : prévoir une valeur de résultat REAL5 indépendante de l'INTEGER16, son type, l'évaluation de `TIME` et des diagnostics CPC attestés ; pas de moteur REAL5 général inventé.
3. **Exécution/PRINT** : intégrer sans changer `BasicExecutor` ABI 796 ni contourner les transactions ; `PRINT REAL5` exact est un chantier distinct (sortie numérique CPC non universellement prouvée par A6/A7).
4. **Échantillonnage transactionnel** : l'appelant doit prendre **une seule photo `uint32_t ticks`** pour prévisualisation et commit, même avec évènements vidéo ; vérifier le chemin `RUN`, source directe, `STOP`/`CONT` et les erreurs avant tout commit. Aucune lecture d'horloge cachée à deux moments.
5. **Horloge réelle + lifecycle** : choix de l'origine, unités et cadence, reset, saut, débordement et interactions RUN/NEW/CLEAR/CONT demeurent **HOLD/UNVERIFIED** et exigent un mandat/oracle distinct. B0 n'interprète pas les discontinuités synthétiques comme un wrap CPC.

**Proposition à discuter, non GO :** découper B1 en un oracle lexical/expression/diagnostics et un raccord runtime transactionnel après arbitrage d'architecture. Aucun code B1 n'est livré.

**Frontières du diff :** nouveaux `core/basic_time.[ch]`, `tests/test_basic_time.c`, `tests/basic_time_cpc_ram_vectors.inc`, ce rapport, ajout hôte minimal dans `CMakeLists.txt`. Pas de modification A1–A7, `BasicExecutor`, session/runtime, tokenizer/listing, `firmware/`, `integration/`, `.github/`, CI-OPT3 ni PR #401. Aucun test CYD demandé : `ON_DEVICE_NOT_APPLICABLE_B0`.
