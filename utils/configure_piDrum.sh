#!/bin/sh

MYDIR=$(dirname "$0")
. "${MYDIR}/rpi-cirrus-functions.sh"


input_and_volume() {
    mixer "$1" "$2"
    mixer "$1 Volume" "$3"
}

# mute Line Out, Headset
mixer "${line_out} Digital Switch" off
mixer "${headset_out} Digital Switch" off

# router line_in -> LPHFilter -> RPi
# temporairement depuis DMIC
record_from_linein
#record_from_dmic


#si besoin
#amixer -q -c RPiCirrus cset name="LHPF3 Mode" "Low-pass"
#amixer -q -c RPiCirrus cset name="LHPF4 Mode" "Low-pass"
#amixer -q -c RPiCirrus cset name="LHPF3 Coefficients" "2000,3"
#amixer -q -c RPiCirrus cset name="LHPF4 Coefficients" "2000,3"
#amixer -q -c RPiCirrus cset name="HPOUT1L Input 2" "LHPF3"
#amixer -q -c RPiCirrus cset name="HPOUT1R Input 2" "LHPF4"


#setup_filter "High-pass" "240,3"

#nouveau signaux
line_in_filteredL="LHPF1"
line_in_filteredR="LHPF2"

#config EQ1 a EQ4
for INP in 2 3 4 ; do
	mixer "EQ1 Input $INP"  None
	mixer "EQ2 Input $INP"  None
	mixer "EQ3 Input $INP"  None
	mixer "EQ4 Input $INP"  None
done

echo "Playback vers EQ1/2 et EQ3/4"
input_and_volume "EQ1 Input 1"  ${rpi_out_if}1 32
input_and_volume "EQ2 Input 1"  ${rpi_out_if}2 32
input_and_volume "EQ3 Input 1"  ${rpi_out_if}1 32
input_and_volume "EQ4 Input 1"  ${rpi_out_if}2 32

echo "EQ1/2 vers Headset et EQ1/2 LineOut"

for INP in 3 4 ; do
	mixer "${line_out}R Input $INP"  None
	mixer "${line_out}L Input $INP"  None
	mixer "${headset_out}R Input $INP"  None
	mixer "${headset_out}L Input $INP"  None
done

input_and_volume "${headset_out}L Input 1"  EQ1 32
input_and_volume "${headset_out}R Input 1"  EQ2 32
input_and_volume "${line_out}L Input 1"     EQ3 32
input_and_volume "${line_out}R Input 1"     EQ4 32
for IDENT in "${line_out}" "${headset_out}" ; do
	input_and_volume "${IDENT}L Input 2"  ${line_in_filteredL} 32
	input_and_volume "${IDENT}R Input 2"  ${line_in_filteredR} 32
done

#mixer "${line_out}R Input 1"  EQ1
#mixer "${line_out}L Input 1"  EQ2
#mixer "${line_out}R Input 2"  IN3R
#mixer "${line_out}L Input 2"  IN3L
#mixer "${headset_out}R Input 1"  EQ1
#mixer "${headset_out}L Input 1"  EQ2
#mixer "${headset_out}R Input 2"  IN3R
#mixer "${headset_out}L Input 2"  IN3L

#for LR in L R ; do
#	mixer "${headset_out}${LR} NG EPOUT" off
#	for LR2 in L R ; do
#		mixer "${headset_out}${LR} NG ${headset_out}${LR}" off
#		mixer "${headset_out}${LR} NG ${line_out}${LR}" off
#		mixer "${headset_out}${LR} NG SPKDAT1${LR}" off
#		mixer "${headset_out}${LR} NG SPKOUT${LR}" off
#	done
#done

# unmute Line Out, Headset
mixer "${line_out} Digital Switch" on
mixer "${headset_out} Digital Switch" on
