/*
 *  Open Beagle v0.16.1
 *  Copyright (C) 2001 by Christian Gagné and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 */

/*!
 *  \file    TargetedException.hpp
 *  \brief   Definition of class TargetedException.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    September 26, 2001
 *
 *  $Id: TargetedException.hpp,v 1.7 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_TargetedException_hpp
#define Beagle_TargetedException_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Exception.hpp"


namespace Beagle {

template <class T, class BaseType> class AbstractAllocT;
template <class T, class BaseType> class PointerT;
template <class T, class BaseType> class BagT;
template <class T, class BaseType> class AbstractUnifBagT;

/*!
 *  \brief Targeted Beagle exception that indicate a precise line number in a source file.
 */
class TargetedException : public Exception {

public:

  // Nested standard Beagle Object types
  //! TargetedException allocator type.
  typedef AbstractAllocT<TargetedException,Exception::Alloc>
          Alloc;
  //! TargetedException handle type.
  typedef PointerT<TargetedException,Exception::Handle>
          Handle;
  //! TargetedException mixed bag type.
  typedef BagT<TargetedException,Exception::MixedBag>
          MixedBag;
  //! TargetedException uniform bag type.
  typedef AbstractUnifBagT<TargetedException,Exception::UnifBag>
          UnifBag;

  explicit TargetedException(std::string  inMessage=std::string(""),
                             std::string  inFileName=std::string(""),
                             unsigned int inLineNumber=0);
  virtual ~TargetedException() throw() { }  //!< \brief Destructor.

  /*!
   *  \brief  Getting the actual name of a Beagle exception.
   *  \return Exception name.
   */
  virtual const char* getExceptionName() const throw() =0;

  virtual void explain(std::ostream& ioES=std::cerr) throw();

  /*!
   *  \brief  Getting the file name where the exception is detected (throwed).
   *  \return File name where the exception is detected (throwed).
   */
  inline const std::string& getFileName() const throw()
  {
    return mFileName;
  }

  /*!
   *  \brief  Getting the line number in the file where the exception is detected (throwed).
   *  \return Line number in the file where the exception is detected (throwed).
   */
  inline unsigned int getLineNumber() const throw()
  {
    return mLineNumber;
  }

  /*!
   *  \brief Set the file name where the exception is detected (throwed).
   *  \param inFileName File name where the exception is detected.
   */
  inline void setFileName(const std::string& inFileName)
  {
    mFileName = inFileName;
  }

  /*!
   *  \brief Set the line number in the file where the exception is detected (throwed).
   *  \param inLineNumber Line number in the file where the exception is detected.
   */
  inline void setLineNumber(unsigned int inLineNumber)
  {
    mLineNumber = inLineNumber;
  }

private:
  std::string  mFileName;    //!< Name of the file where the error is targeted.
  unsigned int mLineNumber;  //!< Line number in the file where the error is targeted.

};

}


#endif // Beagle_ObjectException_hpp


