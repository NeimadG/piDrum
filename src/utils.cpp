
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef BUILD_SIMU
#include <alsa/asoundlib.h>
#include <sndfile.h>
#include <pigpio.h>
#endif
#include <algorithm>
#include "utils.h"
#include "defs.h"
#include "sndDefs.h"
#include <ostream>
#include <sstream>
#include <dirent.h>
#include <iomanip>      // std::setfill, std::setw

#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

void errChk(int e, int step)
{
  if(e < 0)
  {
    printf("playback step %d : erreur %d\n", step, e);
#ifndef BUILD_SIMU
    fprintf (stderr, "error on step %d : %d (%s)\n", step, e, snd_strerror (e));
#endif
    exit(1);
  }
}

#ifndef BUILD_SIMU
extern snd_pcm_format_t pcm_format;
extern snd_pcm_t* playback_handle;
void openPlayBack(snd_pcm_t** io_pPlayback_handle);

void case1()
{
  SNDFILE *infile;
  SF_INFO sfinfo ;

  memset (&sfinfo, 0, sizeof (sfinfo)) ;
  if ((infile = sf_open ("snds/tone2.wav", SFM_READ, &sfinfo)) == NULL)
  { printf ("Error : Not able to open input file '%s'\n", "snds/tone.wav") ;
  sf_close (infile) ;
  exit (1) ;
  } ;

  printf("frames %lld\nchannels : %d\nrate : %d\nformat : %d\nsections : %d\nseekable : %d\n",
      sfinfo.frames,
      sfinfo.channels,
      sfinfo.samplerate,
      sfinfo.format,
      sfinfo.sections,
      sfinfo.seekable
  );


  //on ne veut que du wave s16 (LE)
  if(sfinfo.format != 0x10002)
  {
    printf("on ne veut que du wave s16 (LE)\nRecu : %X\n", sfinfo.format);
    exit(1);
  }

  //lecture des donnees
  unsigned int nItems = sfinfo.frames * sfinfo.channels;
  short *sndData = (short*)malloc(sizeof(short) * nItems);

  printf("Read : %lld\n", sf_readf_short(infile, sndData, sfinfo.frames)) ;

  sf_close (infile) ;



  pcm_format = SND_PCM_FORMAT_S16_LE;
  openPlayBack(&playback_handle);

  printf("Playback ouvert\n");

  for(int i = 0; i < 1 ; i++)
  {
    printf("%d\n", i);
    sleep(1);
  }

  printf("GO!\n");
  long frameIndex = 0;
  while(frameIndex < sfinfo.frames)
  {
    long res = snd_pcm_writei(playback_handle, &sndData[frameIndex * sfinfo.channels], std::min(WRITE_CHUNK_SIZE, sfinfo.frames - frameIndex));
    if(res < 0)
    {
      //ca peut (et ca va) arriver ...
      if(-res == EAGAIN)
      {
        //rien a faire, passer son chemin
      }
      //underrun
      else if(-res == EPIPE)
      {
        int errcode = snd_pcm_recover(playback_handle, res,1);
        if(errcode < 0)
        {
          printf("erreur fatale %d : %s\n", errcode, snd_strerror (errcode));
          break;
        }
      }
      else
      {
        printf ("erreur %ld : %s (EAGAIN=%d, EBADFD=%d, EPIPE=%d, ESTRPIPE=%d)\n", res, snd_strerror (res), EAGAIN, EBADFD, EPIPE, ESTRPIPE);
        break;
      }
    }
    else
    {
      frameIndex += res;
    }
    //printf("Ecriture de %lld\n", std::min(16LL, sfinfo.frames - frameIndex));
    //printf("index %d %d %d %d\n", frameIndex, EBADFD, EPIPE, ESTRPIPE);
  }
  printf("fin : %ld\n", frameIndex);
  if(frameIndex == sfinfo.frames)
  {
    printf("On est arrive ou bout!\n");
  }
  else
  {
    printf("!!! On n'a pas tout lu :( \n");
  }

  snd_pcm_drop(playback_handle);
  printf("dropped\n");
  snd_pcm_close (playback_handle);
  printf("closed\n");
  //snd_pcm_hw_params_free (_hw_params);
  printf("//freed\n");

  free(sndData);
}


