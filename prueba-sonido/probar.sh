#!/bin/zsh
set -eo pipefail
if [[ $# -ne 3 ]]; then
  echo "Uso: ./probar.sh archivo.wav TONICA ESCALA"
  echo "Tonicas: C C# D D# E F F# G G# A A# B"
  echo "Escalas: mayor menor penta-mayor penta-menor frigia"
  exit 1
fi
entrada=${1:A}
cd ${0:A:h}
[[ -d ../build ]] || cmake -S .. -B ../build -G Ninja -DCMAKE_BUILD_TYPE=Release > /dev/null
cmake --build ../build --target spliffly_render > /dev/null
nombre=$(echo "${entrada:t:r}-$2-$3" | sed 's/#/s/g; s/[^A-Za-z0-9_-]/_/g')
carpeta=resultados/$nombre
mkdir -p $carpeta
temporal=$(mktemp -d)
trap 'rm -rf $temporal' EXIT
afconvert -f WAVE -d LEF32@44100 "$entrada" $temporal/entrada.wav
../build/spliffly_render $temporal/entrada.wav $carpeta $2 $3 | tee $carpeta/medidas.txt
sed "s/__NOMBRE__/$nombre/g" plantilla.html > $carpeta/escuchar.html
echo "Listo: $PWD/$carpeta/escuchar.html"
[[ -n $SIN_ABRIR ]] || open $carpeta/escuchar.html
