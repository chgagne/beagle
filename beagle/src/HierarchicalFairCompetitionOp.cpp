/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2004 by Christian Gagne and Marc Parizeau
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
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   beagle/src/HierarchicalFairCompetitionOp.cpp
 *  \brief  Source code of class HierarchicalFairCompetitionOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.1 $
 *  $Date: 2004/07/04 16:58:23 $
 */

#include "beagle/Beagle.hpp"

#include <algorithm>

using namespace Beagle;


/*!
 *  \brief Build generational operator.
 *  \param inName Name of the generational operator.
 */
HierarchicalFairCompetitionOp::HierarchicalFairCompetitionOp(std::string inName) :
  ReplacementStrategyOp(inName)
{ }


/*!
 *  \brief Initialize the operator.
 *  \param ioSystem Reference to the evolutionary system.
 */
void HierarchicalFairCompetitionOp::initialize(System& ioSystem)
{
  ReplacementStrategyOp::initialize(ioSystem);

  if(ioSystem.getRegister().isRegistered("ec.hfc.interval")) {
    mMigrationInterval =
      castHandleT<UInt>(ioSystem.getRegister().getEntry("ec.hfc.interval"));
  } else {
    mMigrationInterval = new UInt(1);
    std::string lLongDescrip = "Interval between each hierarchical fair competition ";
    lLongDescrip += "migration, in number of generations. ";
    lLongDescrip += "An interval of 0 disables HFC migrations.";
    Register::Description lIntervalDescrip(
      "Interval between HFC migrations",
      "UInt",
      "1",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("ec.hfc.interval", mMigrationInterval, lIntervalDescrip);
  }

  if(ioSystem.getRegister().isRegistered("ec.hfc.size")) {
    mNumberMigrants =
      castHandleT<UInt>(ioSystem.getRegister().getEntry("ec.hfc.size"));
  } else {
    mNumberMigrants = new UInt(5);
    std::string lLongDescrip = "Number of individuals migrating between each deme, at a each ";
    lLongDescrip += "hierarchical fair competition migration.";
    Register::Description lSizeDescrip(
      "Size of each HFC migration",
      "UInt",
      "5",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("ec.hfc.size", mNumberMigrants, lSizeDescrip);
  }

  if(ioSystem.getRegister().isRegistered("ec.pop.size")) {
    mPopSize = castHandleT<IntegerVector>(ioSystem.getRegister().getEntry("ec.pop.size"));
  } else {
    mPopSize = new IntegerVector(1,100);
    std::string lLongDescrip("Number of demes and size of each deme of the population. ");
    lLongDescrip += "The format of an IntegerVector is S1/S2/.../Sn, where Si is the ith value. ";
    lLongDescrip += "The size of the IntegerVector is the number of demes present in the ";
    lLongDescrip += "vivarium, while each value of the vector is the size of the corresponding ";
    lLongDescrip += "deme.";
    Register::Description lDescription(
      "Vivarium and demes sizes",
      "IntegerVector",
      "100",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("ec.pop.size", mPopSize, lDescription);
  }
}


/*!
 *  \brief Apply the operation on a deme in the given context.
 *  \param ioDeme Reference to the deme on which the operation takes place.
 *  \param ioContext Evolutionary context of the operation.
 */
void HierarchicalFairCompetitionOp::operate(Deme& ioDeme, Context& ioContext)
{
  // Situations where HFC migration should not be applied.
  if(mPopSize->size() < 2) return;
  if(mMigrationInterval->getWrappedValue() == 0) return;
  if((ioContext.getGeneration() % mMigrationInterval->getWrappedValue()) != 0) return;
  
  // First deme case.
  if(ioContext.getDemeIndex() == 0) {
    Beagle_LogTraceM(
      ioContext.getSystem().getLogger(),
      "migration", "Beagle::HierarchicalFairCompetitionOp",
      std::string("Applying HFC migration by adding ")+
      uint2str(mNumberMigrants->getWrappedValue())+
      std::string(" new random individuals in the first deme, and then by migrating out the ")+
      uint2str(mNumberMigrants->getWrappedValue())+
      std::string(" best individuals from the first deme")
    );

    // Generate N random individuals.
    Individual::Bag lNewIndividuals = generateIndividuals(mNumberMigrants->getWrappedValue(),
                                                          ioDeme, ioContext);
    ioDeme.insert(ioDeme.end(), lNewIndividuals.begin(), lNewIndividuals.end());
    
    // Make the population a heap with the best individuals on the top.
    std::make_heap(ioDeme.begin(), ioDeme.end(), IsLessPointerPredicate());

    // Get N best individuals of first deme for migrated.
    mMigrationBuffer.resize(0);
    for(unsigned int i=0; i<mNumberMigrants->getWrappedValue(); ++i) {
      std::pop_heap(ioDeme.begin(), ioDeme.end(), IsLessPointerPredicate());
      Beagle_LogDebugM(
        ioContext.getSystem().getLogger(),
        "migration", "Beagle::HierarchicalFairCompetitionOp",
        std::string("Individual migrated out from the first deme: ")+
        ioDeme.back()->serialize()
      );
      mMigrationBuffer.push_back(ioDeme.back());
      ioDeme.pop_back();
    }
  }
  // Last deme case.
  else if(ioContext.getDemeIndex() == (mPopSize->size()-1)) {
    Beagle_LogTraceM(
      ioContext.getSystem().getLogger(),
      "migration", "Beagle::HierarchicalFairCompetitionOp",
      std::string("Applying HFC migration by moving the ")+
      uint2str(mNumberMigrants->getWrappedValue())+
      std::string(" best individuals from the one before last deme into the last one, ")+
      std::string("and then by erasing the ")+uint2str(mNumberMigrants->getWrappedValue())+
      std::string(" worst individuals from the last deme")
    );
    
    // Insert migrants from previous deme into current one.
    Beagle_AssertM(mMigrationBuffer.size() == mNumberMigrants->getWrappedValue());
    ioDeme.insert(ioDeme.end(), mMigrationBuffer.begin(), mMigrationBuffer.end());
    mMigrationBuffer.resize(0);
    
    // Get N worst individuals out of last deme.
    std::make_heap(ioDeme.begin(), ioDeme.end(), IsMorePointerPredicate());
    for(unsigned int i=0; i<mNumberMigrants->getWrappedValue(); ++i) {
      std::pop_heap(ioDeme.begin(), ioDeme.end(), IsMorePointerPredicate());
      Beagle_LogDebugM(
        ioContext.getSystem().getLogger(),
        "migration", "Beagle::HierarchicalFairCompetitionOp",
        std::string("Individual erased from the last deme: ")+
        ioDeme.back()->serialize()
      );
      ioDeme.pop_back();
    }
  }
  // Second deme to the one before last deme case.
  else {
    Beagle_LogTraceM(
      ioContext.getSystem().getLogger(),
      "migration", "Beagle::HierarchicalFairCompetitionOp",
      std::string("Applying HFC migration by moving the ")+
      uint2str(mNumberMigrants->getWrappedValue())+
      std::string(" best individuals from the previous deme into the current one, ")+
      std::string("and then by migrating out the ")+
      uint2str(mNumberMigrants->getWrappedValue())+
      std::string(" best individuals from the current deme")
    );
    
    // Insert migrants from previous deme into current one.
    Beagle_AssertM(mMigrationBuffer.size() == mNumberMigrants->getWrappedValue());
    ioDeme.insert(ioDeme.end(), mMigrationBuffer.begin(), mMigrationBuffer.end());
    mMigrationBuffer.resize(0);

    // Get N best individuals out of actual deme.
    std::make_heap(ioDeme.begin(), ioDeme.end(), IsLessPointerPredicate());
    for(unsigned int i=0; i<mNumberMigrants->getWrappedValue(); ++i) {
      std::pop_heap(ioDeme.begin(), ioDeme.end(), IsLessPointerPredicate());
      Beagle_LogDebugM(
        ioContext.getSystem().getLogger(),
        "migration", "Beagle::HierarchicalFairCompetitionOp",
        std::string("Individual migrated out from the ")+uint2ordinal(ioContext.getDemeIndex())+
        std::string(" deme: ")+ioDeme.back()->serialize()
      );
      mMigrationBuffer.push_back(ioDeme.back());
      ioDeme.pop_back();
    }
  }
}


/*!
 *  \brief Generate a new individuals from the HFC breeder tree.
 *  \param inN Number of new individuals generated.
 *  \param ioDeme Evolved deme used to generate new individuals.
 *  \param ioContext Evolutionary context.
 *  \return New generated individuals from breeder tree.
 */
Individual::Bag
HierarchicalFairCompetitionOp::generateIndividuals(unsigned int inN,
                                                   Deme& ioDeme, Context& ioContext) const
{
  Beagle_NonNullPointerAssertM(getRootNode());
  Beagle_LogTraceM(
    ioContext.getSystem().getLogger(),
    "replacement-strategy", "Beagle::HierarchicalFairCompetitionOp",
    std::string("Processing using HFC replacement strategy the ")+
    uint2ordinal(ioContext.getDemeIndex()+1)+" deme"
  );
  Beagle_LogObjectM(
    ioContext.getSystem().getLogger(),
    Logger::eTrace,
    "replacement-strategy", "Beagle::HierarchicalFairCompetitionOp",
    (*this)
  );

  std::vector<double> lRoulette;
  buildRoulette(lRoulette, ioContext);
  Individual::Bag lNewIndividuals;
  for(unsigned int i=0; i<inN; ++i) {
    unsigned int lIndexBreeder = rollRoulette(lRoulette, ioContext);
    BreederNode::Handle lSelectedBreeder=getRootNode();
    for(unsigned int j=0; j<lIndexBreeder; ++j)
      lSelectedBreeder=lSelectedBreeder->getNextSibbling();
    Beagle_NonNullPointerAssertM(lSelectedBreeder);
    Beagle_NonNullPointerAssertM(lSelectedBreeder->getBreederOp());
    Individual::Handle lBredIndiv =
      lSelectedBreeder->getBreederOp()->breed(ioDeme, lSelectedBreeder->getFirstChild(), ioContext);
    lNewIndividuals.push_back(lBredIndiv);
    Beagle_LogDebugM(
      ioContext.getSystem().getLogger(),
      "migration", "Beagle::HierarchicalFairCompetitionOp",
      std::string("Randomly generated individual to be inserted in first deme: ")+
      lBredIndiv->serialize()
    );
  }
  return lNewIndividuals;
}


