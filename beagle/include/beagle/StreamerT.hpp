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
 *  \file    StreamerT.hpp
 *  \brief   Definition of class template UndefinedStreamerT and BasicStreamerT.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    January 10, 2001
 *
 *  $Id: StreamerT.hpp,v 1.3 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_StreamerT_hpp
#define Beagle_StreamerT_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/IOException.hpp"

namespace Beagle {


/*!
 *  The undefined streamer launch an IO exception when the object is inserted/extracted
 *  into/from a Beagle XML stream.
 *
 *  \brief Functionnal class to stream an object into/from a Beagle XML stream.
 *  \param T Type streamed.
 */
template <class T>
class UndefinedStreamerT {

public:

  /*!
   *  \brief Constructor (do nothing).
   */
  UndefinedStreamerT() { }

  /*!
   *  "extract" throw an Beagle::IOException because the extraction operation is not defined
   *  for the actual type.
   *  \brief Extract a T-type instance from a XML output stream.
   *  \param ioIS Input stream to extract the instance.
   *  \param outInstance Instance to extract.
   *  \throw Beagle::IOException The extraction operation is not defined!
   */
  inline void extract(Beagle::InputStream& ioIS, T& outInstance)
  {
    throw Beagle_IOExceptionM(
      ioIS, "Extraction from a XML stream is not defined for the actual type!"
    );
  }

  /*!
   *  "insert" throw an Beagle::IOException because the insertion operation is not defined
   *  for the actual type.
   *  \brief Insert a T-type instance into a XML output stream.
   *  \param ioOS Output stream to insert the instance.
   *  \param inInstance Instance to insert.
   *  \throw Beagle::IOException The insertion operation is not defined!
   */
  inline void insert(Beagle::OutputStream& ioOS, const T& inInstance)
  {
    throw Beagle_IOExceptionM(
      ioOS, "Insertion into a XML stream is not defined for the actual type!"
    );
  }

};


/*!
 *  The basic streamer uses the << and >> operators to insert/extract the instance.
 *
 *  \brief Functionnal class to stream an object into/from a Beagle XML stream.
 *  \param T Type streamed.
 */
template <class T>
class BasicStreamerT {

public:

  /*!
   *  \brief Constructor (do nothing).
   */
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


