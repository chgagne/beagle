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
 */

/*!
 *  \file   beagle/StreamerT.hpp
 *  \brief  Definition of class template UndefinedStreamerT and BasicStreamerT.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.10 $
 *  $Date: 2003/04/16 20:17:59 $
 */

#ifndef Beagle_StreamerT_hpp
#define Beagle_StreamerT_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/IOException.hpp"

namespace Beagle {


/*!
 *  \class UndefinedStreamerT beagle/StreamerT.hpp "beagle/StreamerT.hpp"
 *  \brief Functionnal class to stream an object into/from a Beagle XML stream.
 *  \param T Type streamed.
 *  \ingroup OOF
 *  \ingroup Adapt
 *  \ingroup Utils
 *  \warning The undefined streamer launch an IO exception when the object is inserted/extracted
 *    into/from a Beagle XML stream.
 */
template <class T>
class UndefinedStreamerT {

public:

  UndefinedStreamerT() { }

  /*!
   *  \brief Extract a T-type instance from a XML output stream.
   *  \param ioIS Input stream to extract the instance.
   *  \param outInstance Instance to extract.
   *  \throw Beagle::IOException The extraction operation is not defined!
   *  \warning "extract" throw an Beagle::IOException because the extraction operation is not
   *    defined for the actual type.
   */
  inline void extract(Beagle::InputStream& ioIS, T& outInstance)
  {
    throw Beagle_IOExceptionM(
      ioIS, "Extraction from a XML stream is not defined for the actual type!"
    );
  }

  /*!
   *  \brief Insert a T-type instance into a XML output stream.
   *  \param ioOS Output stream to insert the instance.
   *  \param inInstance Instance to insert.
   *  \throw Beagle::IOException The insertion operation is not defined!
   *  \warning "insert" throw an Beagle::IOException because the insertion operation is not defined
   *    for the actual type.
   */
  inline void insert(Beagle::OutputStream& ioOS, const T& inInstance)
  {
    throw Beagle_IOExceptionM(
      ioOS, "Insertion into a XML stream is not defined for the actual type!"
    );
  }

};


/*!
 *  \class BasicStreamerT beagle/StreamerT.hpp "beagle/StreamerT.hpp"
 *  \brief Functionnal class to stream an object into/from a Beagle XML stream.
 *  \param T Type streamed.
 *  \ingroup OOF
 *  \ingroup Adapt
 *  \ingroup Utils
 *  \par Note:
 *    The basic streamer uses the << and >> operators to insert/extract the instance.
 */
template <class T>
class BasicStreamerT {

public:

  BasicStreamerT() { }

  /*!
   *  \brief Extract a T-type instance from a XML output stream using >> operator.
   *  \param ioIS Input stream to extract the instance.
   *  \param outInstance Instance to extract.
   */
  inline void extract(Beagle::InputStream& ioIS, T& outInstance)
  {
    ioIS >> outInstance;
  }

  /*!
   *  \brief Insert a T-type instance into a XML output stream unsing << operator.
   *  \param ioOS Output stream to insert the instance.
   *  \param inInstance Instance to insert.
   */
  inline void insert(Beagle::OutputStream& ioOS, const T& inInstance)
  {
    ioOS << inInstance;
  }

};


}

#endif // Beagle_StreamerT_hpp


