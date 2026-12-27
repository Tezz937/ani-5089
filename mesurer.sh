#!/bin/bash
# Jalon 4 : mesure du cout du dessin, stereo contre mono, version de base contre version optimisee.
# Trois tours pour voir la dispersion. Chaque execution ajoute une ligne a mesures-s4.txt.
EXE=Build/Bin/Release-Windows/SalleEvacuation/SalleEvacuation.exe
[ -f "$EXE" ] || EXE=Build/Bin/Debug-Windows/SalleEvacuation/SalleEvacuation.exe
echo "executable : $EXE"
rm -f mesures-s4.txt
export NK_GFX_BACKEND=dx11
for tour in 1 2 3; do
  for opts in "" "--optimise" "--mono" "--mono --optimise"; do
    echo "tour $tour : $opts"
    "$EXE" --images 1500 --sans-son --mesure $opts
  done
done
cat mesures-s4.txt
