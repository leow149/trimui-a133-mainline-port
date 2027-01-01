# game_press.sh: on the handheld, Brotato's title screen with less and less memory, about 2 min
D=/storage/roms/ports/brotato; rm -f $D/log/*; uname -v
BROTATO_MAX=175 BROTATO_OPTS="--audio-driver Dummy" bash /storage/roms/ports/Brotato.sh; sleep 42
/storage/gputest/press $(ls $D/log/*.txt) 20 ${LEVELS:-0 60 100 140}; systemctl stop brotato
