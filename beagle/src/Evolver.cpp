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
 *  \file    Evolver.cpp
 *  \brief   Source code of class Evolver.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 07, 2002
 *
 *  $Id: Evolver.cpp,v 1.5 2002/03/13 22:24:48 cgagne Exp cgagne $
 */

#include <set>

#include "beagle/Evolver.hpp"
#include "beagle/System.hpp"
#include "beagle/object_cast.hpp"
#include "beagle/IntegerVector.hpp"

using namespace Beagle;


/*!
 *  \brief Add an operator in the bootstrap operator set.
 *  \param inOperator Handle to the operator to add.
 *  \throw ObjectException If a different operator with the same name of the gieven one
 *                         is already in the evolver.
 */
void Evolver::addBootStrapOp(Operator::Handle inOperator)
{
  Map::iterator lOpIter = mOperatorMap.find(inOperator->getName());
  if(lOpIter != mOperatorMap.end()) {
    if(lOpIter->second.getPointer() != inOperator.getPointer())
      throw Beagle_ObjectExceptionM(std::string("A different operator \"")+
                                    inOperator->getName() +
                                    std::string("\" is already in the evolver!"));
  }
  else mOperatorMap[inOperator->getName()] = inOperator;
  mBootStrapSet.push_back(inOperator);
}


/*!
 *  \brief Add an operator in the main-loop operator set.
 *  \param inOperator Handle to the operator to add.
 */
void Evolver::addMainLoopOp(Operator::Handle inOperator)
{
  Map::iterator lOpIter = mOperatorMap.find(inOperator->getName());
  if(lOpIter != mOperatorMap.end()) {
    if(lOpIter->second.getPointer() != inOperator.getPointer())
      throw Beagle_ObjectExceptionM(std::string("A different operator \"")+
                                    inOperator->getName() +
                                    std::string("\" is already in the evolver!"));
  }
  else mOperatorMap[inOperator->getName()] = inOperator;
  mMainLoopSet.push_back(inOperator);
}


/*!
 *  \brief Return a constant handle to a named operator. Return a NULL handle if
 *         the named operator is not in the evolver.
 *  \param inName Name of the operator to get.
 *  \return Constant handle to the named operator.
 */
const Operator::Handle Evolver::getOperator(const std::string& inName) const
{
  Map::const_iterator lOpIter = mOperatorMap.find(inName);
  if(lOpIter == mOperatorMap.end()) return Operator::Handle(NULL);
  return object_cast<Operator>(lOpIter->second);
}


/*!
 *  \brief Return a handle to a named operator. Return a NULL handle if
 *         the named operator is not in the evolver.
 *  \param inName Name of the operator to get.
 *  \return Handle to the named operator.
 */
Operator::Handle Evolver::getOperator(const std::string& inName)
{
  Map::iterator lOpIter = mOperatorMap.find(inName);
  if(lOpIter == mOperatorMap.end()) return Operator::Handle(NULL);
  return object_cast<Operator>(lOpIter->second);
}


/*!
 *  \brief Initialize the evolver, its operators and the system.
 *  \param ioSystem Handle to the system of the evolution.
 *  \param ioArgc Number of elements on the command-line.
 *  \param ioArgv Element on the command-line.
 */
void Evolver::initialize(System::Handle ioSystem, int& ioArgc, char** ioArgv)
{
  mSystemHandle = ioSystem;
  mSystemHandle->initialize();
  std::set<const Operator*> lInitializedOp;
  for(unsigned int i=0; i<mBootStrapSet.size(); i++) {
    if(lInitializedOp.find(mBootStrapSet[i].getPointer()) == lInitializedOp.end()) {
      lInitializedOp.insert(mBootStrapSet[i].getPointer());
      mBootStrapSet[i]->initialize(*mSystemHandle);
    }
  }
  for(unsigned int j=0; j<mMainLoopSet.size(); j++) {
    if(lInitializedOp.find(mMainLoopSet[j].getPointer()) == lInitializedOp.end()) {
      lInitializedOp.insert(mMainLoopSet[j].getPointer());
      mMainLoopSet[j]->initialize(*mSystemHandle);
    }
  }
  mSystemHandle->getRegister().parseCommandLine(ioArgc,ioArgv);
}


/*!
 *  \brief Evolve a given vivarium.
 *  \param ioVivarium Handle to the vivarium to evolve.
 */
