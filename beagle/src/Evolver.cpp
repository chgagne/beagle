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
 *  \file   beagle/src/Evolver.cpp
 *  \brief  Source code of class Evolver.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.39 $
 *  $Date: 2003/05/28 14:15:37 $
 */

#include <set>

#include "beagle/Evolver.hpp"
#include "beagle/System.hpp"
#include "beagle/castObjectT.hpp"
#include "beagle/IntegerVector.hpp"
#include "beagle/Context.hpp"

using namespace Beagle;


/*!
 *  \brief Add an operator in the bootstrap operator set.
 *  \param inOperator Handle to the operator to add.
 *  \throw ObjectException If a different operator with the same name of the given one
 *     is already in the evolver.
 */
void Evolver::addBootStrapOp(Operator::Handle inOperator)
{
  Map::iterator lOpIter = mOperatorMap.find(inOperator->getName());
  if(lOpIter != mOperatorMap.end()) {
    if(lOpIter->second.getPointer() != inOperator.getPointer()) {
      std::string lMessage("A different operator \"");
      lMessage += inOperator->getName();
      lMessage += "\" is already in the evolver!";
      throw Beagle_ObjectExceptionM(lMessage);
    }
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
    if(lOpIter->second.getPointer() != inOperator.getPointer()) {
      std::string lMessage("A different operator \"");
      lMessage += inOperator->getName();
      lMessage += "\" is already in the evolver!";
      throw Beagle_ObjectExceptionM(lMessage);
    }
  }
  else mOperatorMap[inOperator->getName()] = inOperator;
  mMainLoopSet.push_back(inOperator);
}


/*!
 *  \brief Return a constant handle to a named operator. Return a NULL handle if
 *    the named operator is not in the evolver.
 *  \param inName Name of the operator to get.
 *  \return Constant handle to the named operator.
 */
const Operator::Handle Evolver::getOperator(const std::string& inName) const
{
  Map::const_iterator lOpIter = mOperatorMap.find(inName);
  if(lOpIter == mOperatorMap.end()) return Operator::Handle(NULL);
  return castHandleT<Operator>(lOpIter->second);
}


/*!
 *  \brief Return a handle to a named operator. Return a NULL handle if
 *    the named operator is not in the evolver.
 *  \param inName Name of the operator to get.
 *  \return Handle to the named operator.
 */
Operator::Handle Evolver::getOperator(const std::string& inName)
{
  Map::iterator lOpIter = mOperatorMap.find(inName);
  if(lOpIter == mOperatorMap.end()) return Operator::Handle(NULL);
  return castHandleT<Operator>(lOpIter->second);
}


/*!
 *  \brief Initialize the evolver, its operators and the system.
 *  \param ioSystem Handle to the system of the evolution.
 *  \param ioArgc Number of elements on the command-line.
 *  \param ioArgv Element on the command-line.
 */
