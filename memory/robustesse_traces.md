# Prétraitement embarqué, visualisation des tracés et robustesse (10/12/2026)

Suite de `bringup_stm32n6_console_horloges.md` : la carte fonctionne (souris,
NOR, NPU). Cette note décrit ce qui a été ajouté le 10/12 pour obtenir des
prédictions justes, et **comment lancer la session d'étiquetage** (§5).

---

## 1. Prétraitement en C (firmware)

- `Core/Src/preprocess.c` / `Core/Inc/preprocess.h` : portage, fonction par
  fonction, de `preprocess_sequence()` (strip zéros → recadrage → passe-bas →
  rééchantillonnage 128 → normalisation RMS), puis quantification int8.
  Arrondis identiques à numpy (`rint`, percentile linéaire, `linspace` float32).
- `app_preprocess_sequence()` (`sensor_app.c`) l'appelle. Échelle et zéro du
  tenseur d'entrée lus dans `stai_network.h` via `stai_model_get_input_quant()`.
- Vérification PC : `venv/bin/python tools/preprocess_check.py` (compile le C
  avec gcc, compare à Python sur les 2563 CSV) → 2562/2563 identiques,
  1 valeur sur 656 128 à ±1.
- Le prétraitement Python est maintenant dans `ml/preprocessing.py` (numpy
  seul) ; `poc_autokeras.py` le réimporte.

## 2. Reconstitution des tracés (`tools/trace_view.py`)

- Double intégration de l'accélération (vitesse ramenée à 0 au début et à la
  fin), **axes X et Y inversés** (capteur monté à 180°). Validé sur le dataset.
