/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagne and Marc Parizeau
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
 *  \file   beagle/src/ReadParametersOp.cpp
 *  \brief  Source code of class ReadParametersOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.9 $
 *  $Date: 2002/07/18 02:52:31 $
 */

#include <fstream>

#include "beagle/ReadParametersOp.hpp"
#include "beagle/IntegerVector.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a parameters reading operator.
 *  \param inName Name of the read parameter operator.
 */
ReadParametersOp::ReadParametersOp(std::string inName) :
  Operator(inName),
  mReadingInterval(NULL)
{ }


/*!
 *  \brief Initialize the parameters reading operator.
 *  \param ioSystem System to use to initialize the operator.
 */
void ReadParametersOp::initialize(System& ioSystem)
{
  if(ioSystem.getRegister().isRegistered("register.readinterval")) {
    mReadingInterval =
      castHandleT<UInt>(ioSystem.getRegister().getEntry("register.readinterval"));
  } else {
    mReadingInterval = new UInt(0);
    std::string lLongDescrip = "Interval between each register read, in number of generations. ";
    lLongDescrip += "When zero, the register is read one time, at the initialization.";
    Register::Description lDescription(
      "Register reading interval",
      "UInt",
      "0",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("register.readinterval", mReadingInterval, lDescription);
  }
}


/*!
 *  \brief Apply the characteristic parameters reading operation.
 *  \param ioDeme Actual deme of the evolution.
 *  \param ioContext Context of the evolution.
 */
void ReadParametersOp::operate(Deme& ioDeme, Context& ioContext)
{
  if(mReadingInterval->getWrappedValue() == 0) return;
  if(ioContext.getGeneration() == 0) return;
  if((ioContext.getGeneration() % mReadingInterval->getWrappedValue()) != 0) return;
  if(ioContext.getDemeIndex() != 0) return;
  String::Handle lConfigFile =
    castHandleT<String>(ioContext.getSystem().getRegister()["register.filename"]);
  if(lConfigFile->getWrappedValue().empty()) return;
  if(lConfigFile->getWrappedValue() == "") return;
  ioContext.getSystem().getRegister().readParametersFile(lConfigFile->getWrappedValue());
}
