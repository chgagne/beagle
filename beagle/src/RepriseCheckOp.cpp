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
 *  \file    RepriseCheckOp.cpp
 *  \brief   Source code of class RepriseCheckOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 12, 2002
 *
 *  $Id: RepriseCheckOp.cpp,v 1.6 2002/03/20 21:00:01 cgagne Exp cgagne $
 */

#include <fstream>

#include "beagle/RepriseCheckOp.hpp"
#include "beagle/WriteMilestoneOp.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a reprise checking operator.
 *  \param inName Name of the operator.
 */
RepriseCheckOp::RepriseCheckOp(std::string inName) :
  Operator(inName),
  mMilestoneName(new String(""))
{ }


/*!
 *  \brief Initialize the reprise checking operator.
 *  \param ioSystem System to use to initialize the operator.
 */
void RepriseCheckOp::initialize(System& ioSystem)
{
  Register::Description lDescription(
    std::string("Reprise milestone filename"),
    std::string("String"),
    std::string("\"\""),
    std::string("Name of the milestone file from which the evolution is restarted. ")+
    std::string("When \"\", no evolution is restarted.")
  );
  ioSystem.getRegister().addEntry(std::string("milestone.reprise"), mMilestoneName, lDescription);
}


/*!
 *  \brief Apply the reprise checking operation.
 *  \param ioDeme Actual deme of the evolution.
 *  \param ioContext Context of the evolution.
 */
void RepriseCheckOp::operate(Deme& ioDeme, Context& ioContext)
{
  if(mMilestoneName->getWrappedValue().empty()) return;
  if(mMilestoneName->getWrappedValue() == std::string("")) return;
  WriteMilestoneOp::readMilestone(ioContext.getVivarium(), ioContext,
                                  mMilestoneName->getWrappedValue());
  if(ioContext.getDemeIndex() == (ioContext.getVivarium().size()-1)) {
    ioContext.setGeneration(ioContext.getGeneration()+1);
    ioContext.setDemeIndex(0);
  }
  else ioContext.setDemeIndex(ioContext.getDemeIndex()+1);
}
