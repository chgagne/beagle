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
 *  \file   beagle/GP/src/Vivarium.cpp
 *  \brief  Source code of class GP::Vivarium.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.11 $
 *  $Date: 2003/03/19 21:21:50 $
 */

#include "beagle/GP/Vivarium.hpp"
#include "beagle/GP/Tree.hpp"
#include "beagle/GP/Individual.hpp"
#include "beagle/GP/KozaFitness.hpp"
#include "beagle/GP/Deme.hpp"
#include "beagle/GP/Context.hpp"

using namespace Beagle;


/*!
 *  \brief Contruct a vivarium instanciated for standard GP.
 */
GP::Vivarium::Vivarium() :
  Beagle::Vivarium(new GP::Deme::Alloc(new GP::Individual::Alloc(new GP::KozaFitness::Alloc,
                                                                 new GP::Tree::Alloc)), 0)
{ }


/*!
 *  \brief Contruct a vivarium.
 *  \param inDemeAlloc Allocator of demes.
 *  \param inN Number of demes of the vivarium.
 */
GP::Vivarium::Vivarium(Deme::Alloc::Handle inDemeAlloc, unsigned int inN) :
  Beagle::Vivarium(inDemeAlloc, inN)
{ }


/*!
 *  \brief This method is not defined for GP::Vivarium. Use method readWithContext instead.
 *  \throw Beagle::InternalException As the method is not defined. Use readWithContext instead.
 */
void GP::Vivarium::read(InputStream& ioIS)
{
  std::string lMessage = "Method \"read\" of the class \"GP::Vivarium\" is not defined. ";
  lMessage += "Use the method \"readWithContext\" instead to read a GP Vivarium from a stream.";
  throw Beagle_InternalExceptionM(lMessage);
}


/*!
 *  \brief Read a vivarium from an input stream
 *  \param ioIS XML input stream to read the vivarium from.
 *  \param ioContext Context to use to read the vivarium.
 *  \throw Beagle::IOException If the format is not respected.
 */
void GP::Vivarium::readWithContext(InputStream& ioIS, GP::Context& ioContext)
{
  ioIS.extractStartTag("Vivarium");
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute("size", lSizeStr);
  if(!lSizePresent) throw Beagle_IOExceptionM(ioIS,"Size of vivarium attribute is not present!");
  unsigned int lSizeUInt = str2uint(lSizeStr);
  resize(lSizeUInt);
  GP::Vivarium::Handle lOldVivariumHandle = ioContext.getVivariumHandle();
  GP::Deme::Handle lOldDemeHandle = ioContext.getDemeHandle();
  unsigned int lOldDemeIndex = ioContext.getDemeIndex();
  ioContext.setVivariumHandle(GP::Vivarium::Handle(this));
  for(unsigned int i=0; i<size(); ++i) {
    ioContext.setDemeHandle((*this)[i]);
    ioContext.setDemeIndex(i);
    (*this)[i]->readWithContext(ioIS, ioContext);
  }
  ioContext.setDemeIndex(lOldDemeIndex);
  ioContext.setDemeHandle(lOldDemeHandle);
  ioContext.setVivariumHandle(lOldVivariumHandle);
  ioIS.extractEndTag();
}


