#!/bin/bash

rm -f /tmp/piDrum_running.txt
sync
  
echo tuer le processus piDrum : `pgrep -x piDrum`
kill -9 `pgrep -x piDrum`