void Evolver::initialize(System::Handle ioSystem, int& ioArgc, char** ioArgv)
{
  Beagle_LogDetailedM(
    ioSystem->getLogger(),
    "evolver", "Beagle::Evolver",
    "Initializing the evolver"
  );
  
  mSystemHandle = ioSystem;
  ioSystem->initialize();
  Register& lRegister = ioSystem->getRegister();

  Beagle_LogDetailedM(
    ioSystem->getLogger(),
    "evolver", "Beagle::Evolver",
    "Initializing the bootstrap operator set"
  );
  for(unsigned int i=0; i<mBootStrapSet.size(); i++) {
    if(lRegister.isOperatorRegistered(mBootStrapSet[i]->getName()) == false) {
      lRegister.addOperator(mBootStrapSet[i]);
      Beagle_LogTraceM(
        ioSystem->getLogger(),
        "evolver", "Beagle::Evolver",
        std::string("Initializing the operator \"")+mBootStrapSet[i]->getName()+"\""
      );
      mBootStrapSet[i]->initialize(*ioSystem);
    } else {
      Beagle_LogTraceM(
        ioSystem->getLogger(),
        "evolver", "Beagle::Evolver",
        std::string("Operator \"")+mBootStrapSet[i]->getName()+"\" already initialized"
      );
    }
  }

  Beagle_LogDetailedM(
    ioSystem->getLogger(),
    "evolver", "Beagle::Evolver",
    "Initializing the main-loop operator set"
  );
  for(unsigned int j=0; j<mMainLoopSet.size(); j++) {
    if(lRegister.isOperatorRegistered(mMainLoopSet[j]->getName()) == false) {
      lRegister.addOperator(mMainLoopSet[j]);
      Beagle_LogTraceM(
        ioSystem->getLogger(),
        "evolver", "Beagle::Evolver",
        std::string("Initializing the operator \"")+mMainLoopSet[j]->getName()+"\""
      );
      mMainLoopSet[j]->initialize(*ioSystem);
    } else {
      Beagle_LogTraceM(
        ioSystem->getLogger(),
        "evolver", "Beagle::Evolver",
        std::string("Operator \"")+mMainLoopSet[j]->getName()+"\" already initialized"
      );
    }
  }

  Beagle_LogTraceM(
    ioSystem->getLogger(),
    "evolver", "Beagle::Evolver",
    "Parsing the command-line"
  );  
  ioSystem->getRegister().parseCommandLine(*ioSystem, ioArgc, ioArgv);

  Beagle_LogTraceM(
    ioSystem->getLogger(),
    "evolver", "Beagle::Evolver",
    "Logger is going to greet"
  );   
  ioSystem->getLogger().greet(*ioSystem);
}


/*!
 *  \brief Evolve a given vivarium.
 *  \param ioVivarium Handle to the vivarium to evolve.
 */
void Evolver::evolve(Vivarium::Handle ioVivarium)
{
  // Log welcome messages.
  Beagle_LogBasicM(
    mSystemHandle->getLogger(),
    "evolver", "Beagle::Evolver",
    "Starting an evolution"
  );

  mSystemHandle->getLogger().logCurrentTime(Logger::eBasic);

  Beagle_LogObjectM(
    mSystemHandle->getLogger(),
    Logger::eDetailed,
    "evolver", "Beagle::Evolver",
    mSystemHandle->getRegister()
  );
  
  Beagle_LogObjectM(
    mSystemHandle->getLogger(),
    Logger::eDetailed,
    "evolver", "Beagle::Evolver",
    (*this)
  );
  
  // Initialize the evolution context.
  Context::Handle lEvolContext =
    castObjectT<Context*>(mSystemHandle->getContextAllocator().allocate());
  lEvolContext->setSystemHandle(mSystemHandle);
  lEvolContext->setVivariumHandle(ioVivarium);
  lEvolContext->setDemeIndex(0);
  lEvolContext->setGeneration(0);
  lEvolContext->setContinueFlag(true);

  // Set correctly the size of the vivarium.
  IntegerVector::Handle lPopSize =
    castHandleT<IntegerVector>( mSystemHandle->getRegister()["ec.pop.size"] );

  Beagle_LogTraceM(  
    mSystemHandle->getLogger(),
    "evolver", "Beagle::Evolver",
    std::string("Vivarium resized to ")+uint2str(lPopSize->size())+" demes"
  );

  ioVivarium->resize(lPopSize->size());

  while( lEvolContext->getContinueFlag() ) {
    unsigned int lGeneration = lEvolContext->getGeneration();
    
    if(lGeneration == 0) {
      for(unsigned int i=lEvolContext->getDemeIndex(); i<ioVivarium->size(); i++) {
        lEvolContext->setDemeIndex(i);
        lEvolContext->setDemeHandle((*ioVivarium)[i]);
        
        Beagle_LogInfoM(
          mSystemHandle->getLogger(),
          "evolver", "Beagle::Evolver",
          std::string("Evolving the ")+uint2ordinal(i+1)+
          std::string(" deme for the generation ")+uint2str(lGeneration)
        );
        Beagle_LogDetailedM(
          mSystemHandle->getLogger(),
          "evolver", "Beagle::Evolver",
          "Applying bootstrap operators"
        );        
        for(unsigned int j=0; j<mBootStrapSet.size(); j++) {
          Beagle_LogDetailedM(
            mSystemHandle->getLogger(),
            "evolver", "Beagle::Evolver",
            std::string("Applying \"")+mBootStrapSet[j]->getName()+std::string("\"")
          ); 
          mBootStrapSet[j]->operate(*(*ioVivarium)[i], *lEvolContext);
        }
        if(lEvolContext->getContinueFlag() == false) break;
        if(i != lEvolContext->getDemeIndex()) break;
        if(lGeneration != lEvolContext->getGeneration()) break;
        if(i == (ioVivarium->size()-1)) {
          lEvolContext->setGeneration(lGeneration+1);
          lEvolContext->setDemeIndex(0);
        }
      }
    }
    else {
      for(unsigned int i=lEvolContext->getDemeIndex(); i<ioVivarium->size(); i++) {
        lEvolContext->setDemeIndex(i);
        lEvolContext->setDemeHandle((*ioVivarium)[i]);
        Beagle_LogInfoM(
          mSystemHandle->getLogger(),
          "evolver", "Beagle::Evolver",
          std::string("Evolving the ")+uint2ordinal(i+1)+
          std::string(" deme for the generation ")+uint2str(lGeneration)
        );
        Beagle_LogDetailedM(
          mSystemHandle->getLogger(),
          "evolver", "Beagle::Evolver",
          "Applying main-loop operators"
        ); 
        for(unsigned int j=0; j<mMainLoopSet.size(); j++) {
          Beagle_LogDetailedM(
            mSystemHandle->getLogger(),
            "evolver", "Beagle::Evolver",
            std::string("Applying \"")+mMainLoopSet[j]->getName()+std::string("\"")
          ); 
          mMainLoopSet[j]->operate(*(*ioVivarium)[i], *lEvolContext);
        }
        if(lEvolContext->getContinueFlag() == false) break;
        if(i != lEvolContext->getDemeIndex()) break;
        if(lGeneration != lEvolContext->getGeneration()) break;
        if(i == (ioVivarium->size()-1)) {
          lEvolContext->setGeneration(lGeneration+1);
          lEvolContext->setDemeIndex(0);
        }
      }
    }
  }

  mSystemHandle->getLogger().logCurrentTime(Logger::eBasic);
  Beagle_LogBasicM(
    mSystemHandle->getLogger(),
    "evolver", "Beagle::Evolver",
    "End of evolution"
  );
}