void Evolver::evolve(Vivarium::Handle ioVivarium)
{
  // Initialize the evolution context.
  Context::Handle lEvolContext =
    object_cast<Context*>(mSystemHandle->getContextAllocator().allocate());
  lEvolContext->setSystemHandle(mSystemHandle);
  lEvolContext->setVivariumHandle(ioVivarium);
  lEvolContext->setDemeIndex(0);
  lEvolContext->setGeneration(0);
  lEvolContext->setContinueFlag(true);

  // Set correctly the size of the vivarium.
  IntegerVector::Handle lPopSize =
    object_cast<IntegerVector>( mSystemHandle->getRegister()[std::string("pop.size")] );
  ioVivarium->resize(lPopSize->size());

  while( lEvolContext->getContinueFlag() ) {
    unsigned int lGeneration    = lEvolContext->getGeneration();
    bool         lInterruptFlag = false;

    if(lEvolContext->getGeneration() == 0) {
      for(unsigned int i=lEvolContext->getDemeIndex(); i<ioVivarium->size(); i++) {
        lEvolContext->setDemeIndex(i);
        lEvolContext->setDemeHandle((*ioVivarium)[i]);
        for(unsigned int j=0; j<mBootStrapSet.size(); j++) {
          mBootStrapSet[j]->operate(*(*ioVivarium)[i], *lEvolContext);
          if( (lEvolContext->getDemeIndex() != i) ||
              (lEvolContext->getGeneration() != lGeneration) ||
              (lEvolContext->getContinueFlag() == false) ) {
            lInterruptFlag = true;
            break;
          }
        }
        if(lInterruptFlag) break;
      }
    }
    else {
      for(unsigned int i=lEvolContext->getDemeIndex(); i<ioVivarium->size(); i++) {
        lEvolContext->setDemeIndex(i);
        lEvolContext->setDemeHandle((*ioVivarium)[i]);
        for(unsigned int j=0; j<mMainLoopSet.size(); j++) {
          mMainLoopSet[j]->operate(*(*ioVivarium)[i], *lEvolContext);
          if( (lEvolContext->getDemeIndex() != i) ||
              (lEvolContext->getGeneration() != lGeneration) ||
              (lEvolContext->getContinueFlag() == false) ) {
            lInterruptFlag = true;
            break;
          }
        }
        if(lInterruptFlag) break;
      }
    }

    if(lInterruptFlag == false) {
      lEvolContext->setGeneration(lGeneration+1);
      lEvolContext->setDemeIndex(0);
    }
  }
}


/*!
 *  \brief Read an evolver from an input stream.
 *  \param ioIS Input stream from which the evolver is read.
 *  \throw IOException If a reading error occurs.
 */
void Evolver::read(InputStream& ioIS)
{
  ioIS.extractStartTag(std::string("Evolver"));

  ioIS.extractStartTag(std::string("BootStrapSet"));
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute(std::string("size"), lSizeStr);
  if(!lSizePresent)
    throw Beagle_IOExceptionM(ioIS,"Size of bootstrap operator set attribute is not present!");
  unsigned int lSizeUInt = str2uint(lSizeStr);
  if(lSizeUInt != mBootStrapSet.size())
    throw Beagle_IOExceptionM(ioIS,"Size of bootstrap operator set differs from the actual one!");
  for(unsigned int i=0; i<mBootStrapSet.size(); i++) mBootStrapSet[i]->read(ioIS);
  ioIS.extractEndTag();

  ioIS.extractStartTag(std::string("MainLoopSet"));
  lSizePresent = ioIS.extractAttribute(std::string("size"), lSizeStr);
  if(!lSizePresent)
    throw Beagle_IOExceptionM(ioIS,"Size of main-loop operator set attribute is not present!");
  lSizeUInt = str2uint(lSizeStr);
  if(lSizeUInt != mMainLoopSet.size())
    throw Beagle_IOExceptionM(ioIS,"Size of main-loop operator set differs from the actual one!");
  for(unsigned int i=0; i<mMainLoopSet.size(); i++) mMainLoopSet[i]->read(ioIS);
  ioIS.extractEndTag();

  ioIS.extractEndTag();
}


/*!
 *  \brief Write an evolver into an output stream.
 *  \param ioOS Output stream in which the evolver is written.
 *  \throw IOException If a writing error occurs.
 */
void Evolver::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag(std::string("Evolver"));

  ioOS.insertStartTag(std::string("BootStrapSet"));
  ioOS.insertAttribute(std::string("size"), uint2str(mBootStrapSet.size()));
  for(unsigned int i=0; i<mBootStrapSet.size(); i++) mBootStrapSet[i]->write(ioOS);
  ioOS.insertEndTag();

  ioOS.insertStartTag(std::string("MainLoopSet"));
  ioOS.insertAttribute(std::string("size"), uint2str(mMainLoopSet.size()));
  for(unsigned int j=0; j<mMainLoopSet.size(); j++) mMainLoopSet[j]->write(ioOS);
  ioOS.insertEndTag();

  ioOS.insertEndTag();
}