- Firmware : bloc `RAW: n` + n lignes `x y` avant chaque inférence
  (`APP_DUMP_RAW 1U`, `main.h`, ~1 s d'envoi), ligne `IN:` (entrée int8 NPU).
- `console.py --plot` (direct) ; `trace_view.py [journal]` (relecture, défaut
  `tools/logs/latest.log`), `--png` pour exporter. Touches : ←/→ historique,
  0-9 exemples du dataset (+ enregistrement avec `--save`).
- Les outils PC lisent la quantification dans `stai_network.h`
  (`tools/stai_quant.py`) et la signature des poids dans
  `deployment/network_data.xSPI2.bin` : rien à modifier après un nouveau modèle.

## 3. Analyse de la session du 10/12 09:00 (32 tracés, non étiquetés)

- Confusion dominante **0 ↔ 6**, déjà présente dans le dataset (19 des 42
  erreurs du modèle v1 sur le dataset complet) : 0 et 6 commencent pareil,
  seule la fin diffère. 2e confusion : 7 → 1.
- Tracés #18-#24 : 6 tracés **à l'envers** (départ au centre de la boucle).
- Échantillonnage ≈ 800 Hz ; tampon plein (3286) après ≈ 4,1 s (#7 tronqué).
- Le recadrage ne coupait rien ; les durées sont dans la plage du dataset.
- Attention : de longs temps morts autour d'un geste court empêchent le
  recadrage (seuil = 12 % du 95e percentile, dominé par le repos).

## 4. Robustesse aux mauvais tracés

Principe : tracer à l'envers donne **les mêmes accélérations lues à rebours,
sans changement de signe** (le signe s'inverse deux fois à l'intégration).

| Modèle (TFLite INT8) | test dataset | test à l'envers | 6 reconnus sur la session* |
|---|---|---|---|
| v1 (ancien), 1 passe | **96,9 %** | 71,0 % | 11 |
| v1 + 2 passes (inversion à l'inférence) | 95,7 % | 95,5 % | 11 (corrige #18-#24 mais 6 → 3 ailleurs) |
| **v2a : entraîné avec inversion (déployé)** | 95,5 % | **95,3 %** | **16** |
| v2b : + vitesse variable + rognage 6 % | 95,3 % | 94,0 % | 15 |
| v2c : + rognage 12 % | 92,2 % | 93,0 % | 3 (le rognage efface la barre du 7) |

\* sans étiquettes : la session contenait surtout des 6.

Ce qui a été fait :
1. **Inversion à l'inférence** (firmware, `APP_TTA_REVERSE`, `main.h`) : 2
   passes NPU, la plus confiante gagne (ligne `DIR:`). **Désactivée par
   défaut (0U)** : inutile avec v2a, nuisible avec v1 (6 lu à rebours → 3).
2. **Réentraînement** (`ml/train_cnn1d.py`) : augmentations `AUG_REVERSE_PROB`
   (0.5, retenue), `AUG_TIME_WARP` et `AUG_CROP_MAX` (codées, mises à 0 : pas
   de gain mesuré). Prise en compte de `user_dataset/` (30 % gardés pour
   l'évaluation, liste dans `models/<nom>_user_test.txt`, poids ×5).
   `MODEL_NAME` choisit le nom des fichiers produits.
3. **Refus des cas douteux** (`APP_REJECT_PCT 60U`) : ligne `PRED: ? <p>`,
   affichée « Incertain → retracez » par la console et la fenêtre.

Évaluation : `venv/bin/python ml/evaluate_model.py [modèles…]` (test, test à
l'envers, `user_dataset/` ; 1 ou 2 passes ; incertains).

Fichiers : modèle déployé = v2a (`models/best_cnn1d_manual*`, copies
`models/v2a_rev*`). Ancien modèle : `models/v1_cnn1d*`,
`deployment/v1/` (poids + code réseau généré). Pour revenir à v1 :
`bash deployment/compilation.sh models/v1_cnn1d_int8.tflite`, rebuild, flash
avec `--weights`.

**À flasher** (app + poids, car le réseau a changé) :
```bash
venv/bin/python tools/console.py --build --flash --weights
```
Contrôle au démarrage : `NOR @0x70380000: 16 de f6 ae` (v2a ; v1 = f1 36 0f f1).

## 5. Lancer la session d'étiquetage

```bash
venv/bin/python tools/console.py --label                 # 5 essais par chiffre 0-9 (50 tracés)
venv/bin/python tools/console.py --label --repeat 10     # 10 essais par chiffre
venv/bin/python tools/console.py --label --digits 0167 --repeat 10   # chiffres ciblés
```
- La fenêtre affiche en grand le chiffre à tracer (ordre aléatoire) ; la
  console le rappelle (`➜ Tracez un 6 (12/50)`).
- Chaque tracé est enregistré dans `user_dataset/<chiffre>/user_<date>.csv`
  (format du dataset, `X,Y`) et dans l'index
  `user_dataset/sessions/session_<date>.csv` (prédiction, confiance, sens,
  incertain). Titre vert = correct, rouge = erreur, orange = incertain.
- **Retour arrière** : annule le dernier tracé (fichier supprimé, chiffre
  redemandé) — à utiliser si le tracé est raté (bouton relâché trop tôt…).
  **0-9** : corrige l'étiquette du tracé affiché. **Ctrl+C** : arrêt, bilan.
- Bilan par chiffre affiché à la fin.
- Conseils : tracer naturellement (c'est le but), varier un peu ; une partie
  des 6 dans les deux sens si on veut vérifier la robustesse.

Ensuite :
1. `venv/bin/python ml/evaluate_model.py models/v1_cnn1d_int8.tflite models/best_cnn1d_manual_int8.tflite`
   → précision réelle sur vos tracés, v1 contre v2a.
2. Réentraîner avec vos tracés : `venv/bin/python ml/train_cnn1d.py` (les
   prend automatiquement, l'évaluation finale porte sur les 30 % gardés).
3. Si meilleur : `bash deployment/compilation.sh`, puis
   `tools/console.py --build --flash --weights`.

`user_dataset/` n'est pas ignoré par Git (décider s'il faut le versionner).

## 6. Résultat de l'étiquetage et modèle v3 (10/12/2026, 10:55)

**Sessions :** 125 tracés étiquetés dans `user_dataset/` (index dans `user_dataset/sessions/`).
- Sur les 85 premiers tracés : v1 = 76,5 %, v2a = 78,8 %. Erreurs principales : 6→0, 1→7, 0→6 et 4→2.
- L'écart avec le dataset (~95 %) montre que l'utilisateur trace différemment.

**Réentraînement :** `ml/train_cnn1d.py`, avec `MODEL_NAME = "v3_user"`. 87 tracés de l'utilisateur sont ajoutés au train (répétés ×5), 38 sont gardés de côté (`models/v3_user_user_test.txt`).

| Modèle | Utilisateur (38), 1 passe | Utilisateur (38), 2 passes | Dataset, 1 passe | Dataset, 2 passes |
|---|---|---|---|---|
| v1 | 81,6 % | 73,7 % | 96,9 % | 95,7 % |
| v2a | 81,6 % | 84,2 % | 95,5 % | 94,9 % |
| **v3** | 94,7 % | **97,4 %** | 95,3 % | **96,1 %** |

**Déployé :**
- v3, copié dans `models/best_cnn1d_manual*` ;
- STEdgeAI : quantification d'entrée/sortie inchangée ;
- signature des poids dans la NOR : `b3 f2 d4 fa` ;
- `APP_TTA_REVERSE 1U` (2 passes, ~900 µs).

**Sauvegardes :** `deployment/v2a/` (poids + code réseau) et `models/v2a_rev*`.

**Flashé le 10/12/2026** (`venv/bin/python tools/console.py --build --flash --weights`, puis débrancher et rebrancher l'USB) : sur la carte, la reconnaissance est meilleure qu'avec v2a.

**Clavier pendant `--label` :** les touches se tapent **dans le terminal**. La fenêtre matplotlib ne recevait pas le clavier.
- Retour arrière ou `u` : annuler le dernier tracé ;
- `0` à `9` : corriger l'étiquette du tracé affiché ;
- ← / → ou `p` / `n` : historique.

**Incident non expliqué :** à 09:42:50, la carte est restée muette après « Acquire state », sans le message d'erreur INT1 attendu au bout de 500 ms. RESET a suffi. Si ça recommence, noter la couleur de la LED de la souris (rouge = bloquée en acquisition, verte = liaison série).
