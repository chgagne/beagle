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
 *  \file   beagle/GP/src/Individual.cpp
 *  \brief  Source code of class GP::Individual.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.18 $
 *  $Date: 2003/05/28 14:15:36 $
 */

#include "beagle/GP/Individual.hpp"
#include "beagle/GP/Tree.hpp"
#include "beagle/GP/Context.hpp"
#include "beagle/GP/FitnessKoza.hpp"
#include "beagle/GP/Tree.hpp"

using namespace Beagle;


/*!
 *  \brief Contruct a GP individual.
 *  \par Note:
 *    Use a GP::KoxaFitness to allocate the fitness
 *    and a GP::Tree allocator to allocate the genotypes.
 */
GP::Individual::Individual() :
  Beagle::Individual(new GP::FitnessKoza::Alloc, new GP::Tree::Alloc)
{ }


/*!
 *  \brief Contruct a GP individual.
 *  \param inFitnessAlloc Fitness allocator.
 *  \par Note:
 *     Use a GP::Tree allocator to allocate the genotypes.
 */
GP::Individual::Individual(Fitness::Alloc::Handle inFitnessAlloc) :
  Beagle::Individual(inFitnessAlloc, new GP::Tree::Alloc)
{ }


/*!
 *  \brief Contruct a GP individual.
 *  \param inFitnessAlloc Fitness allocator.
 *  \param inTreeAlloc Allocator of trees.
 *  \param inN Number of trees of the GP individual.
 */
GP::Individual::Individual(Fitness::Alloc::Handle inFitnessAlloc,
                           GP::Tree::Alloc::Handle inTreeAlloc,
                           unsigned int inN) :
  Beagle::Individual(inFitnessAlloc,inTreeAlloc,inN)
{ }


/*!
 *  \brief This method is not defined for GP::Individual. Use method readWithContext instead.
 *  \throw Beagle::InternalException As the method is not defined. Use readWithContext instead.
 */
void GP::Individual::read(InputStream& ioIS)
{
  std::string lMessage = "Method \"read\" of the class \"GP::Individual\" is not defined. ";
  lMessage += "Use the method \"readWithContext\" instead to read a GP individual from a stream.";
  throw Beagle_InternalExceptionM(lMessage);
}


/*!
 *  \brief Read a GP individual from an input stream.
 *  \param ioIS Input stream to read the individual from.
 *  \param ioContext Context to use to read the individual.
 *  \throw Beagle::IOException If reading from the stream problems occured.
 */
void GP::Individual::readWithContext(InputStream& ioIS, GP::Context& ioContext)
{
  mFitness = castObjectT<Fitness*>(mFitnessAlloc->allocate());
  ioIS.extractStartTag("Individual");
  std::string lSizeGenoString;
  bool lSizeGenoPresent = ioIS.extractAttribute("size", lSizeGenoString);
  if(!lSizeGenoPresent) throw Beagle_IOExceptionM(ioIS,"Number of genotypes not specified!");
  unsigned int lSizeGenoUInt = str2uint(lSizeGenoString);
  resize(lSizeGenoUInt);
  mFitness->read(ioIS);
  GP::Tree::Handle lOldTreeHandle = ioContext.getGenotypeHandle();
  unsigned int lOldTreeIndex = ioContext.getGenotypeIndex();
  for(unsigned int i=0; i<lSizeGenoUInt; ++i) {
    ioContext.setGenotypeIndex(i);
    ioContext.setGenotypeHandle((*this)[i]);
    (*this)[i]->readWithContext(ioIS, ioContext);
  }
  ioContext.setGenotypeIndex(lOldTreeIndex);
  ioContext.setGenotypeHandle(lOldTreeHandle);
  ioIS.extractEndTag();
}


/*!
 *  \brief Interpret the GP individual.
 *  \param outResult Datum containing the result of the interpretation.
 *  \param ioContext GP evolutionary context.
 *  \throw Beagle::ObjectException When individual or tree are empty.
 *  \throw Beagle::AssertException When context is not correctly set.
 */
void GP::Individual::run(GP::Datum& outResult, GP::Context& ioContext)
{
  Beagle_AssertM(&ioContext.getIndividual() == this);
  if(empty()) throw Beagle_ObjectExceptionM("Could not interpret, individual got no trees!");
  if((*this)[0]->empty()) throw Beagle_ObjectExceptionM("Could not interpret, tree is empty!");
  Tree::Handle lOldTreeHandle = ioContext.getGenotypeHandle();
  unsigned int lOldTreeIndex  = ioContext.getGenotypeIndex();
  ioContext.setGenotypeIndex(0);
  ioContext.setGenotypeHandle((*this)[0]);
  Beagle_LogVerboseM(
    ioContext.getSystem().getLogger(),
    "individual", "Beagle::GP::Individual",
    std::string("Running the ")+uint2ordinal(ioContext.getIndividualIndex()+1)+
    std::string(" individual")
  );
  Beagle_LogDebugM(
    ioContext.getSystem().getLogger(),
    "individual", "Beagle::GP::Individual",
    std::string("The individual is: ")+serialize()
  );
  Beagle_LogDebugM(
    ioContext.getSystem().getLogger(),
    "individual", "Beagle::GP::Individual",
    std::string("Executing the first tree root node \"")+
    (*(*this)[0])[0].mPrimitive->getName()+"\""
  );
  ioContext.pushCallStack(0);  
  (*(*this)[0])[0].mPrimitive->execute(outResult, ioContext);
  ioContext.popCallStack();
  Beagle_LogDebugM(
    ioContext.getSystem().getLogger(),
    "individual", "Beagle::GP::Individual",
    std::string("Result of execution: ")+outResult.serialize()
  );
  ioContext.setGenotypeIndex(lOldTreeIndex);
  ioContext.setGenotypeHandle(lOldTreeHandle);
}