#endif


/* Subtract the ‘struct timeval’ values X and Y,
   storing the result in RESULT.
   Return 1 if the difference is negative, otherwise 0. */

int timeval_subtract (struct timeval& result, const struct timeval& x, const struct timeval& y)
{
  /* Perform the carry for the later subtraction by updating y. */
  struct timeval ly;
  memcpy(&ly, &y, sizeof(struct timeval));
  if (x.tv_usec < ly.tv_usec) {
    int nsec = (ly.tv_usec - x.tv_usec) / 1000000 + 1;
    ly.tv_usec -= 1000000 * nsec;
    ly.tv_sec += nsec;
  }
  if (x.tv_usec - ly.tv_usec > 1000000) {
    int nsec = (x.tv_usec - ly.tv_usec) / 1000000;
    ly.tv_usec += 1000000 * nsec;
    ly.tv_sec -= nsec;
  }

  /* Compute the time remaining to wait.
     tv_usec is certainly positive. */
  result.tv_sec  = x.tv_sec - ly.tv_sec;
  result.tv_usec = x.tv_usec - ly.tv_usec;

  /* Return 1 if result is negative. */
  return x.tv_sec < ly.tv_sec;
}

struct timeval operator-(const struct timeval& x, const struct timeval& y)
{
    struct timeval result;
    timeval_subtract (result, x, y);
    return result;
}

struct timeval operator+(const struct timeval& x, const struct timeval& y)
{
    struct timeval result;
    result.tv_sec  = x.tv_sec  + y.tv_sec;
    result.tv_usec = x.tv_usec + y.tv_usec;
    while(result.tv_usec >= 1000000)
    {
      result.tv_usec -= 1000000;
      ++result.tv_sec;
    }
    return result;
}

struct timeval& operator+=(struct timeval& x, const struct timeval& y)
{
    x.tv_sec  += y.tv_sec;
    x.tv_usec += y.tv_usec;
    while(x.tv_usec >= 1000000)
    {
      x.tv_usec -= 1000000;
      ++x.tv_sec;
    }
    return x;
}

bool operator>(const struct timeval& a, const struct timeval& b)
{
  return (a.tv_sec > b.tv_sec) || ((a.tv_sec == b.tv_sec) && (a.tv_usec > b.tv_usec));
}

bool operator==(const struct timeval& a, const struct timeval& b)
{
  return (a.tv_sec == b.tv_sec) && (a.tv_usec == b.tv_usec);
}

bool operator>=(const struct timeval& a, const struct timeval& b)
{
  return (a > b) || (a == b);
}

bool operator<=(const struct timeval& a, const struct timeval& b)
{
  return !(a > b);
}

bool operator!(struct timeval& i_tv)
{
  return !TV_NOT_NULL(i_tv);
}


std::ostream& operator<<(std::ostream& stream, const struct timeval& tv)
{
  stream << std::dec << std::setfill(' ') << tv.tv_sec << std::setw(6) << std::setfill('0') << tv.tv_usec << std::dec << std::setw(0) << std::setfill(' ');
  return stream;
}


std::string limitPathSize(std::string& i_string, uint32_t i_maxLength)
{
  if(i_string.length() <= i_maxLength)
  {
    return i_string;
  }
  else
  {
    std::string::size_type pos = i_string.rfind("/");
    if(pos == std::string::npos)
    {
      return limitStringSize(i_string, i_maxLength);
    }
    else
    {
      std::string res = i_string.substr(pos + 1);
      if(res.length() == i_maxLength)
      {
        return res;
      }
      else if(res.length() > i_maxLength)
      {
        return limitStringSize(res, i_maxLength);
      }
      else
      {
        int32_t spaceLeft = i_maxLength - res.length();

        if(spaceLeft >= 6)
        {
          std::string front = i_string.substr(0, pos + 1);
          return limitStringSize(front, spaceLeft) + res;
        }
        else
        {
          return res;
        }
      }
    }
  }
}


