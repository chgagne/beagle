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
 *  \file   beagle/src/MigrationOp.cpp
 *  \brief  Source code of class MigrationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.16 $
 *  $Date: 2002/11/20 17:19:47 $
 */

#include "beagle/MigrationOp.hpp"
#include "beagle/System.hpp"
#include "beagle/Context.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a migration operator.
 *  \param inName Name of the migration operator.
 */
MigrationOp::MigrationOp(std::string inName) :
  Operator(inName),
  mMigrationInterval(NULL),
  mNumberMigrants(NULL)
{ }


/*!
 *  \brief Initialize the migration operator.
 *  \param ioSystem Reference to the evolutionary system.
 */
void MigrationOp::initialize(System& ioSystem)
{
  if(ioSystem.getRegister().isRegistered("ec.mig.interval")) {
    mMigrationInterval =
      castHandleT<UInt>(ioSystem.getRegister().getEntry("ec.mig.interval"));
  } else {
    mMigrationInterval = new UInt(1);
    std::string lLongDescrip = "Interval between each migration, in number of generations. ";
    lLongDescrip += "An interval of 0 disables migration.";
    Register::Description lIntervalDescrip(
      "Interval between migrations",
      "UInt",
      "1",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("ec.mig.interval", mMigrationInterval, lIntervalDescrip);
  }

  if(ioSystem.getRegister().isRegistered("ec.mig.size")) {
    mNumberMigrants =
      castHandleT<UInt>(ioSystem.getRegister().getEntry("ec.mig.size"));
  } else {
    mNumberMigrants = new UInt(5);
    Register::Description lSizeDescrip(
      "Size of each migration",
      "UInt",
      "5",
      "Number of individuals migrating between each deme, at a each migration."
    );
    ioSystem.getRegister().addEntry("ec.mig.size", mNumberMigrants, lSizeDescrip);
  }
}


/*!
 *  \brief Apply the migration operator on a deme.
 *  \param ioDeme Deme to migrate.
 *  \param ioContext Evolutionary context.
 */
void MigrationOp::operate(Deme& ioDeme, Context& ioContext)
{
  unsigned int lMigrationInterval = mMigrationInterval->getWrappedValue();
  if((lMigrationInterval == 0) || (ioContext.getGeneration() == 0)) return;
  if((ioContext.getGeneration() % lMigrationInterval) != 0) return;
  migrate(ioDeme, ioContext, Beagle_MinM(mNumberMigrants->getWrappedValue(),ioDeme.size()));
}

