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
 *  \file    beagle/GP/src/Individual.cpp
 *  \brief   Source code of class GP::Individual.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.6 $
 *  $Date: 2002/06/12 21:09:16 $
 */

#include "beagle/GP/Individual.hpp"
#include "beagle/GP/Tree.hpp"
#include "beagle/GP/Context.hpp"

using namespace Beagle;


/*!
 *  \brief Contruct a GP individual.
 *  \param inFitnessAlloc Fitness allocator.
 *  \param inTreeAlloc Allocator of trees.
 *  \param inN Number of trees of the GP individual.
 *  \param inModel Trees to use as model to the GP individual ones.
 */
GP::Individual::Individual(Fitness::Alloc::Handle inFitnessAlloc,
                           GP::Tree::Alloc::Handle inTreeAlloc,
                           unsigned int inN) :
  Beagle::Individual(inFitnessAlloc,inTreeAlloc,inN)
{ }


/*!
 *  \brief Contruct a GP individual.
 *  \param inFitnessAlloc Fitness allocator.
 *  \param inTreeAlloc Allocator of trees.
 *  \param inN Number of trees of the GP individual.
 *  \param inModel Trees to use as model to the GP individual ones.
 */
GP::Individual::Individual(Fitness::Alloc::Handle inFitnessAlloc,
                           GP::Tree::Alloc::Handle inTreeAlloc,
                           unsigned int inN,
                           const GP::Tree& inModel) :
  Beagle::Individual(inFitnessAlloc,inTreeAlloc,inN,inModel)
{ }


/*!
 *  \brief This method is not defined for GP::Individual. Use method readWithContext instead.
 *  \throw Beagle::InternalException As the method is not defined. Use readWithContext instead.
 */
void GP::Individual::read(InputStream& ioIS)
{
  throw Beagle_InternalExceptionM(
    std::string("Method \"read\" of the class \"GP::Individual\" is not defined. ")+
    std::string("Use the method \"readWithContext\" instead to read a GP individual from a stream.")
  );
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
  ioIS.extractStartTag(std::string("Individual"));
  std::string lSizeGenoString;
  bool lSizeGenoPresent = ioIS.extractAttribute(std::string("size"), lSizeGenoString);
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
  ioContext.pushCallStack(0);
  (*(*this)[0])[0].mPrimitive->execute(outResult, ioContext);
  ioContext.popCallStack();
  ioContext.setGenotypeIndex(lOldTreeIndex);
  ioContext.setGenotypeHandle(lOldTreeHandle);
}

