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
 *  \file   beagle/src/TerminationOp.cpp
 *  \brief  Source code of class TerminationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.18 $
 *  $Date: 2003/05/28 14:15:37 $
 */

#include "beagle/ValidationException.hpp"
#include "beagle/TerminationOp.hpp"
#include "beagle/MilestoneWriteOp.hpp"
#include "beagle/Context.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a termination check operator.
 *  \param inNextTermOp Handle to the next termination check operator.
 *  \param inName Name of the termination operator.
 */
TerminationOp::TerminationOp(TerminationOp::Handle inNextTermOp, std::string inName) :
  Operator(inName),
  mNextTermOp(inNextTermOp)
{ }


/*!
 *  \brief Initialize the termination operator.
 */
void TerminationOp::initialize(System& ioSystem)
{
  Operator::initialize(ioSystem);
  if(mNextTermOp != NULL) {
    Register& lRegister = ioSystem.getRegister();
    if(lRegister.isOperatorRegistered(mNextTermOp->getName()) == false) {
      lRegister.addOperator(mNextTermOp);
      mNextTermOp->initialize(ioSystem);
    }
  }
}


/*!
 *  \brief Apply the characteristic parameters reading operation.
 *  \param ioDeme Actual deme of the evolution.
 *  \param ioContext Context of the evolution.
 */
void TerminationOp::operate(Deme& ioDeme, Context& ioContext)
{
  Beagle_LogTraceM(
    ioContext.getSystem().getLogger(),
    "termination", "Beagle::TerminationOp",
    std::string("Checking if \"")+getName()+
    std::string("\" termination criterion reached for the ")+
    uint2ordinal(ioContext.getDemeIndex()+1)+" deme"
  );
  if(terminate(ioDeme,ioContext)) {
    Beagle_LogInfoM(
      ioContext.getSystem().getLogger(),
      "termination", "Beagle::TerminationOp",
      "Termination criterion reached"
    );
    ioContext.setContinueFlag(false);
  }
  else if(mNextTermOp!=NULL) {
    Beagle_LogTraceM(
      ioContext.getSystem().getLogger(),
      "termination", "Beagle::TerminationOp",
      "Checking the next termination criterion"
    );
    mNextTermOp->operate(ioDeme, ioContext);
  }
}

