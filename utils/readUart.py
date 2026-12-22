import serial
import time
import sys

#OK sur neipi2:
# Linux neipi2 4.4.50-v7+ #970 SMP Mon Feb 20 19:18:29 GMT 2017 armv7l GNU/Linux
#KO sur 4.9. Utiliser :
# dtoverlay=midi-uart0


for rate in [38400]: #range(20000, 50000, 1000):
    port = serial.Serial("/dev/ttyAMA0", baudrate=rate , timeout=0)

    print "\nDebit " + str(rate) + " conf : " + str(port.baudrate)
    cnt = 0
    startTime = time.time()
    while time.time() - startTime < 100000:
        c = port.read()
        if len(c) != 0:
            for char in c:
                sys.stdout.write("{:>02x} ".format(ord(char)))
                sys.stdout.flush()
        time.sleep(0.01)
        # readChar = port.read(1)
        # rcv = ""
        # while len(readChar) != 0:
            # rcv += readChar
            # readChar = port.read(1)
        # if len(rcv) != 0:
            # print "recu " + str(rcv)
            # # port.write("\r\nYou sent:" + repr(rcv))
    port.close()