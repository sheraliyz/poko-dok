#!/bin/bash
# Yadro sinovlari oddiy kompyuterda: ./ishga-tushir.sh [cJSON papkasi]
set -e
cd "$(dirname "$0")"; C=../components/core; J=${1:-${IDF_PATH:?IDF_PATH kerak}/components/json/cJSON}; B=${YIGISH:-${TMPDIR:-/tmp}/poko-sinov}; mkdir -p "$B"
S="-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined"
pids=(); for f in keymap actions config engine wifi; do g++ -std=c++17 $S -Wall -Wextra -Wshadow -I$C/include -I"$J" -c $C/$f.cpp -o "$B/$f.o" & pids+=($!); done
gcc $S -I"$J" -c "$J/cJSON.c" -o "$B/cJSON.o" & pids+=($!)
g++ -std=c++17 $S -Wall -I$C/include -I"$J" -c yadro.cpp -o "$B/yadro.o" & pids+=($!)
g++ -std=c++20 $S -Wall -I$C/include -c wifi.cpp -o "$B/wifi-sinov.o" & pids+=($!)
for p in "${pids[@]}"; do wait $p; done
g++ $S "$B"/{keymap,actions,config,engine,cJSON,yadro}.o -o "$B/yadro"; g++ $S "$B"/{wifi,wifi-sinov}.o -o "$B/wifi"
"$B/wifi" & w=$!; k=0; "$B/yadro" || k=1; wait $w || k=1; exit $k
