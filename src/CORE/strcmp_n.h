#ifndef STRCMP_N_
#define STRCMP_N_

#include <string>

int strcmp_n(const char* par_str1, const char* par_str2);

struct compare_strcmp_n
{
    bool operator()(const std::string& a, const std::string& b) const
    {
      return strcmp_n(a.c_str(), b.c_str()) < 0;
    }
};

#endif
