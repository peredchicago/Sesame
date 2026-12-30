#!/usr/bin/env bash
# Compile _essai/sesame-essai.exe : la version d'essai, où un événement Windows remplace le vrai clic.
# Ne jamais s'en servir comme outil : elle accepte un « Oui » donné par un programme.
set -e
cd "$(dirname "$0")"
rm -rf _essai/src && mkdir -p _essai/src/natif
cp ./*.blood _essai/src/ && cp natif/*.c _essai/src/natif/
sed -i 's/"-std=c23"/"-std=c23", "-DSESAME_ESSAI"/' _essai/src/package.blood
cd _essai/src && blood build sesame.main -o ../sesame-essai.exe
