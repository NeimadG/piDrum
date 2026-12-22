#include "Config.h"


EItemType itemTypeStringToType(std::string i_typeString)
{
  EItemType type = IT_UNKNOWN;

  if(i_typeString == "normal")
  {
    type = IT_NORMAL;
  }
  else if(i_typeString == "hihat")
  {
    type = IT_HIHAT;
  }
  else if(i_typeString == "cymbal")
  {
    type = IT_CYMBAL;
  }
  return type;
}
