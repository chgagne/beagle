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
 *  \file    Vivarium.cpp
 *  \brief   Source code of class Vivarium.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 04, 2002
 *
 *  $Id: Vivarium.cpp,v 1.3 2002/03/11 15:19:57 cgagne Exp cgagne $
 */

#include <algorithm>

#include "beagle/Vivarium.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"

using namespace Beagle;


/*!
 *  \brief Contruct a vivarium.
 *  \param inDemeAlloc Allocator of demes.
 *  \param inN Number of demes of the vivarium.
 */
Vivarium::Vivarium(Deme::Alloc::Handle inDemeAlloc, unsigned int inN) :
  Deme::UnifBag(inDemeAlloc,inN)
{ }


/*!
 *  \brief Contruct a vivarium.
 *  \param inDemeAlloc Allocator of demes.
 *  \param inN Number of demes of the vivarium.
 *  \param inModel Model to use to instanciate the demes.
 */
Vivarium::Vivarium(Deme::Alloc::Handle inDemeAlloc,
                   unsigned int inN, const Deme& inModel) :
  Deme::UnifBag(inDemeAlloc,inN,inModel)
{ }


/*!
 *  \brief Read a vivarium from an input stream
 *  \param ioIS XML input stream to read the vivarium from.
 *  \throw Beagle::IOException If the format is not respected.
 */
void Vivarium::read(InputStream& ioIS)
{
  ioIS.extractStartTag(std::string("Vivarium"));
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute(std::string("size"), lSizeStr);
  if(!lSizePresent) throw Beagle_IOExceptionM(ioIS,"Size of vivarium attribute is not present!");
  unsigned int lSizeUInt = str2uint(lSizeStr);
  resize(lSizeUInt);
  for(unsigned int i=0; i<size(); ++i) ioIS >> *(*this)[i];
  ioIS.extractEndTag();
}



/*!
 *  \brief Write the actual vivarium in a XML output stream.
 *  \param ioOS Output stream to write the vivarium into.
 *  \throw Beagle::IOException.
 */
void Vivarium::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag(std::string("Vivarium"));
  ioOS.insertAttribute(std::string("size"), uint2str(size()));
  for(unsigned int j=0; j<size(); ++j) ioOS << *(*this)[j];
  ioOS.insertEndTag();
}
