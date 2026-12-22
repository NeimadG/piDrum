. ~/cirrusUseCases/Reset_paths.sh -q
. ~/cirrusUseCases/Playback_to_Lineout.sh -q

#chemins:
#Linein (IN3) -> EQ1/2  -> HPOUT1L/R (Lineout)
#                       -> HPOUT2L/R (Headset)


amixer -q -Dhw:sndrpiwsp cset name='EQ1 Input 1' IN3L
amixer -q -Dhw:sndrpiwsp cset name='EQ2 Input 1' IN3R
amixer -q -Dhw:sndrpiwsp cset name='EQ1 Input 2' None
amixer -q -Dhw:sndrpiwsp cset name='EQ2 Input 2' None
amixer -q -Dhw:sndrpiwsp cset name='EQ1 Input 3' None
amixer -q -Dhw:sndrpiwsp cset name='EQ2 Input 3' None
amixer -q -Dhw:sndrpiwsp cset name='EQ1 Input 4' None
amixer -q -Dhw:sndrpiwsp cset name='EQ2 Input 4' None

# Setup HPOUT1 input path and volume
amixer -q -Dhw:sndrpiwsp cset name='HPOUT1L Input 1' EQ1
amixer -q -Dhw:sndrpiwsp cset name='HPOUT1R Input 1' EQ2
amixer -q -Dhw:sndrpiwsp cset name='HPOUT1L Input 2' None
amixer -q -Dhw:sndrpiwsp cset name='HPOUT1R Input 2' None
amixer -q -Dhw:sndrpiwsp cset name='HPOUT1L Input 3' None
amixer -q -Dhw:sndrpiwsp cset name='HPOUT1R Input 3' None
amixer -q -Dhw:sndrpiwsp cset name='HPOUT1L Input 4' None
amixer -q -Dhw:sndrpiwsp cset name='HPOUT1R Input 4' None
# Unmute the HPOUT1 Outputs
amixer -q -Dhw:sndrpiwsp cset name='HPOUT1 Digital Switch' on

# Setup HPOUT2 input path and volume
amixer -q -Dhw:sndrpiwsp cset name='HPOUT2L Input 1' EQ1
amixer -q -Dhw:sndrpiwsp cset name='HPOUT2R Input 1' EQ2
amixer -q -Dhw:sndrpiwsp cset name='HPOUT2L Input 2' None
amixer -q -Dhw:sndrpiwsp cset name='HPOUT2R Input 2' None
amixer -q -Dhw:sndrpiwsp cset name='HPOUT2L Input 3' None
amixer -q -Dhw:sndrpiwsp cset name='HPOUT2R Input 3' None
amixer -q -Dhw:sndrpiwsp cset name='HPOUT2L Input 4' None
amixer -q -Dhw:sndrpiwsp cset name='HPOUT2R Input 4' None
# Unmute the HPOUT2 Outputs
amixer -q -Dhw:sndrpiwsp cset name='HPOUT2 Digital Switch' on



sudo modprobe snd-seq-midi
