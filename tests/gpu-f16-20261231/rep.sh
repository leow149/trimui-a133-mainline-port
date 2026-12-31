# rep.sh SO: is the picture the same in every run? F16SOP, mp-gluni and the random shaders, three times
cd "$(dirname "$0")"; ssh root@169.254.170.2 'ls /tmp/f16/rnd >/dev/null 2>&1' || tar cf - rnd | ssh root@169.254.170.2 'tar xf - -C /tmp/f16'
for i in 1 2 3; do bash step.sh rep$i PCO_F16=1 $1 mp-gluni rnd; done
for i in 2 3; do python3 pcmp.py pic/rep1 pic/rep$i | cut -c1-200; done
