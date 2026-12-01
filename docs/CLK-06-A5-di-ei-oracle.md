# CLK-06-A5 — Oracle CPC6128 DI/EI sur EVERY canaux 2/3

**Mandat GO Pilotage** : https://github.com/Kharn27/ESP32-Locomotive-Basic/issues/400  
**Nature** : phase A, acquisition CPC indépendante uniquement. Pas de code natif/CORE/firmware ni de CYD physique.  
**Base historique** : `main@ac4ff970bdcb1833bc54e600d6b6c3734b3b58eb` ; rapprochement additif avec `main@902f3abeaf6fc9244236b397ddd1f278cf545b09` (fusion #399). Branche `oracle/clk-06-a5-di-ei`. A1–A4 en lecture seule.

## Quatre programmes finis — questions, pas réponses codées

| Programme | Construction | Marqueurs imprimante |
| --- | --- | --- |
| S01 contrôle | `EI`, `EVERY 10,2`, boucle 8500, handler et `RETURN` | `PRE/POST`, `H2` et `R2` |
| S02 | `DI` avant armement ch2, fenêtres 4500/5500 autour de `EI` | `PRE/DI/EI/POST`, `H2` et `R2` |
| S03 | armement ch2 avant `DI`, deux fenêtres 4500/5500 puis `EI` | `PRE/DI/EI/POST`, `H2` et `R2` |
| S04 | `DI`, armement ch2 et ch3, fenêtres 5000/6000 puis `EI`, handlers distincts | `PRE2/3`, `DI2/3`, `EI2/3`, `POST2/3`, `ORDER` et `R2/R3` |

Tous les `DI` ont un `EI` explicite avant `END`. Les traces de handlers sont limitées aux quatre premières livraisons (S01–S03) et aux huit premières livraisons intercanaux (S04) ; **aucun compteur de livraison n'est plafonné**. `REMAIN` est appelé uniquement après les fenêtres. Les résultats numériques ne figurent pas dans le corpus.

## Mode opératoire et intégrité

```sh
python3 tools/clk_06_a5_di_ei_oracle.py --self-test
python3 tools/clk_06_a5_di_ei_oracle.py --check-sources
python3 -m unittest discover -s tests -p 'test_clk_06_a5_di_ei_oracle.py' -v
```

Le workflow isolé `.github/workflows/clk-06-a5-acquisition.yml` comprend trois jobs : négatifs HOST_ONLY, acquisition dans une image GHCR fixée, puis rejeu indépendant. Chacune des deux sessions `original/repeat` doit démarrer à partir d'un boot CPC autonome. Preuves : LIST écran/impresseur, capture RAM tokenisée, RUN écran/impresseur, logs/processus et horodatages, gate de vitesse **sans inférence de temps événementiel**, manifeste avec SHA256 et tailles, sceau hors RAW. Timeout, sortie absente, hash altéré ou session dupliquée => `UNVERIFIED`. ROM/SNA/DSK complets jamais archivés.

Pins exacts contrôlés : ROM CPC6128 `31c3668c67bea027dab698ece233c9434d9324f9ba7dac84db58f400b6689562` ; Caprice32 commit `8c778bf072a06fb7c23b9cccd179041db7f79a52` ; cap32 SHA256 `5170b3fc68ab116e7698e6e68a742e324d0e9dbfd87eeb7b2090e13c639f73eb` ; GHCR `sha256:7c2ac82df92a2df5c7305cc0bd70dc95124249fb46b2d893449f3d48395ced8c`. Helpers CLK-03 importés en lecture seule.

Référence **ROM seulement**, non observation : BASIC `DI` `C997` appelle `KL EVENT DISABLE BD04`, BASIC `EI` `C99D` appelle `KL EVENT ENABLE BD07`; tokens RAM `DB/DC`.

## Matrice observationnelle

Les cases ci-dessous restent **UNVERIFIED** tant qu'aucun octet de la campagne et aucune capture écran n'ont été vérifiés et scellés. Une divergence entre deux sessions est classée `INCONCLUSIVE`, jamais dissimulée.

| Cas | original | repeat | Observations |
| --- | --- | --- | --- |
| S01 | NON ACQUIS | NON ACQUIS | UNVERIFIED |
| S02 | NON ACQUIS | NON ACQUIS | UNVERIFIED |
| S03 | NON ACQUIS | NON ACQUIS | UNVERIFIED |
| S04 | NON ACQUIS | NON ACQUIS | UNVERIFIED |

Aucune conclusion de priorité universelle, simultanéité, file d'attente, granularité temporelle ou compatibilité native. La classification des observations CPC se fait après inspection de l'archive authentique.

**Barrière** : ce nouveau workflow n'est pas enregistré dans le routeur OPT3 partagé en phase A. Si `UNKNOWN_OR_MISSING_WORKFLOW`, **STOP intégration**, mandat C1 à obtenir du Pilotage ; pas de waiver, ni modification de `tools/ci/opt3_routing.py`, CI-ARCH ou route numérique. La PR doit rester DRAFT, non fusionnée. **CYD : ON_DEVICE_NOT_APPLICABLE_A5**.

## Revue indépendante post-acquisition (historique 19/11/2026)

**Note de méthode :** cette revue est postérieure à la capture. Elle ne modifie
ni le corpus, ni le manifeste RAW, ni les champs `screen_review=UNVERIFIED`
enregistrés automatiquement. La matrice « NON ACQUIS » ci-dessus est l'état
**initial** du protocole, pas le verdict post-acquisition. La décision et
l'inspection contradictoire du Pilotage sont traçables dans
[PR #401 / verdict](https://github.com/Kharn27/ESP32-Locomotive-Basic/pull/401#issuecomment-7306718204).

### Sources authentiques, empreintes et statut

**HEAD authentique des huit captures :**
`777d176364b05290fb75b07061663e6155e25974`.
Workflow [run #44574477014](https://github.com/Kharn27/ESP32-Locomotive-Basic/actions/runs/44574477014),
acquisition et rejeu indépendant **3/3 jobs SUCCESS** sur ce HEAD.

| Archive GitHub d'origine | Taille ZIP | SHA256 exact du ZIP |
| --- | ---: | --- |
| [RAW #14557123097](https://github.com/Kharn27/ESP32-Locomotive-Basic/actions/runs/44574477014/artifacts/14557123097) `clk-06-a5-raw-777d1763.zip` | 183057 octets | `22ed338298d44a01dff469d496e7bbbc3ac163ef77a654a7fbb107053a631042` |
| [Sceau externe #14556908573](https://github.com/Kharn27/ESP32-Locomotive-Basic/actions/runs/44574477014/artifacts/14556908573) `clk-06-a5-seal-777d1763.zip` | 321 octets | `d59a62f2d9bb895f9202d86718cfae74f434d4eaea5d9d4399d6a1e7b71d0c2e` |

**SHA256 indépendant de `manifest.json` :**
`7aa748670ca07cd164fb608865eaba558c2708050372622a4adfd2a82a40904e`;
`manifest.head` = HEAD historique ci-dessus,
`manifest.status=ACQUIRED_PENDING_SCREEN_REVIEW`,
corpus SHA256
`0ef5a0f28bded10b8c2dfce11ff5a48c4ac7d001ec4a494ee5de7b0c45dc93a5`.
Le RAW contient **119 entrées ZIP dont 118 fichiers inventoriés** : leurs
**118 SHA256 et tailles** ont été vérifiés indépendamment par le Pilotage.
Les ZIP sont des originaux : une extraction/recompression ne peut pas
être revendiquée comme « archive bit-à-bit ».
Aucune ROM/SNA/DSK complète n'est archivée.

### Matrice d'observation — huit cellules imprimante CPC

Tous les champs ci-dessous proviennent des **octets bruts `run/printer.dat`**,
séparateurs `\r\n` et espaces CPC conservés. Les suites `H2` et `ORDER`
sont plafonnées à l'impression seulement, **pas** aux compteurs BASIC.
Les sorties original/repeat sont identiques octet pour octet pour chaque cas.

| Cellule | Valeurs observées | Octets | SHA256 de `run/printer.dat` |
| --- | --- | ---: | --- |
| S01/original | PRE=0, H2=1..4, POST=21, R2=9 | 99 | `7bc45b69b4bb46ce9555cdba2c833af1a2c61afddc4c404a74c25c77fc19125b` |
| S01/repeat | PRE=0, H2=1..4, POST=21, R2=9 | 99 | `7bc45b69b4bb46ce9555cdba2c833af1a2c61afddc4c404a74c25c77fc19125b` |
| S02/original | PRE=0, DI=0, H2=1..4, EI=12, POST=25, R2=4 | 124 | `bd7f8dd5a70dd51244095a25da0b5bb2c9daef0c3472011fdc749326be7d90d3` |
| S02/repeat | PRE=0, DI=0, H2=1..4, EI=12, POST=25, R2=4 | 124 | `bd7f8dd5a70dd51244095a25da0b5bb2c9daef0c3472011fdc749326be7d90d3` |
| S03/original | PRE=0, DI=0, H2=1..4, EI=12, POST=25, R2=4 | 124 | `a8586d3c3e527eebababfb2e154698ef7c8d9568d69a9e4446bf83cb89567daa` |
| S03/repeat | PRE=0, DI=0, H2=1..4, EI=12, POST=25, R2=4 | 124 | `a8586d3c3e527eebababfb2e154698ef7c8d9568d69a9e4446bf83cb89567daa` |
| S04/original | PRE2/3=0/0, DI2/3=0/0, ORDER 1..8=(n,3,n), EI2/3=14/12, POST2/3=29/24, R2/R3=1/1 | 317 | `7954759a487ccffc6abf52391925e2a807c9d9b782ffb237414a4ebf05f1c55b` |
| S04/repeat | PRE2/3=0/0, DI2/3=0/0, ORDER 1..8=(n,3,n), EI2/3=14/12, POST2/3=29/24, R2/R3=1/1 | 317 | `7954759a487ccffc6abf52391925e2a807c9d9b782ffb237414a4ebf05f1c55b` |

Les captures RAM `program.bin`, `LIST/printer.dat`, `LIST` et `RUN`
PNG sont également identiques original/repeat au niveau octet pour chaque
programme. **22 PNG décodables**, **18 boot/LIST/RUN examinés** ;
l'écran affiche `Ready` après chaque cas. Deux boots CPC BASIC 1.1
indépendants ; gates 300.39/300.40 ticks par seconde hôte vérifient la
stabilité du banc seulement, **pas** une granularité 1/50 s.

**Incident FAIL conservé :** [premier essai #44572579674](https://github.com/Kharn27/ESP32-Locomotive-Basic/actions/runs/44572579674),
HEAD `9789fc94c74730d6f553c14f9ec14249750acb72` :
`LIST_PRINTER_EMPTY` pour S04 encore en cours de LIST.
Archive partielle non scellée, **jamais requalifiée en PASS**.
Les délais de LIST ont été rectifiés et la campagne 4×2 **reprise en entier**
au HEAD historique `777d176…`.

**Portée vérifiable :** `CPC_ORACLE_VERIFIED` sur S01–S04 × 2 sessions
au **HEAD historique seulement**. Ce corpus ne prouve ni priorité universelle
entre canaux, ni simultanéité imposée, ni cadence absolue ni DI/EI natif
ou TIME/CLK-07/08. La preuve du HEAD C1 final exige une **nouvelle
acquisition/rejeu 3 jobs** ; aucun transfert d'attribution automatique.

### GO correctif CLK-06-A5-C1

[GO Pilotage du 01/12/2026](https://github.com/Kharn27/ESP32-Locomotive-Basic/pull/401#issuecomment-7306718204) :
la restriction historique sur OPT3 est levée **uniquement** pour
l'enregistrement nominatif A5 dans `CPC_ACQUISITION`, avec
**50 workflows, 5 familles**, négatifs falsifiants et sans waiver.
Le workflow A5 corrige seulement les étiquettes informatives A4→A5,
sans mutation des mécanismes de capture, du collecteur ni des sources.
Les deux ZIP historiques sont désormais conservés **bit-à-bit dans le dépôt** :
`tests/fixtures/cpc6128/clk_06_a5_di_ei/evidence/clk-06-a5-raw-777d1763.zip`
et `tests/fixtures/cpc6128/clk_06_a5_di_ei/evidence/clk-06-a5-seal-777d1763.zip`.
Leurs Git blob SHA1 `bd51642e213504126b2d1c74cd3c085004f5ba97`
et `d4dbc23487e9abdeb1d71d7163c24b9fa5aed0a8` sont identiques
à `git hash-object` exécuté sur les deux ZIP originaux.
CI-OPT3 vérifie désormais sur chaque HEAD les SHA256 et tailles des ZIP,
l'inventaire brut, le manifeste, le HEAD historique et le sceau externe,
avec falsifications de corruption/troncature. Le manifeste RAW lui-même
n'a pas été modifié. Voir le `README.md` dans le dossier `evidence/`.

**Statut :** PR #401 DRAFT, non fusionnée ; revue et décision réservées
au Pilotage. CYD : `ON_DEVICE_NOT_APPLICABLE_A5`.
