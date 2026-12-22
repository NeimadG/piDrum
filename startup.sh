#!/bin/bash

trouverTty () {
local usbDesc=`lsusb | grep $1`
if [ -z "$usbDesc" ] ; then
  echo ""
else

  local dev=`echo $usbDesc | sed 's/^Bus [0-9]* Device 0*\([0-9]*\).*/\1/'`
  local port=`dmesg | egrep "1-1\..*device number $dev" | sed 's/.*usb 1-1\.\([0-9]*\).*/\1/'`
  local tty=`dmesg | grep 1-1.$port | grep tty | tail -n 1 | sed 's/^.*tty\([0-9a-zA-Z_]*\).*/tty\1/'`
  echo $tty
fi
}

run_pidum () {
  #s'il y a un peripherique USB connecte sur le port 2, activer la sauvegarde des traces
  numUsb=`ls /dev/serial/by-path/ | sed 's/.*0:1\.\(.\).*/\1/' | grep 2`

  portList=
  portIhm=`trouverTty 2341:0001`
  if [ ! -z "$portIhm" ] ; then
    portList="$portList -portIhm $portIhm"
  fi

  portPiezo=`trouverTty 1a86:7523`
  if [ ! -z "$portIhm" ] ; then
    portList="$portList -portPiezo $portPiezo"
  fi


  if [ ! -z "$numUsb" ] ; then
	#sauvegarder le fichier de log precedent
	cp log_pidrum.txt log_pidrum.pre_exec.txt
	
    mv log_pidrum.txt log_pidrum.txt.tmp
    tail -c 10000000 log_pidrum.txt.tmp > log_pidrum.txt
    rm -f log_pidrum.txt.tmp
    
    #echo  ""                                                                       >> log_pidrum.txt
    #echo  `date`                                                                   >> log_pidrum.txt
    #echo  "======================================================================" >> log_pidrum.txt
    #echo  "======================================================================" >> log_pidrum.txt
    #echo  "====================== Nouvelle execution ============================" >> log_pidrum.txt
    #echo  "======================================================================" >> log_pidrum.txt
    #echo  "======================================================================" >> log_pidrum.txt
    #./piDrum -t $portList 2>&1 >> log_pidrum.txt  &
  else
    ./piDrum $portList 2>&1 > /dev/null &
  fi
  
  sleep 1
    
  #en plus de ca on va le mettre RT
  chrt -f -p 99 `pgrep -x piDrum`
  
  wait
  echo `date`" stop" >> /tmp/pidrum_arret.txt
  #ecrire tout ce qu'il y a a ecrire
  sync
}

#temporairement, remonter en RW
mount -o remount,rw / ; fs_mode=$(mount | sed -n -e "s/^.* on \/ .*(\(r[w|o]\).*/\1/p")

#configuration de la carte son
chmod u+rwx ./configure_piDrum.sh
chmod u+rwx ./rpi-cirrus-functions.sh
./configure_piDrum.sh > /dev/null 2>&1

echo  ""                                                                       >> log_pidrum.txt
echo  `date`                                                                   >> log_pidrum.txt
echo  "======================================================================" >> log_pidrum.txt
echo  "======================================================================" >> log_pidrum.txt
echo  "================================ BOOT ================================" >> log_pidrum.txt
echo  "======================================================================" >> log_pidrum.txt
echo  "======================================================================" >> log_pidrum.txt

touch /tmp/pidrum_running.txt
chmod uga+rw /tmp/pidrum_running.txt


#boucle pour relancer automatiquement
while [ ! -s /tmp/pidrum_running.txt ]
do
  run_pidum
  sleep 1
done

echo "" > /tmp/pidrum_arrete.txt


