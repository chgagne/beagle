/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagné and Marc Parizeau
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
 *  \file    beagle/GP/src/PrimitiveSuperSet.cpp
 *  \brief   Implementation of the type GP::PrimitiveSuperSet.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.3 $
 *  $Date: 2002/06/12 21:09:17 $
 */

#include "beagle/GP/PrimitiveSuperSet.hpp"
#include "beagle/GP/PrimitiveSet.hpp"
#include "beagle/GP/System.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"

using namespace Beagle;


/*!
 *  \brief Initialize the super set of primitive.
 */
void GP::PrimitiveSuperSet::initialize(GP::System& ioSystem)
{
  for(unsigned int i=0; i<size(); i++) (*this)[i]->initialize(ioSystem);
}


/*!
 *  \brief Insert a nes set of primitives in the super set.
 *  \param inPrimitiveSet Inserted primitive set.
 */
void GP::PrimitiveSuperSet::insert(GP::PrimitiveSet::Handle inPrimitiveSet)
{
  push_back(inPrimitiveSet);
}

/*!
 *  \brief Read a primitive super set from a Beagle XML stream.
 *  \param ioIS Input stream to read the super set from.
 *  \throw Beagle::IOException If size atribute not present.
 */
void GP::PrimitiveSuperSet::read(InputStream& ioIS)
{
  ioIS.extractStartTag(std::string("PrimitiveSuperSet"));
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute(std::string("size"), lSizeStr);
  if(lSizePresent == false) throw IOException(ioIS, "Size attribute of primitive set not present!");
  resize(str2uint(lSizeStr));
  for(unsigned int i=0; i<size(); i++) (*this)[i]->read(ioIS);
  ioIS.extractEndTag();
}


/*!
 *  \brief Write a primitive super set into a Beagle XML stream.
 *  \param ioOS XMl stream to write the super set into.
 */
void GP::PrimitiveSuperSet::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag(std::string("PrimitiveSuperSet"));
  ioOS.insertAttribute(std::string("size"), uint2str(size()));
  for(unsigned int i=0; i<size(); i++) (*this)[i]->write(ioOS);
  ioOS.insertEndTag();
}
