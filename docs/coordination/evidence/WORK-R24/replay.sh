#!/usr/bin/env bash
# Run at isolated review24 root next to lock24, out24, review23, lock23 and out23.
set -eu
D=$(cd "$(dirname "$0")" && pwd)
export ARM23=src/obj-mk3-stm32 REVIEW24=1
T=$(mktemp -d)
echo "$T"
(cd ../review23; python3 -u "$D/compare23.py" ../lock23/snes ../out23/snes "$T/old" >"$T/old.log")
bash "$D/bridge.sh" "$S9"
for i in ingress suite panel toggle stock stall plain; do
 (
 case $i in
 ingress) export INGRESS=1;;
 suite) ;;
 panel) export CONTINUOUS=1 PANEL=1;;
 toggle) export CONTINUOUS=1 TOGGLE=1;;
 stock) export CONTINUOUS=1 STOCK=1;;
 stall) export CONTINUOUS=1 PANEL=1 STALL=1;;
 plain) export CONTINUOUS=1;;
 esac
 bash "$D/check.sh" ../lock24/snes ../out24/snes >"$T/$i.log"
 echo "$i PASS"
 )
done