/*!
 *  \brief Read an evolver from an input stream.
 *  \param ioIS Input stream from which the evolver is read.
 *  \throw IOException If a reading error occurs.
 */
void Evolver::read(InputStream& ioIS)
{
  ioIS.extractStartTag("Evolver");

  ioIS.extractStartTag("BootStrapSet");
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute("size", lSizeStr);
  if(!lSizePresent)
    throw Beagle_IOExceptionM(ioIS,"Size of bootstrap operator set attribute is not present!");
  unsigned int lSizeUInt = str2uint(lSizeStr);
  if(lSizeUInt != mBootStrapSet.size())
    throw Beagle_IOExceptionM(ioIS,"Size of bootstrap operator set differs from the actual one!");
  for(unsigned int i=0; i<mBootStrapSet.size(); i++) mBootStrapSet[i]->read(ioIS);
  ioIS.extractEndTag();

  ioIS.extractStartTag("MainLoopSet");
  lSizePresent = ioIS.extractAttribute("size", lSizeStr);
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
  ioOS.insertStartTag("Evolver");

  ioOS.insertStartTag("BootStrapSet");
  ioOS.insertAttribute("size", uint2str(mBootStrapSet.size()));
  for(unsigned int i=0; i<mBootStrapSet.size(); i++) mBootStrapSet[i]->write(ioOS);
  ioOS.insertEndTag();

  ioOS.insertStartTag("MainLoopSet");
  ioOS.insertAttribute("size", uint2str(mMainLoopSet.size()));
  for(unsigned int j=0; j<mMainLoopSet.size(); j++) mMainLoopSet[j]->write(ioOS);
  ioOS.insertEndTag();

  ioOS.insertEndTag();
}
