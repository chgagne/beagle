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
 *  \file    InitializationOp.cpp
 *  \brief   Source code of class InitializationOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 26, 2002
 *
 *  $Id: InitializationOp.cpp,v 1.4 2002/03/20 21:00:01 cgagne Exp cgagne $
 */

#include "beagle/InitializationOp.hpp"
#include "beagle/Deme.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a plain new initialization operator.
 *  \param inName Name of the initialization operator.
 */
InitializationOp::InitializationOp(std::string inName) :
  Operator(inName),
  mPopSize(new IntegerVector(1,100))
{ }


/*!
 *  \brief Initialize the initialization operator.
 *  \param ioSystem Reference to the system to use for the initialization.
 */
void InitializationOp::initialize(System& ioSystem)
{
  Register::Description lDescription(
    std::string("Size of the population"),
    std::string("IntegerVector"),
    std::string("100"),
    std::string("Size of the population (number of individuals in each deme). ")+
    std::string("Format is S1/S2/.../Sn, where Si is the size of the ith deme.")
  );
  ioSystem.getRegister().addEntry(std::string("pop.size"), mPopSize, lDescription);
}


/*!
 *  \brief Apply the initialization operation on the deme.
 *  \param ioDeme Current deme of individuals to initialize.
 *  \param ioContext Context of the evolution.
 */
void InitializationOp::operate(Deme& ioDeme, Context& ioContext)
{
  Beagle_AssertM(mPopSize->size() == ioContext.getVivarium().size());
  ioDeme.resize((*mPopSize)[ioContext.getDemeIndex()]);
  for(unsigned int i=0; i<ioDeme.size(); i++) {
    initIndividual(*ioDeme[i], ioContext);
    if(ioDeme[i]->getFitness() != NULL) ioDeme[i]->getFitness()->setInvalid();
  }
}
