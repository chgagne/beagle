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
 *  Universite Laval, Quebec, Canada, G1V 4J7
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   beagle/src/Evolver.cpp
 *  \brief  Source code of class Evolver.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.8 $
 *  $Date: 2004/01/15 21:08:57 $
 */

#include <set>

#include "beagle/Evolver.hpp"
#include "beagle/System.hpp"
#include "beagle/castObjectT.hpp"
#include "beagle/IntegerVector.hpp"
#include "beagle/Context.hpp"
#include "beagle/ObjectException.hpp"
#include "beagle/RunTimeException.hpp"
#include "beagle/IfThenElseOp.hpp"
#include "beagle/MigrationRandomRingOp.hpp"
#include "beagle/MilestoneReadOp.hpp"
#include "beagle/MilestoneWriteOp.hpp"
#include "beagle/RegisterReadOp.hpp"
#include "beagle/SelectRandomOp.hpp"
#include "beagle/SelectRouletteOp.hpp"
#include "beagle/SelectTournamentOp.hpp"
#include "beagle/StatsCalcFitnessSimpleOp.hpp"
#include "beagle/StatsCalcFitnessMultiObjOp.hpp"
#include "beagle/TermMaxGenOp.hpp"
#include "beagle/TermMaxFitnessOp.hpp"
#include "beagle/TermMinFitnessOp.hpp"
#include "beagle/TermMaxEvalsOp.hpp"
#include "beagle/GenerationalOp.hpp"
#include "beagle/SteadyStateOp.hpp"
#include "beagle/MuCommaLambdaOp.hpp"
#include "beagle/MuPlusLambdaOp.hpp"
#include "beagle/NSGA2Op.hpp"
#include "beagle/NPGA2Op.hpp"
#include "beagle/ParetoFrontCalculateOp.hpp"

using namespace Beagle;


/*!
 *  \brief Construct an evolver by adding common operators in it.
 */
Evolver::Evolver()
{
  addOperator(new IfThenElseOp);
  addOperator(new MigrationRandomRingOp);
  addOperator(new MilestoneReadOp);
  addOperator(new MilestoneWriteOp);
  addOperator(new RegisterReadOp);
  addOperator(new SelectRandomOp);
  addOperator(new SelectRouletteOp);
  addOperator(new SelectTournamentOp);
  addOperator(new StatsCalcFitnessSimpleOp);
  addOperator(new StatsCalcFitnessMultiObjOp);
  addOperator(new TermMaxGenOp);
  addOperator(new TermMaxFitnessOp);
  addOperator(new TermMinFitnessOp);
  addOperator(new TermMaxEvalsOp);
  addOperator(new GenerationalOp);
  addOperator(new SteadyStateOp);
  addOperator(new MuCommaLambdaOp);
  addOperator(new MuPlusLambdaOp);
  addOperator(new NSGA2Op);
  addOperator(new NPGA2Op);
  addOperator(new ParetoFrontCalculateOp);
}


/*!
 *  \brief Add an operator in the bootstrap operator set.
 *  \param inName Name of operator to add to bootstrap operator set.
 *  \throw RunTimeException If named operator is not in operator map.
 */
void Evolver::addBootStrapOp(std::string inName)
{
  Map::iterator lOpIter = mOperatorMap.find(inName);
  if(lOpIter == mOperatorMap.end()) {
    std::ostringstream lOSS;
    lOSS << "Operator named \"" << inName << "\" is not in operator map!";
    throw Beagle_RunTimeExceptionM(lOSS.str());
  }
  Operator::Handle lOper = castHandleT<Operator>(lOpIter->second);
  mBootStrapSet.push_back(lOper->giveReference());
}


/*!
 *  \brief Add an operator in the main-loop operator set.
 *  \param inName Name of operator to add to main-loop operator set.
 *  \throw RunTimeException If named operator is not in operator map.
 */
void Evolver::addMainLoopOp(std::string inName)
{
  Map::iterator lOpIter = mOperatorMap.find(inName);
  if(lOpIter == mOperatorMap.end()) {
    std::ostringstream lOSS;
    lOSS << "Operator named \"" << inName << "\" is not in operator map!";
    throw Beagle_RunTimeExceptionM(lOSS.str());
  }
  Operator::Handle lOper = castHandleT<Operator>(lOpIter->second);
  mMainLoopSet.push_back(lOper->giveReference());
}


/*!
 *  \brief Add a new operator in the evolver.
 *  \param inOperator Operator to add.
 */
