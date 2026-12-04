#!/usr/bin/env bash
# ============================================================
#  Compile chaque TP avec le VRAI compilateur (arduino-cli).
#
#  Usage :  scripts/compile-all.sh              # tous les TP (hors TP 03 : voir --mkr)
#           scripts/compile-all.sh 25 38        # seulement les TP 25 et 38
#           scripts/compile-all.sh --mkr        # compile aussi le TP 03 (nécessite install-deps.sh --mkr)
#
#  arduino-cli veut un dossier de croquis portant le même nom que le .ino :
#  on copie donc chaque src/main.ino dans un dossier temporaire  <TP>/main/main.ino.
# ============================================================
set -uo pipefail
cd "$(dirname "$0")/.."

AVEC_MKR=0
NUMEROS=()
for argument in "$@"; do
  if [ "$argument" = "--mkr" ]; then AVEC_MKR=1; else NUMEROS+=("$argument"); fi
done

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
echec=0; total=0

for dossier in [0-9][0-9]-*/; do
  dossier="${dossier%/}"; numero="${dossier%%-*}"
  if [ "${#NUMEROS[@]}" -gt 0 ]; then
    garder=0; for n in "${NUMEROS[@]}"; do [ "$(printf '%02d' "$((10#$n))")" = "$numero" ] && garder=1; done
    [ "$garder" = "0" ] && continue
  fi
  carte="arduino:avr:uno"
  if [ "$numero" = "03" ]; then
    if [ "$AVEC_MKR" = "0" ]; then echo "$dossier : IGNORE (carte MKR : utiliser --mkr)"; continue; fi
    carte="arduino:samd:mkrwifi1010"
  fi
  mkdir -p "$TMP/$dossier/main"; cp "$dossier/src/main.ino" "$TMP/$dossier/main/main.ino"
  total=$((total + 1))
  if sortie=$(arduino-cli compile --fqbn "$carte" --warnings default "$TMP/$dossier/main" 2>&1); then
    taille=$(echo "$sortie" | grep -E "Sketch uses|croquis utilise" | sed -E 's/ de l.espace.*//; s/Maximum.*//' | head -1)
    echo "$dossier : OK  $taille"
    echo "$sortie" | grep "warning" | grep "main.ino" | head -3
  else
    echo "$dossier : ECHEC"; echo "$sortie" | grep -E "error|Error" | head -5; echec=$((echec + 1))
  fi
done
echo "--- $((total - echec))/$total croquis compilés"
exit $echec
