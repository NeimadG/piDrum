
SRC_DIR=src

FWKDIR=framework/src
INCLUDES=-I$(FWKDIR)

INCLUDES+=-I./src/UNO -I./src/sndfilter -I./src/UNO/ITEMS -I./src/CORE -I./lib/STK/stk/include


EXECUTABLE=piDrum
CFLAGS_BASE=-W -Wall -Wextra -Werror -ansi
#CFLAGS_BASE += -DTOGGLE_PIN_ON_NOTE_ON


CFLAGS_DEBUG=-O0 -g3
CFLAGS_RELEASE=-O2
CC=g++
CC_C=gcc
AR=ar
LIBDIR=-L ../framework/lib/Release -L./lib/STK/stk/src
LDFLAGS_BASE=-lpthread  -lm -lrt
LDFLAGS_RPI=-lasound -lsndfile -lrtmidi -lpigpio -lstk
#LDFLAGS_BASE += -lwiringPi