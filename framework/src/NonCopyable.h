
#ifndef __NonCopyable_h
#define __NonCopyable_h

namespace FWK
{
  //////////////////////////////////////////////////////////////////////////
  /**
   * @class NonCopyable
   * @brief Classe permettant de desactiver les constructeurs de recopie
   *
   */
  //////////////////////////////////////////////////////////////////////////
  class NonCopyable
  {
    protected:
      NonCopyable()
      {
      }
      ~NonCopyable()
      {
      } /// Protected non-virtual destructor
    private:
      NonCopyable(const NonCopyable &);
      NonCopyable & operator =(const NonCopyable &);
  };
}

#endif //__NonCopyable_h
