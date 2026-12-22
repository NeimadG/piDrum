import RPi.GPIO as GPIO
import datetime

GPIO.setmode(GPIO.BCM)
GPIO.setup(16, GPIO.IN)

maxCapture = 10000
startDate = datetime.datetime.now()
rd = [[0, datetime.datetime.now()] for x in range(maxCapture)]
i = 0
while i < maxCapture:
    rd[i][0] = GPIO.input(16)
    rd[i][1] = datetime.datetime.now()
    i += 1
    
# GPIO.add_event_detect(16, GPIO.BOTH)
# while i < maxCapture:
    # if GPIO.event_detected(16):
        # rd[i][0] = GPIO.input(16)
        # rd[i][1] = datetime.datetime.now()    
        # i += 1
    
#print str(rd)
for c in rd:
    print str(c[0]) + "\t" + str((c[1] - startDate).total_seconds())

