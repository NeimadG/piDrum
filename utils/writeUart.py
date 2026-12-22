import serial
import time

for rate in range(15000, 60000, 100):
    port = serial.Serial("/dev/ttyAMA0", baudrate=rate , timeout=0)

    # while True:
        # port.write("\r\nSay something:")
        # rcv = port.read(10)
        # port.write("\r\nYou sent:" + repr(rcv))
        
    print "Debit " + str(rate)
    cnt = 0
    while cnt < 50:
        port.write("\x90\x12\x7D")
        time.sleep(0.01)
        cnt += 1
        # readChar = port.read(1)
        # rcv = ""
        # while len(readChar) != 0:
            # rcv += readChar
            # readChar = port.read(1)
        # if len(rcv) != 0:
            # print "recu " + str(rcv)
            # # port.write("\r\nYou sent:" + repr(rcv))