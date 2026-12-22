
#ifndef __SNDDEFS_H_
#define __SNDDEFS_H_


#define RATE         44100
#define CHANNELS     2

//definitions permettant de parametrer le format envoye a ALSA
//nombre d'octets par echantillon
#define SAMPLE_DEPTH 4
//multiplicateur float -> format de sortie
#define SOUND_FLOAT_MULT(x) ((x) * 4294967296.0f)

//multiplicateur format rec -> float
#define SOUND_REC_TO_FLOAT(x) ((x) * 2.3283064365386962890625e-10f)

#define PERIOD_SIZE  32
#define BUFFER_SIZE  (CHANNELS * PERIOD_SIZE)
#define START_THRESHOLD PERIOD_SIZE
#define FRAME_SIZE   (CHANNELS * SAMPLE_DEPTH)
#define WRITE_CHUNK_SIZE ((long long)(PERIOD_SIZE))
#define WORK_BUFFER_FRAME_COUNT (BUFFER_SIZE)
#define WORK_BUFFER_SIZE (FRAME_SIZE * WORK_BUFFER_FRAME_COUNT)

#define HIHAT_SOUND_TRANSFER_FADE_DURATION 0.001f



//#define PLAY_LOOP
//#define DO_RECORD_PATTERNS

//ne pas envoyer les sons
//#define NO_SOUND

#define SOUND_CHUNK (PERIOD_SIZE)
#define SOUND_WRITE_SEGMENT_SIZE (PERIOD_SIZE)

//#define CAPTURE_SOUND

//#define USE_USB_MIDI_IF

//#define TIMESTAMP_SERIAL_BYTES
//active l'enregistrement des infos midi des que le nombre d'octets est atteint,
//ou qu'il y a eu plus de 5s entre 2 octets
//#define RECORD_MIDI_BYTES
#define RECORD_MIDI_BYTES_LEN (100*1024)

#ifndef USE_USB_MIDI_IF
# define USE_MIDI_UART
# define MIDI_SERIAL_DEVICE_NAME "/dev/ttyAMA0"
# define Q_UART_MIDI_NAME "/piDrumMidiSnd"
# define Q_MIDI_MAX_MSG 50
#endif

#endif
