
#ifndef __UTILS_H_
#define __UTILS_H_

#include <sys/time.h>
#include <string>
#include <stdint.h>
#include <set>
#include "strcmp_n.h"
#include <iostream>

typedef std::set<std::string, compare_strcmp_n> StringSet;

#define TV_INC_US(x, y) {\
    x.tv_usec += y; \
    while(x.tv_usec >= 1000000) \
    { \
      x.tv_sec ++; \
      x.tv_usec -= 1000000; \
    }}

#define TV_SET_MS(tv, ms) { \
  tv.tv_sec  = ms / 1000; \
  tv.tv_usec = (ms % 1000) * 1000; \
  }
#define TV_SET_US(tv, us) { \
  tv.tv_sec  = us / 1000000; \
  tv.tv_usec = us % 1000000; \
  }


#define TV_NOT_NULL(x) ((x.tv_sec != 0) || (x.tv_usec != 0))
int timeval_subtract (struct timeval& result, const struct timeval& x, const struct timeval& y);
struct timeval operator-(const struct timeval& x, const struct timeval& y);
struct timeval operator+(const struct timeval& x, const struct timeval& y);
struct timeval& operator+=(struct timeval& x, const struct timeval& y);
bool operator>(const struct timeval& a, const struct timeval& b);
bool operator==(const struct timeval& a, const struct timeval& b);
bool operator>=(const struct timeval& a, const struct timeval& b);
bool operator<=(const struct timeval& a, const struct timeval& b);
std::ostream& operator<<(std::ostream& stream, const struct timeval& tv);
bool operator!(struct timeval& i_tv);

void errChk(int e, int step);
void initGpio();

std::string limitStringSize(std::string& i_string, uint32_t i_maxLength);
std::string limitPathSize(std::string& i_string, uint32_t i_maxLength);
void buildDirContent(std::string i_path, StringSet& o_dirs, StringSet& o_files);

extern struct timeval startAppDate;
#define LOG(...) \
    {\
      struct timeval now, curTime; \
      gettimeofday(&now, NULL); \
      timeval_subtract (curTime, now, startAppDate); \
      printf("% 4ld.%06ld ", curTime.tv_sec, curTime.tv_usec); \
      printf(__VA_ARGS__); \
      fflush(stdout); \
    }
#define LOGSTR(fmt) \
    {\
      struct timeval now, curTime; \
      gettimeofday(&now, NULL); \
      timeval_subtract (curTime, now, startAppDate); \
      printf("% 4ld.%06ld " fmt, curTime.tv_sec, curTime.tv_usec); \
      fflush(stdout); \
    }


#ifdef CAPTURE_SOUND
void manageCapture(char* i_buffer, size_t i_size);
#endif

#endif
