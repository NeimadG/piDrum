import time
import rtmidi

midiout = rtmidi.MidiOut()
available_ports = midiout.get_ports()
print "out : " + str(available_ports)

midiin = rtmidi.MidiIn()
available_ports_in = midiin.get_ports()
print "in :  " + str(available_ports_in)

def inClbk(a, b):
    print "Callback Midi in " + str((a, b))

midiout.open_port(1)

    
#midiin.open_port(0)
#midiin.set_callback(inClbk)

#print dir(midiin)

# while True:
    # time.sleep(0.2)
    
while True:
    note_on = [0x90, 0x3C, 0x70] # channel 1, middle C, velocity 112
    note_off = [0x80, 0x3C, 0]
    midiout.send_message(note_on)
    print str(note_on)
    time.sleep(0.99)
    # midiout.send_message(note_off)
    # print str(note_off)
    # time.sleep(0.2)

del midiout
