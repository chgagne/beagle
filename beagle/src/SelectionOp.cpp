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
 *  \file    beagle/src/SelectionOp.cpp
 *  \brief   Source code of class SelectionOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.5 $
 *  $Date: 2002/06/12 21:09:23 $
 */

#include <vector>

#include "beagle/SelectionOp.hpp"
#include "beagle/Deme.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a new selection operator.
 *  \param inName Name of the operator.
 */
SelectionOp::SelectionOp(std::string inName) :
  Operator(inName)
{ }

/*!
 *  \brief Apply the selection operation on all the deme.
 *  \param ioDeme Deme to which the selection operation is applied.
 *  \param ioContext Evolutionary context.
 */
void SelectionOp::operate(Deme& ioDeme, Context& ioContext)
{
  std::vector<unsigned int> lIndices(ioDeme.size(), 0);
  for(unsigned int i=0; i<ioDeme.size(); i++) lIndices[selectIndividual(ioDeme,ioContext)]++;

  unsigned int lNextEmpty  = 0;
  unsigned int lNextFilled = 0;
  while((lNextFilled < ioDeme.size()) && (lIndices[lNextFilled] <= 1)) lNextFilled++;
  while(lNextFilled < ioDeme.size()) {
    while(lIndices[lNextFilled] > 1) {
      while(lIndices[lNextEmpty] != 0) lNextEmpty++;
      ioDeme[lNextEmpty] =
        castObjectT<Individual*>(ioDeme.getTypeAlloc()->clone(*ioDeme[lNextFilled]));
      lIndices[lNextFilled]--;
      lIndices[lNextEmpty]++;
    }
    while((lNextFilled < ioDeme.size()) && (lIndices[lNextFilled] <= 1)) lNextFilled++;
  }
}