std::string limitStringSize(std::string& i_string, uint32_t i_maxLength)
{
  if(i_string.length() <= i_maxLength)
  {
    return i_string;
  }
  else
  {
    if(i_maxLength <= 5)
    {
      return i_string.substr(0, i_maxLength);
    }
    else
    {
      uint32_t p1len = (i_maxLength / 2);
      uint32_t p2len = i_maxLength - p1len;
      p1len -= 2;
      p2len -= 1;
      uint32_t p2Start = (int32_t)i_string.length() - p2len;

      std::ostringstream ostr;
      ostr << i_string.substr(0, p1len) << "..." << i_string.substr(p2Start);
      return ostr.str();
    }
  }
}

void buildDirContent(std::string i_path, StringSet& o_dirs, StringSet& o_files)
{
  DIR *dp;
  struct dirent *dirp;
#define BUFFER_LINK_SIZE 1024
  char bufferLink[BUFFER_LINK_SIZE];
  memset(bufferLink, 0, BUFFER_LINK_SIZE);

  if((dp  = opendir(i_path.c_str())) != NULL)
  {
    while ((dirp = readdir(dp)) != NULL)
    {
      if(dirp->d_type == DT_DIR)
      {
        o_dirs.insert(std::string(dirp->d_name));
      }
      else if(dirp->d_type == DT_REG)
      {
        o_files.insert(std::string(dirp->d_name));
      }
      else if(dirp->d_type == DT_LNK)
      {
        std::string fullname = i_path;
        fullname += "/";
        fullname += dirp->d_name;

        int readRet = readlink(fullname.c_str(), bufferLink, BUFFER_LINK_SIZE);

        if(readRet != -1)
        {
          bufferLink[readRet] = '\0';

          //verifier que le fichier pointer est bien un fichier regulier
          struct stat statinfo;
          if((stat(bufferLink, &statinfo) == 0) && (S_ISREG(statinfo.st_mode)))
          {
            o_files.insert(std::string(dirp->d_name));
          }
        }
        else
        {
          printf("Erreur de la lecture du lien %s (%d, %d)\n", dirp->d_name, readRet, errno);
        }

      }
      else
      {
        printf("Type inconnu %d\n", dirp->d_type);
      }
    }
  }
  else
  {
    printf("Echec ouverture du repertoire\n");
  }
  closedir(dp);
}

const int gpioNum = 6;
int msgInState = 0;
struct timeval gpioToggleDate;

void initGpio()
{
#ifndef BUILD_SIMU
  printf("Init lib GPIO v. %d\n", gpioInitialise());

  printf("GPIO%d Input  : %d\n", gpioNum, gpioSetMode(gpioNum, PI_INPUT));
  printf("GPIO%d pullup : %d\n", gpioNum, gpioSetPullUpDown(gpioNum, PI_PUD_UP));

  printf("Initial GPIO %d : %d\n", gpioNum, gpioRead(gpioNum));

  msgInState = gpioRead(gpioNum);
  
#endif
}

#ifdef CAPTURE_SOUND
#define CAPTURE_BUFFER_SIZE (2*44100*4*30)
char captureBuffer[CAPTURE_BUFFER_SIZE];
size_t capturePos = 0;
bool captureWritten = false;

void manageCapture(char* i_buffer, size_t i_size)
{
  if(capturePos + i_size < CAPTURE_BUFFER_SIZE)
  {
    memcpy(&captureBuffer[capturePos], i_buffer, i_size);
    capturePos += i_size;
  }
  else if(captureWritten == false)
  {
    FILE* f;
    if((f = fopen("capture.bin", "wb")))
    {
      fwrite(captureBuffer, capturePos, 1, f);
      fclose(f);
    }
    printf("===============================================================\n");
    printf("<<<<<<<<<<< Capture du son ecrite. Fin du programme. >>>>>>>>>>\n");
    printf("===============================================================\n");
    captureWritten = true;
    //temp

    exit(0);
  }
}

#endif

