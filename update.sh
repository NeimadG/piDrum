#!/bin/sh

sudo mount -o remount,rw /
cp -v bin/Release/piDrum /opt/piDrum/
cp -v config/* /opt/piDrum/config/
cp -v startup.sh /opt/piDrum/
cp -v shutdown.sh /opt/piDrum/
cp -v utils/configure_piDrum.sh /opt/piDrum/
cp -v utils/rpi-cirrus-functions.sh /opt/piDrum/
cp -v piDrum_service /etc/init.d/piDrum
