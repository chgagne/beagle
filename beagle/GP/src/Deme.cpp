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
 *  \file   beagle/GP/src/Deme.cpp
 *  \brief  Source code of class GP::Deme.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.13 $
 *  $Date: 2003/03/20 16:40:57 $
 */

#include "beagle/GP/Deme.hpp"
#include "beagle/GP/Context.hpp"
#include "beagle/GP/Individual.hpp"
#include "beagle/GP/Tree.hpp"
#include "beagle/GP/KozaFitness.hpp"

using namespace Beagle;


/*!
 *  \brief Contruct a deme.
 *
 *  Use a default GP::Individual allocator to initialize the population.
 */
GP::Deme::Deme() :
  Beagle::Deme(new GP::Individual::Alloc(new GP::KozaFitness::Alloc, new GP::Tree::Alloc))
{ }


/*!
 *  \brief Contruct a deme.
 *  \param inIndividualAlloc Handle to the allocator of individuals.
 *  \param inN Size of deme.
 */
GP::Deme::Deme(GP::Individual::Alloc::Handle inIndividualAlloc, unsigned int inN) :
  Beagle::Deme(inIndividualAlloc,inN)
{ }


/*!
 *  \brief Contruct a deme.
 *  \param inIndividualAlloc Handle to the allocator of individuals.
 *  \param inN Size of deme.
 *  \param inGenStatsAlloc Generations stats allocator.
 */
GP::Deme::Deme(GP::Individual::Alloc::Handle inIndividualAlloc, unsigned int inN,
               GenerationStats::Alloc::Handle inGenStatsAlloc) :
  Beagle::Deme(inIndividualAlloc,inN,inGenStatsAlloc)
{ }


/*!
 *  \brief This method is not defined for GP::Deme. Use method readWithContext instead.
 *  \throw Beagle::InternalException As the method is not defined. Use readWithContext instead.
 */
void GP::Deme::read(InputStream& ioIS)
{
  std::string lMessage = "Method \"read\" of the class \"GP::Deme\" is not defined. ";
  lMessage += "Use the method \"readWithContext\" instead to read a GP Deme from a stream.";
  throw Beagle_InternalExceptionM(lMessage);
}


/*!
 *  \brief This method is not defined for GP::Deme. Use method readHallOfFameWithContext instead.
 *  \throw Beagle::InternalException As the method is not defined. Use readHallOfFameWithContext
 *         instead.
 */
void GP::Deme::readHallOfFame(InputStream& ioIS)
{
  std::string lMessage = "Method \"readHallOfFame\" of the class \"GP::Deme\" is not defined. ";
  lMessage += "Use the method \"readHallOfFameWithContext\" instead to read a GP Deme from a";
  lMessage += " stream.";
  throw Beagle_InternalExceptionM(lMessage);
}


/*!
 *  \brief This method is not defined for GP::Deme. Use method readPopulationWithContext instead.
 *  \throw Beagle::InternalException As the method is not defined. Use readPopulationWithContext
 *         instead.
 */
void GP::Deme::readPopulation(InputStream& ioIS)
{
  std::string lMessage = "Method \"readPopulation\" of the class \"GP::Deme\" is not defined. ";
  lMessage += "Use the method \"readPopulationWithContext\" instead to read a GP Deme from a";
  lMessage += " stream.";
  throw Beagle_InternalExceptionM(lMessage);
}


/*!
 *  \brief Read a GP deme from an input stream.
 *  \param ioIS Input stream to read the deme from.
 *  \param ioContext Context to use to read the deme.
 *  \throw Beagle::IOException If reading from the stream problems occured.
 */
void GP::Deme::readWithContext(InputStream& ioIS, GP::Context& ioContext)
{
  ioIS.extractStartTag("Deme");
  readStats(ioIS);
  readHallOfFameWithContext(ioIS, ioContext);
  readPopulationWithContext(ioIS, ioContext);
  ioIS.extractEndTag();
}


/*!
 *  \brief Read a GP deme hall-of-fame from an input stream.
 *  \param ioIS Input stream to read the deme from.
 *  \param ioContext Context to use to read the deme.
 *  \throw Beagle::IOException If reading from the stream problems occured.
 */
void GP::Deme::readHallOfFameWithContext(InputStream& ioIS, GP::Context& ioContext)
{
  ioIS.extractStartTag("HallOfFame");
  std::string lSizeHOFStr;
  bool lSizeHOFPresent = ioIS.extractAttribute("size", lSizeHOFStr);
  if(!lSizeHOFPresent) throw Beagle_IOExceptionM(ioIS,"Size of Hall-Of-Fame is not present!");
  unsigned int lSizeHOFUInt = str2uint(lSizeHOFStr);
  mHallOfFame->resize(lSizeHOFUInt);
  for(unsigned int j=0; j<mHallOfFame->size(); ++j) {
    GP::Individual::Handle lIndivHOF = castHandleT<GP::Individual>((*mHallOfFame)[j]);
    lIndivHOF->readWithContext(ioIS, ioContext);
  }
  ioIS.extractEndTag();
}


/*!
 *  \brief Read a GP deme population from an input stream.
 *  \param ioIS Input stream to read the deme from.
 *  \param ioContext Context to use to read the deme.
 *  \throw Beagle::IOException If reading from the stream problems occured.
 */
void GP::Deme::readPopulationWithContext(InputStream& ioIS, GP::Context& ioContext)
{
  ioIS.extractStartTag("Population");
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute("size", lSizeStr);
  if(!lSizePresent) throw Beagle_IOExceptionM(ioIS,"Size of population attribute is not present!");
  unsigned int lSizeUInt = str2uint(lSizeStr);
  resize(lSizeUInt);
  GP::Individual::Handle lOldIndividualHandle = ioContext.getIndividualHandle();
  unsigned int lOldIndividualIndex = ioContext.getIndividualIndex();
  for(unsigned int i=0; i<size(); ++i) {
    ioContext.setIndividualHandle((*this)[i]);
    ioContext.setIndividualIndex(i);
    (*this)[i]->readWithContext(ioIS, ioContext);
  }
  ioContext.setIndividualIndex(lOldIndividualIndex);
  ioContext.setIndividualHandle(lOldIndividualHandle);
  ioIS.extractEndTag();
}


