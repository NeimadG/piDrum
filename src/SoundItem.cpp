#include "SoundItem.h"

#ifndef BUILD_SIMU
#include <sndfile.h>
#endif

#include "sndDefs.h"
#include <math.h>
#include "utils.h"

#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

SoundItem::SoundItem():
  _powerSmplResolution(POWER_RESOLUTION_SAMPLE_COUNT)
{
  reset();
}

SoundItem::~SoundItem()
{

}

void SoundItem::reset()
{
  _buffer.reset();
  _sampleCount = 0;
}

bool SoundItem::load(const char* i_infile, EComplementaryProfile i_profile, uint32_t i_powerSmplResolution)
{
#ifndef BUILD_SIMU
  bool success = true;
  reset();

  SNDFILE *infile = NULL;
  SF_INFO sfinfo ;

  memset (&sfinfo, 0, sizeof (sfinfo)) ;

  struct stat statinfo;
  int statRes = lstat(i_infile, &statinfo);
  if(statRes == 0)
  {
    if(S_ISREG(statinfo.st_mode))
    {
      infile = sf_open (i_infile, SFM_READ, &sfinfo);
    }
    else if(S_ISLNK(statinfo.st_mode))
    {
#define BUFFER_LINK_SIZE 1024
      char bufferLink[BUFFER_LINK_SIZE];
      memset(bufferLink, 0, BUFFER_LINK_SIZE);

      int readRet = readlink(i_infile, bufferLink, BUFFER_LINK_SIZE);

      if(readRet != -1)
      {
        bufferLink[readRet] = '\0';
        infile = sf_open (bufferLink, SFM_READ, &sfinfo);
      }
      else
      {
        printf("fichier '%s' (lien) : impossible de recuperer la cible\n", i_infile);
      }
    }
    else
    {
      printf("fichier '%s' de type inconnu (%d)\n", i_infile, statinfo.st_mode);
    }
  }
  else
  {
    printf("Echec stat fichier '%s' (resultat stat = %d, errno=%d)\n", i_infile, statRes, errno);
  }

  if (infile == NULL)
  {
    printf ("Attention : impossible d'ouvrir '%s'\n", i_infile) ;
    sf_close (infile) ;
    success = false;
  }
  else
  {
//    printf("frames %lld\nchannels : %d\nrate : %d\nformat : %d\nsections : %d\nseekable : %d\n",
//        sfinfo.frames,
//        sfinfo.channels,
//        sfinfo.samplerate,
//        sfinfo.format,
//        sfinfo.sections,
//        sfinfo.seekable
//    );

    if((sfinfo.format & 0xFFFF0000) != SF_FORMAT_WAV)
    {
      printf("Format non supporte %d\n", sfinfo.format);
      success = false;
    }

    if((sfinfo.format & 0x0000FFFF) > 5)
    {
      printf("Format non supporte %d\n", sfinfo.format);
      success = false;
    }

    //on lit tout dans des floats
    unsigned int nItems = sfinfo.channels * sfinfo.frames;
    float* fBuf         = new float[nItems];
    sf_readf_float(infile, fBuf, sfinfo.frames);

    if(sfinfo.channels == 2)
    {
      _buffer.buffer    = fBuf;
      _buffer.nElems    = nItems;
      _buffer.nMaxElems = nItems;
    }
    else if(sfinfo.channels == 1)
    {
      float* f2Buf = new float[nItems * 2];

      for(unsigned int i = 0 ; i < nItems ; i++)
      {
        f2Buf[2*i    ] = fBuf[i];
        f2Buf[2*i + 1] = fBuf[i];
      }
      _buffer.buffer    = f2Buf;
      _buffer.nElems    = nItems * 2;
      _buffer.nMaxElems = _buffer.nElems;


      delete[] fBuf;
    }
    else
    {
      printf("Nombre de canaux non supporte : %d\n", sfinfo.channels );
      delete[] fBuf;
      success = false;
    }

    _sampleCount = sfinfo.frames * 2; //stereo

    //s'il faut calculer l'evolution du volume
    if(i_profile == E_CP_DEC_POWER)
    {
      unsigned int nSamples = _buffer.nElems / 2; // /2 car on est en stereo ici

      //nombre de mesures de puissance
      uint32_t nPowerSample = nSamples / i_powerSmplResolution;
      if(nPowerSample * i_powerSmplResolution != nSamples)
      {
        nPowerSample++;
      }

      _powerBuffer.reset(nPowerSample);
      _powerBuffer.nElems = _powerBuffer.nMaxElems;

      uint32_t pos          = 0;
      uint32_t volSampleIdx = 0;
      while(pos < nSamples)
      {
        uint32_t nextSample = pos + i_powerSmplResolution;
        if(nextSample >= nSamples)
        {
          nextSample = nSamples - 1;
        }

        double value = 0;
        //on calcule la puissance sur un seul canal uniquement
        for(uint32_t i = pos ; i < nextSample ; i++)
        {
          value += _buffer[2*i] * _buffer[2*i];
        }
        _powerBuffer[volSampleIdx] = sqrt(value / double(nextSample - pos));
        volSampleIdx += 1;

        pos  = nextSample + 1;
      }

      //on applique la condition "decroisant uniquement"
      float prevPower = 0.0f;
      for(uint32_t i = nPowerSample-1 ; i != 0 ; i--)
      {
        if(_powerBuffer[i] < prevPower)
        {
          _powerBuffer[i] = prevPower;
        }
        prevPower = _powerBuffer[i];
      }
      //dernier echantillon
      if(_powerBuffer[0] < prevPower)
      {
        _powerBuffer[0] = prevPower;
      }


      LOGSTR("CALCUL PUISSANCE:\n");
      LOG   ("                 nb trames : %d\n", nSamples);
      LOG   ("                 taille buffer puissance %d\n", _powerBuffer.nElems);
      LOG   ("                 resolution %d\n", i_powerSmplResolution);

//      //imprimer la puissance
//      printf("fichier %s\n", i_infile);
//      for(uint32_t i = 0 ; i < _powerBuffer.nElems ; i++)
//      {
//        printf("%f\n", _powerBuffer[i]);
//      }
    }
  }

  return success;
  # else
	  printf("Implementer le chargement de fichier %s\n", i_infile);
  return true;
  #endif
}
