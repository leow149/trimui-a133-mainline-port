#!/bin/bash
# db.sh: build the handheld driver and copy it there; fails when the build failed
cd $(dirname $0); ./dev.sh start; ./dev.sh get > db.log 2>&1; if grep -qE " error:|FAILED|stopped" db.log; then grep -E " error:|FAILED" db.log | head -8; echo BUILD FAILED; exit 1; fi; scp -q dev.so rocknix:/tmp/g/dev.so; ls -l --time-style=+%T dev.so | awk '{print "built", $6}'
