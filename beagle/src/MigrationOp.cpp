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
 *  \file    MigrationOp.cpp
 *  \brief   Source code of class MigrationOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 25, 2002
 *
 *  $Id: MigrationOp.cpp,v 1.5 2002/03/20 21:00:01 cgagne Exp cgagne $
 */

#include "beagle/MigrationOp.hpp"
#include "beagle/System.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a migration operator.
 *  \param inName Name of the migration operator.
 */
MigrationOp::MigrationOp(std::string inName) :
  Operator(inName),
  mMigrationInterval(new UInt(1)),
  mNumberMigrants(new UInt(5))
{ }


/*!
 *  \brief Initialize the migration operator.
 *  \param ioSystem Reference to the evolutionary system.
 */
void MigrationOp::initialize(System& ioSystem)
{
  Register::Description lIntervalDescrip(
    std::string("Interval of each migration"),
    std::string("UInt"),
    std::string("1"),
    std::string("Interval between each migrations, in number of generation. ")+
    std::string("An interval of zero mean that there is no migrations")
  );
  ioSystem.getRegister().addEntry(std::string("migration.interval"),
                                  mMigrationInterval,
                                  lIntervalDescrip);
  Register::Description lSizeDescrip(
    std::string("Number of migrants"),
    std::string("UInt"),
    std::string("5"),
    std::string("Number of individual that migrate for each deme, for a given migration.")
  );
  ioSystem.getRegister().addEntry(std::string("migration.size"),
                                  mNumberMigrants,
                                  lSizeDescrip);
}


/*!
 *  \brief Apply the migration operator on a deme.
 *  \param ioDeme Deme to migrate.
 *  \param ioContext Evolutionary context.
 */
void MigrationOp::operate(Deme& ioDeme, Context& ioContext)
{
  unsigned int lMigrationInterval = mMigrationInterval->getWrappedValue();
  if(lMigrationInterval == 0) return;
  if((lMigrationInterval % ioContext.getGeneration()) != 0) return;
  migrate(ioDeme, ioContext, Beagle_MinM(mNumberMigrants->getWrappedValue(),ioDeme.size()));
}

