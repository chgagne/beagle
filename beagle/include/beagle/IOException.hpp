/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2003 by Christian Gagne and Marc Parizeau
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
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1V 4J7
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   beagle/IOException.hpp
 *  \brief  Definition of class IOException.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.1.1.1 $
 *  $Date: 2003/09/30 19:43:47 $
 */

#ifndef Beagle_IOException_hpp
#define Beagle_IOException_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/TargetedException.hpp"
#include "beagle/Tokenizer.hpp"
#include "beagle/XMLParser.hpp"
#include "beagle/XMLStreamer.hpp"
#include "beagle/IOException.hpp"


/*!
 *  \def   Beagle_IOExceptionMessageM
 *  \brief Construct a Beagle::IOException using the message given.
 *  \param MESS Exception message.
 *  \ingroup Except
 */
#define Beagle_IOExceptionMessageM(MESS) \
  Beagle::IOException((MESS),__FILE__,__LINE__)
  

/*!
 *  \def   Beagle_IOExceptionNodeM
 *  \brief Construct a Beagle::IOException using the message given.
 *  \param XMLNODE XML node for which the exception occured.
 *  \param MESS Exception message.
 *  \ingroup Except
 */
#define Beagle_IOExceptionNodeM(XMLNODE,MESS) \
  Beagle::IOException((XMLNODE),(MESS),__FILE__,__LINE__)


/*!
 *  \def   Beagle_IOExceptionTokenizerM
 *  \brief Construct a Beagle::IOException using the message given.
 *  \param XMLNODE XML node for which the exception occured.
 *  \param TOKENIZER Beagle tokenizer for which the exception occured.
 *  \param MESS Exception message.
 *  \ingroup Except
 */
#define Beagle_IOExceptionTokenizerM(XMLNODE,TOKENIZER,MESS) \
  Beagle::IOException((XMLNODE),(TOKENIZER),(MESS),__FILE__,__LINE__)


namespace Beagle {

// Forward declarations
class Tokenizer;
template <class T, class BaseType> class AllocatorT;
template <class T, class BaseType> class PointerT;
template <class T, class BaseType> class ContainerT;


/*!
 *  \class IOException beagle/IOException.hpp "beagle/IOException.hpp"
 *  \brief Beagle exception indicating that a parameter, or such, is invalid.
 *  \ingroup OOF
 *  \ingroup Except
 *  \ingroup IO
 */
class IOException : public TargetedException {

public:

  //! IOException allocator type.
  typedef AllocatorT<IOException,TargetedException::Alloc>
          Alloc;
  //! IOException handle type.
  typedef PointerT<IOException,TargetedException::Handle>
          Handle;
  //! IOException bag type.
  typedef ContainerT<IOException,TargetedException::Bag>
          Bag;

  explicit IOException(std::string  inMessage="",
                       std::string  inFileName="",
                       unsigned int inLineNumber=0);
  explicit IOException(const XMLNode& inXMLNode,
                       std::string  inMessage="",
                       std::string  inFileName="",
                       unsigned int inLineNumber=0);
  explicit IOException(const XMLNode& inXMLNode,
                       const Tokenizer& inTokenizer,
                       std::string  inMessage="",
                       std::string  inFileName="",
                       unsigned int inLineNumber=0);
  virtual ~IOException() throw() { }

  virtual const char* getExceptionName() const throw();

};

}

#endif // Beagle_IOException_hpp