void Evolver::addOperator(Operator::Handle inOperator)
{
  Beagle_NonNullPointerAssertM(inOperator);
  mOperatorMap[inOperator->getName()] = inOperator;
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
  lEvolContext->setEvolverHandle(this);
  lEvolContext->setVivariumHandle(ioVivarium);
  lEvolContext->setDemeIndex(0);
  lEvolContext->setGeneration(0);
  lEvolContext->setContinueFlag(true);

  Beagle_LogTraceM(
    mSystemHandle->getLogger(),
    "evolver", "Beagle::Evolver",
    std::string("Vivarium resized to ")+uint2str(mPopSize->size())+" demes"
  );
  ioVivarium->resize(mPopSize->size());

  while( lEvolContext->getContinueFlag() ) {
    unsigned int lGeneration = lEvolContext->getGeneration();

    if(lGeneration == 0) {
      for(unsigned int i=lEvolContext->getDemeIndex(); i<ioVivarium->size(); i++) {
        lEvolContext->setDemeIndex(i);
        lEvolContext->setDemeHandle((*ioVivarium)[i]);

        Beagle_LogInfoM(
          mSystemHandle->getLogger(),
          "evolver", "Beagle::Evolver",
          std::string("Bootstrapping the ")+uint2ordinal(i+1)+
          std::string(" deme")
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
          std::string(" deme for generation ")+uint2str(lGeneration)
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
 *  \brief Return a constant handle to a named operator. Return a NULL handle if
 *    the named operator is not in the evolver.
 *  \param inName Name of the operator to get.
 *  \return Constant handle to the named operator.
 */
const Operator::Handle Evolver::getOperator(std::string inName) const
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
Operator::Handle Evolver::getOperator(std::string inName)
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
  // Get system handle.
  mSystemHandle = ioSystem;
  
  // Parse command-line.
  parseCommandLine(*ioSystem, ioArgc, ioArgv);
  
  // Logging message.
  Beagle_LogDetailedM(
    ioSystem->getLogger(),
    "evolver", "Beagle::Evolver",
    "Initializing evolver"
  );

  // Add configuration dumper parameter.
  if(ioSystem->getRegister().isRegistered("ec.conf.dump")) {
    mConfigDumper =
      castHandleT<ConfigurationDumper>(ioSystem->getRegister().getEntry("ec.conf.dump"));
  }
  else {
    mConfigDumper = new ConfigurationDumper(*ioSystem, *this, "");
    std::string lLongDescripDump = "Filename used to dump the configuration. ";
    lLongDescripDump += "A configuration dump means that a configuration file is ";
    lLongDescripDump += "written with the evolver (including the composing operators) ";
    lLongDescripDump += "and the register (including the registered parameters and their ";
    lLongDescripDump += "default values). No evolution is conducted on a configuration dump. ";
    lLongDescripDump += "An empty string means no dump.";
    Register::Description lFileDumperDescription(
      "Configuration dump filename",
      "String",
      "\"\"",
      lLongDescripDump
    );
    ioSystem->getRegister().addEntry("ec.conf.dump", mConfigDumper, lFileDumperDescription);
  }

  // Add configuration file name.
  if(ioSystem->getRegister().isRegistered("ec.conf.file")) {
    mFileName = castHandleT<String>(ioSystem->getRegister().getEntry("ec.conf.file"));
  }
  else {
    mFileName = new String("");
    std::string lLongDescripFN = "The name of a configuration file containing ";
    lLongDescripFN += "evolver and parameter values. A typical configuration file can ";
    lLongDescripFN += "be created with parameter \"ec.conf.dump\".";
    Register::Description lFileNameDescription(
      "Configuration filename",
      "String",
      "\"\"",
      lLongDescripFN
    );
    ioSystem->getRegister().addEntry("ec.conf.file", mFileName, lFileNameDescription);
  }

  // Add population size parameter
  if(ioSystem->getRegister().isRegistered("ec.pop.size")) {
    mPopSize = castHandleT<IntegerVector>(ioSystem->getRegister().getEntry("ec.pop.size"));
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
    ioSystem->getRegister().addEntry("ec.pop.size", mPopSize, lDescription);
  }
  
  // Initialize operators.
  initializeOperators(*ioSystem);
  
  // Initialize the system.
  ioSystem->initialize(ioArgc, ioArgv);

  // Calling system post-initialization hook.
  ioSystem->postInit();

  // Calling post-initialization hook of operators.
  postInitOperators(*ioSystem);
}


/*!
 *  \brief Initialize the evolver, its operators and the system.
 *  \param ioSystem Handle to the system of the evolution.
 *  \param inConfigFilename Filename containing configuration values.
 */
void Evolver::initialize(System::Handle ioSystem, std::string inConfigFilename)
{
  // Get system handle.
  mSystemHandle = ioSystem;
  
  // Reading evolver configuration, if any.
  if(inConfigFilename.empty() == false) readEvolverFile(inConfigFilename);
    
  // Logging message.
  Beagle_LogDetailedM(
    ioSystem->getLogger(),
    "evolver", "Beagle::Evolver",
    "Initializing evolver"
  );

  // Add configuration dumper parameter.
  if(ioSystem->getRegister().isRegistered("ec.conf.dump")) {
    mConfigDumper =
      castHandleT<ConfigurationDumper>(ioSystem->getRegister().getEntry("ec.conf.dump"));
  }
  else {
    mConfigDumper = new ConfigurationDumper(*ioSystem, *this, "");
    std::string lLongDescripDump = "Filename used to dump the configuration. ";
    lLongDescripDump += "A configuration dump means that a configuration file is ";
    lLongDescripDump += "written with the evolver (including the composing operators) ";
    lLongDescripDump += "and the register (including the registered parameters and their ";
    lLongDescripDump += "default values). No evolution is conducted on a configuration dump. ";
    lLongDescripDump += "An empty string means no dump.";
    Register::Description lFileDumperDescription(
      "Configuration dump filename",
      "String",
      "\"\"",
      lLongDescripDump
    );
    ioSystem->getRegister().addEntry("ec.conf.dump", mConfigDumper, lFileDumperDescription);
  }

  // Add configuration file name.
  if(ioSystem->getRegister().isRegistered("ec.conf.file")) {
    mFileName = castHandleT<String>(ioSystem->getRegister().getEntry("ec.conf.file"));
  }
  else {
    mFileName = new String(inConfigFilename);
    std::string lDefaultFileName = std::string("\"") + inConfigFilename + std::string("\"");
    std::string lLongDescripFN = "The name of a configuration file containing ";
    lLongDescripFN += "evolver and parameter values. A typical configuration file can ";
    lLongDescripFN += "be created with parameter \"ec.conf.dump\".";
    Register::Description lFileNameDescription(
      "Configuration filename",
      "String",
      lDefaultFileName,
      lLongDescripFN
    );
    ioSystem->getRegister().addEntry("ec.conf.file", mFileName, lFileNameDescription);
  }

  // Add population size parameter
  if(ioSystem->getRegister().isRegistered("ec.pop.size")) {
    mPopSize = castHandleT<IntegerVector>(ioSystem->getRegister().getEntry("ec.pop.size"));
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
    ioSystem->getRegister().addEntry("ec.pop.size", mPopSize, lDescription);
  }

  // Initialize operators.
  initializeOperators(*ioSystem);
  
  // Initialize the system.
  ioSystem->initialize(inConfigFilename);
  
  // Calling system post-initialization hook.
  ioSystem->postInit();

  // Calling post-initialization hook of operators.
  postInitOperators(*ioSystem);
}


/*!
 *  \brief Initialize operators of the evolver.
 *  \param ioSystem System to use for initialization.
 */
void Evolver::initializeOperators(System& ioSystem)
{
  Beagle_LogDetailedM(
    ioSystem.getLogger(),
    "evolver", "Beagle::Evolver",
    "Initializing operators"
  );
  for(unsigned int i=0; i<mBootStrapSet.size(); i++) {
    if(mBootStrapSet[i]->isInitialized() == false) {
      Beagle_LogTraceM(
        ioSystem.getLogger(),
        "evolver", "Beagle::Evolver",
        std::string("Initializing operator \"") + mBootStrapSet[i]->getName() + "\""
      );
      mBootStrapSet[i]->setInitialized();
      mBootStrapSet[i]->initialize(ioSystem);
    }
  }
  for(unsigned int j=0; j<mMainLoopSet.size(); j++) {
    if(mMainLoopSet[j]->isInitialized() == false) {
      Beagle_LogTraceM(
        ioSystem.getLogger(),
        "evolver", "Beagle::Evolver",
        std::string("Initializing operator \"") + mMainLoopSet[j]->getName() + "\""
      );
      mMainLoopSet[j]->setInitialized();
      mMainLoopSet[j]->initialize(ioSystem);
    }
  }
}


/*!
 *  \brief Read the evoler parameters from the command-line.
 *  \param ioSystem System to use to log messages.
 *  \param ioArgc Number of arguments on the command-line.
 *  \param ioArgv Arguments of the command-line.
 *  \throw Exception If something bad occured.
 */
void Evolver::parseCommandLine(System& ioSystem, int& ioArgc, char** ioArgv)
{
  std::string lMilestoneFilename;
  
  std::string lFileName = ioArgv[0];
  if(lFileName.size() > 4) {
    std::string lSuffix(lFileName.end()-4, lFileName.end());
    if(lSuffix == ".exe") lFileName.resize(lFileName.size()-4);
  }
  lFileName += ".conf";
  std::ifstream lDefaultIS(lFileName.c_str());
  bool lGoodFile = lDefaultIS.good();
  lDefaultIS.close();
  if(lGoodFile) readEvolverFile(lFileName);

  std::string::size_type lLTLibPos = lFileName.find(std::string(".libs/lt-"));
  if(lLTLibPos != std::string::npos) {
    std::string lFilenameNoLT(lFileName.begin(), lFileName.begin()+lLTLibPos);
    lFilenameNoLT.append(lFileName.begin()+lLTLibPos+9, lFileName.end());
    std::ifstream lDefaultISNoLT(lFilenameNoLT.c_str());
    bool lGoodFileNoLT = lDefaultISNoLT.good();
    lDefaultISNoLT.close();
    if(lGoodFileNoLT) readEvolverFile(lFilenameNoLT);
  }

  std::string::size_type lLTPos = lFileName.find(std::string("lt-"));
  if(lLTPos != std::string::npos) {
    std::string lFilenameNoLT(lFileName.begin(), lFileName.begin()+lLTPos);
    lFilenameNoLT.append(lFileName.begin()+lLTPos+3, lFileName.end());
    std::ifstream lDefaultISNoLT(lFilenameNoLT.c_str());
    bool lGoodFileNoLT = lDefaultISNoLT.good();
    lDefaultISNoLT.close();
    if(lGoodFileNoLT) readEvolverFile(lFilenameNoLT);
  }
  
  for(int i=1; i<ioArgc; i++) {
    char lPrefix[4] = "???";
    strncpy(lPrefix, ioArgv[i], 3);
    std::string lPrefixStr = lPrefix;
    if((lPrefixStr == "-OB") || (lPrefixStr == "-EC")) {
      std::string lArgument(ioArgv[i]+3);
      while(lArgument.empty() == false) {

        // Extract token from command-line. Tokens are separated by commas.
        std::string::size_type lComma = lArgument.find(',');
        std::string lToken;
        if(lComma != std::string::npos) {
          lToken.insert(lToken.begin(), lArgument.begin(), lArgument.begin()+lComma);
          std::string lTemp(lArgument.begin()+lComma+1, lArgument.end());
          lArgument = lTemp;
        }
        else {
          lToken = lArgument;
          lArgument.clear();
        }

        // Get tag value of expression.
        std::string::size_type lEqual = lToken.find('=');
        if(lEqual == std::string::npos) continue;
        std::string lTag(lToken.begin(), lToken.begin()+lEqual);

        // If parameter is a configuration file name, read evolver part of it.
        if(lTag == "ec.conf.file") {
          std::string lFilename(lToken.begin()+lEqual+1, lToken.end());
          readEvolverFile(lFilename);
        }
        else if(lTag == "ms.restart.file") {
          std::string lTmp(lToken.begin()+lEqual+1, lToken.end());
          lMilestoneFilename = lTmp;
        }
      }
    }
  }

  if(lMilestoneFilename.empty() == false) readEvolverFile(lMilestoneFilename);
}


/*!
 *  \brief Post initialize operators of the evolver.
 *  \param ioSystem System to use for post-initialization.
 */
void Evolver::postInitOperators(System& ioSystem)
{
  Beagle_LogDetailedM(
    ioSystem.getLogger(),
    "evolver", "Beagle::Evolver",
    "Calling operators post-initialization hook"
  );
  for(unsigned int i=0; i<mBootStrapSet.size(); i++) {
    if(mBootStrapSet[i]->isPostInitialized() == false) {
      Beagle_LogTraceM(
        ioSystem.getLogger(),
        "evolver", "Beagle::Evolver",
        std::string("Calling post-initialization hook of operator \"") +
        mBootStrapSet[i]->getName() + "\""
      );
      mBootStrapSet[i]->postInit(ioSystem);
      mBootStrapSet[i]->setPostInitialized();
    }
  }
  for(unsigned int j=0; j<mMainLoopSet.size(); j++) {
    if(mMainLoopSet[j]->isPostInitialized() == false) {
      Beagle_LogTraceM(
        ioSystem.getLogger(),
        "evolver", "Beagle::Evolver",
        std::string("Calling post-initialization hook of operator \"") +
        mMainLoopSet[j]->getName() + "\""
      );
      mMainLoopSet[j]->postInit(ioSystem);
      mMainLoopSet[j]->setPostInitialized();
    }
  }  
}


/*!
 *  \brief Read an evolver from an input stream.
 *  \param inNode XML node from which the evolver is read.
 *  \throw IOException If a reading error occurs.
 */
void Evolver::read(XMLNode::Handle& inNode)
{
  if((inNode->getType() != XMLNode::eTag) || (inNode->getTagName() != "Evolver"))
    throw Beagle_IOExceptionNodeM(*inNode, "tag <Evolver> expected!");

  for(XMLNode::Handle lChild=inNode->getFirstChild();
      lChild != NULL; lChild=lChild->getNextSibling()) {
    if(lChild->getType() == XMLNode::eTag) {
      if(lChild->getTagName() == "BootStrapSet") {
        mBootStrapSet.clear();
        for(XMLNode::Handle lChild2=lChild->getFirstChild();
           lChild2 != NULL; lChild2=lChild2->getNextSibling()) {
          if(lChild2->getType() == XMLNode::eTag) {
            addBootStrapOp(lChild2->getTagName());
            Operator::Handle lOp = castHandleT<Operator>(mBootStrapSet.back());
            lOp->readWithMap(lChild2, mOperatorMap);
          }
        }
      }
      else if(lChild->getTagName() == "MainLoopSet") {
        mMainLoopSet.clear();
        for(XMLNode::Handle lChild2=lChild->getFirstChild();
           lChild2 != NULL; lChild2=lChild2->getNextSibling()) {
          if(lChild2->getType() == XMLNode::eTag) {
            addMainLoopOp(lChild2->getTagName());
            Operator::Handle lOp = castHandleT<Operator>(mMainLoopSet.back());
            lOp->readWithMap(lChild2, mOperatorMap);
          }
        }
      }
    }   
  }
}


/*!
 *  \brief Read an evolver configuration from a file.
 *  \param inFilename Name of file from which the evolver is read.
 *  \throw IOException If a reading error occurs.
 */
void Evolver::readEvolverFile(std::string inFilename)
{
  std::ifstream lIFStream(inFilename.c_str());
  if(lIFStream.good() == false) {
    std::string lMessage = "The filename \"";
    lMessage += inFilename;
    lMessage += "\" doesn't refer to a valid configuration file!";
    throw Beagle_RunTimeExceptionM(lMessage);
  }
  Beagle_LogInfoM(
    mSystemHandle->getLogger(),
    "evolver", "Beagle::Evolver",
    std::string("Reading evolver from file named \"")+inFilename+"\""
  );
  XMLParser lParser;
  lParser.parse(lIFStream, inFilename.c_str());
  lIFStream.close();
  for(XMLNode::Handle lNode=lParser.getRootNode();
      lNode!=NULL; lNode=lNode->getNextSibling()) {
    if((lNode->getType() == XMLNode::eTag) && (lNode->getTagName() == "Beagle")) {
      for(XMLNode::Handle lChild = lNode->getFirstChild();
          lChild!=NULL; lChild=lChild->getNextSibling()) {
        if((lChild->getType()==XMLNode::eTag) && (lChild->getTagName()=="Evolver")) read(lChild);
      }
    }
  }
}


/*!
 *  \brief Remove an operator from the evolver.
 *  \param inName Name of the operator to remove.
 *  \return Operator removed.
 *  \throw Beagle::ObjectException If operator doesn't exist.
 */
Operator::Handle Evolver::removeOperator(std::string inName)
{
  Map::iterator lOpIter = mOperatorMap.find(inName);
  if(lOpIter == mOperatorMap.end()) {
    std::ostringstream lOSS;
    lOSS << "Operator named \"" << inName;
    lOSS << "\" doesn't exist in the evolver!";
    throw Beagle_ObjectExceptionM(lOSS.str());
  }
  Operator::Handle lOper = castHandleT<Operator>(lOpIter->second);
  mOperatorMap.erase(lOpIter);
  return lOper;
}


/*!
 *  \brief Write an evolver into an output stream.
 *  \param ioStreamer XML streamer in which the evolver is written.
 */
void Evolver::write(XMLStreamer& ioStreamer) const
{
  ioStreamer.openTag("Evolver");
  ioStreamer.openTag("BootStrapSet");
  for(Operator::Bag::size_type i=0; i<mBootStrapSet.size(); i++) {
    mBootStrapSet[i]->write(ioStreamer);
  }
  ioStreamer.closeTag();
  ioStreamer.openTag("MainLoopSet");
  for(Operator::Bag::size_type j=0; j<mMainLoopSet.size(); j++) {
    mMainLoopSet[j]->write(ioStreamer);
  }
  ioStreamer.closeTag();
  ioStreamer.closeTag();
}
