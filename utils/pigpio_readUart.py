import pigpio
import time

pi1 = pigpio.pi()

h1 = pi1.serial_open("/dev/ttyAMA0", 38400)


startTime = time.time()
while time.time() - startTime < 1:
    c = ''
    try:
        c = pi1.serial_read_byte(h1)
    except:
        pass
    else:
        print "{:>0x}".format(c),
    time.sleep(0.01)
    
pi1.serial_close(h1)
