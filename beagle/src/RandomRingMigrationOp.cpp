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
 *  \file    RandomRingMigrationOp.cpp
 *  \brief   Source code of class RandomRingMigrationOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 25, 2002
 *
 *  $Id: RandomRingMigrationOp.cpp,v 1.3 2002/02/27 22:24:53 cgagne Exp cgagne $
 */

#include "beagle/RandomRingMigrationOp.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a random ring migration operator,
 *  \param inName Name of the random ring migration operator,
 */
RandomRingMigrationOp::RandomRingMigrationOp(std::string inName) :
  MigrationOp(inName)
{ }


/*!
 *  \brief Migrate randomly choosen individuals of a deme, following a ring topology.
 *  \param ioDeme Deme to migrate the individuals.
 *  \param inNumberMigrants Number of migrants.
 */
void RandomRingMigrationOp::migrate(Deme& ioDeme,
                                    Context& ioContext,
                                    unsigned int inNumberMigrants)
{
  unsigned int lMaxIndex = Beagle_MinM(mMigrationBuffer.size(), inNumberMigrants);

  // For the buffer part that is already initialized.
  for(unsigned int i=0; i<lMaxIndex; i++) {
    std::swap(ioDeme[ioContext.getSystem().getRandomizer().rollInteger(0, ioDeme.size()-1)],
              mMigrationBuffer[i]);
  }

  // If the buffer size is not equal to the number of migrants.
  if(inNumberMigrants != mMigrationBuffer.size()) {
    mMigrationBuffer.resize(inNumberMigrants);
    // If the buffer size if less than the number of migrants, fill by cloning individuals.
    for(unsigned int j=lMaxIndex; j<inNumberMigrants; j++) {
      mMigrationBuffer[j] = object_cast<Individual*>(
        ioDeme.getTypeAlloc()->clone(
          *ioDeme[ioContext.getSystem().getRandomizer().rollInteger(0, ioDeme.size()-1)]
        )
      );
    }
  }
}

