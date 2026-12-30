#!/bin/bash

#Notice
# demarrage : sudo service piDrum start
# arret : sudo service piDrum stop
# Pour ajouter le service piDrum de manière à ce que piDrum démarre automatiquement : 
# Script /etc/init.d/piDrum (copie de piDrum_service)
# Voir piDrum dans les répertoire /etc/rcX.d
# ajouter le service au démarrage : sudo update-rc.d piDrum defaults (avec le fichier /etc/init.d/piDrum existant)
# Pour supprimer le service piDrum : sudo update-rc.d piDrum disable
# pour remonter en RW : sudo mount -o remount,rw /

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
	cp log_piDrum.txt log_piDrum.pre_exec.txt
	
    mv log_piDrum.txt log_piDrum.txt.tmp
    tail -c 10000000 log_piDrum.txt.tmp > log_piDrum.txt
    rm -f log_piDrum.txt.tmp
    
    #echo  ""                                                                       >> log_piDrum.txt
    #echo  `date`                                                                   >> log_piDrum.txt
    #echo  "======================================================================" >> log_piDrum.txt
    #echo  "======================================================================" >> log_piDrum.txt
    #echo  "====================== Nouvelle execution ============================" >> log_piDrum.txt
    #echo  "======================================================================" >> log_piDrum.txt
    #echo  "======================================================================" >> log_piDrum.txt
    ./piDrum -t $portList 2>&1 >> log_piDrum.txt  &
  else
    ./piDrum $portList 2>&1 > /dev/null &
  fi
  
  sleep 1
    
  #en plus de ca on va le mettre RT
  chrt -f -p 99 `pgrep -x piDrum`
  
  wait
  echo `date`" stop" >> /tmp/piDrum_arrete.txt
  #ecrire tout ce qu'il y a a ecrire
  sync
}

#temporairement, remonter en RW
#mount -o remount,rw / ; fs_mode=$(mount | sed -n -e "s/^.* on \/ .*(\(r[w|o]\).*/\1/p")

#configuration de la carte son
chmod u+rwx ./configure_piDrum.sh
chmod u+rwx ./rpi-cirrus-functions.sh
./configure_piDrum.sh > /dev/null 2>&1

#echo  ""                                                                       >> log_piDrum.txt
#echo  `date`                                                                   >> log_piDrum.txt
#echo  "======================================================================" >> log_piDrum.txt
#echo  "======================================================================" >> log_piDrum.txt
#echo  "================================ BOOT ================================" >> log_piDrum.txt
#echo  "======================================================================" >> log_piDrum.txt
#echo  "======================================================================" >> log_piDrum.txt

touch /tmp/piDrum_running.txt
chmod uga+rw /tmp/piDrum_running.txt

#boucle pour relancer automatiquement
while [ -f /tmp/piDrum_running.txt ]
do
  run_pidum
  sleep 1
done

echo "" > /tmp/piDrum_arrete.txt
echo "piDrum arrete"


