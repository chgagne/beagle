/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU Lesser General Public License as
 *  published by the Free Software Foundation, version 3 of the License.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU Lesser General Public License and GNU General Public License for
 *  more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License and GNU General Public License along with this library.
 *  If not, see <http://www.gnu.org/licenses/>.
 *
 *  Contact:
 *  Christian Gagne
 *  Laboratoire de vision et systemes numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec (Quebec), Canada  G1V 0A6
 *  https://christiangagne.net
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/GP/ModuleCompressOp.cpp
 *  \brief  Implementation of the class GP::ModuleCompressOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 *  \author Christian Gagne <cgagne@gmail.com>
 */

#include "Beagle/GP.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs the compression operator of evolutionary module acquisition.
 *  \param inName Name of the operator, used as its XML tag.
 */
GP::ModuleCompressOp::ModuleCompressOp(std::string inName) :
	Operator(inName)
{ }


/*!
 *  \brief Registers the parameters of the compression.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::Operator::registerParams(), then registers `gp.ema.modulename`
 *  (String, default MODULE), `gp.ema.maxmodules` (UInt, 25), `gp.ema.maxargs` (UInt,
 *  4) and `gp.ema.compresspb` (Float, 0.2), or takes the existing entries; see the
 *  class description.
 */
void GP::ModuleCompressOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Beagle::Operator::registerParams(ioSystem);
	{
		Register::Description lDescription(
			"Module primitive name for EMA",
			"String",
			"MODULE",
			"Name of the GP primitive to use as module reference in the GP trees");
		mModulePrimitName = castHandleT<String>(
			ioSystem.getRegister().insertEntry("gp.ema.modulename", new String("MODULE"), lDescription));
	}
	{
		Register::Description lDescription(
			"Maximum allowed modules",
			"UInt",
			"25",
			"Maximum number of allowed modules for evolutionary module acquisition");
		mMaxModulesVectorSize = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("gp.ema.maxmodules", new UInt(25), lDescription));
	}
	{
		Register::Description lDescription(
			"Max. number of module arguments",
			"UInt",
			"4",
			"Maximum number of allowed arguments to each module for evolutionary module acquisition");
		mMaxModulesArgs = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("gp.ema.maxargs", new UInt(4), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Probability of an individual being compressed. Compression randomly selects a ";
		lOSS << "subtree, creates a module from it and replaces the subtree by a call to ";
		lOSS << "the module.";
		Register::Description lDescription(
			"Probability of an individual being compressed",
			"Float",
			"0.2",
			lOSS.str());
		mCompressProba = castHandleT<Float>(
			ioSystem.getRegister().insertEntry("gp.ema.compresspb", new Float(0.2f), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Empties the slots of the modules that no individual calls.
 *  \param ioVivarium Vivarium whose individuals are searched for module calls.
 *  \param ioContext Evolutionary context; gives the module vector.
 *  \throw Beagle::RunTimeException If the system has no `GP-ModuleVector`
 *    component.
 *
 *  Marks as used every module named by a node of a tree whose primitive is named
 *  `gp.ema.modulename`, in the individuals of every deme, of every deme's hall of
 *  fame and of the vivarium's hall of fame; NULL demes, individuals and trees are
 *  skipped. The slots of the other modules are set to NULL. The vector keeps its
 *  size, so the indices of the modules in use do not change; operate() refills the
 *  empty slots first.
 */
void GP::ModuleCompressOp::cleanup(Vivarium& ioVivarium, GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	ModuleVectorComponent::Handle lModuleVectorComponent =
		castHandleT<ModuleVectorComponent>(ioContext.getSystem().getComponent("GP-ModuleVector"));
	if(lModuleVectorComponent == NULL) {
		throw Beagle_RunTimeExceptionM(std::string("GP system is not configured with a module vector. ") +
		                               std::string("Consider adding a GP::ModuleVectorComponent object to the system."));
	}

	// Loop over the population and hall-of-fames for unused modules.
	const std::string lModuleName = mModulePrimitName->getWrappedValue();
	std::vector<bool> lModuleUtilization(lModuleVectorComponent->size(), false);
	for(unsigned int i = 0; i < ioVivarium.size(); ++i) {
		if(ioVivarium[i] == NULL) continue;
		Deme& lDeme = *ioVivarium[i];
		for(unsigned int j = 0; j < lDeme.size(); ++j) {
			if(lDeme[j] == NULL) continue;
			GP::Individual& lIndividual = castObjectT<GP::Individual&>(*lDeme[j]);
			for(unsigned int k = 0; k < lIndividual.size(); ++k) {
				if(lIndividual[k] == NULL) continue;
				GP::Tree& lTree = *lIndividual[k];
				for(unsigned int l = 0; l < lTree.size(); ++l) {
					if(lTree[l].mPrimitive->getName() == lModuleName) {
						GP::Module::Handle lModule = castHandleT<GP::Module>(lTree[l].mPrimitive);
						lModuleUtilization[lModule->getIndex()] = true;
					}
				}
			}
		}
		HallOfFame::Handle lHoFDeme = lDeme.getHallOfFame();
		if(lHoFDeme != NULL) {
			for(unsigned int j = 0; j < lHoFDeme->size(); ++j) {
				if((*lHoFDeme)[j].mIndividual == NULL) continue;
				GP::Individual& lIndividual = castObjectT<GP::Individual&>(*(*lHoFDeme)[j].mIndividual);
				for(unsigned int k = 0; k < lIndividual.size(); ++k) {
					if(lIndividual[k] == NULL) continue;
					GP::Tree& lTree = *lIndividual[k];
					for(unsigned int l = 0; l < lTree.size(); ++l) {
						if(lTree[l].mPrimitive->getName() == lModuleName) {
							GP::Module::Handle lModule = castHandleT<GP::Module>(lTree[l].mPrimitive);
							lModuleUtilization[lModule->getIndex()] = true;
						}
					}
				}
			}
		}
	}

	HallOfFame::Handle lHoFViva = ioVivarium.getHallOfFame();
	if(lHoFViva != NULL) {
		for(unsigned int j = 0; j < lHoFViva->size(); ++j) {
			if((*lHoFViva)[j].mIndividual == NULL) continue;
			GP::Individual& lIndividual = castObjectT<GP::Individual&>(*(*lHoFViva)[j].mIndividual);
			for(unsigned int k = 0; k < lIndividual.size(); ++k) {
				if(lIndividual[k] == NULL) continue;
				GP::Tree& lTree = *lIndividual[k];
				for(unsigned int l = 0; l < lTree.size(); ++l) {
					if(lTree[l].mPrimitive->getName() == lModuleName) {
						GP::Module::Handle lModule = castHandleT<GP::Module>(lTree[l].mPrimitive);
						lModuleUtilization[lModule->getIndex()] = true;
					}
				}
			}
		}
	}

	// Remove unused modules from module vector.
	for(unsigned int i = 0; i < lModuleUtilization.size(); ++i) {
		if(lModuleUtilization[i] == false) (*lModuleVectorComponent)[i] = NULL;
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Makes a module of a random subtree of a tree.
 *  \param inModuleIndex Slot of the module vector that receives the new module;
 *    it must exist.
 *  \param ioTree Tree to compress; the chosen subtree is replaced by a module call.
 *  \param ioContext Evolutionary context; gives the system's randomizer, factory and
 *    module vector, and the tree's primitive set.
 *  \return True if a module was made, false if the tree has no candidate subtree
 *    (a node with children and no module call below it); the slot is then left
 *    as it was.
 *  \throw Beagle::RunTimeException If the system has no `GP-ModuleVector`
 *    component, or if the tree's primitive set has no primitive named
 *    `gp.ema.modulename` or no argument primitive with the module primitive's
 *    argument name.
 *
 *  Draws the subtree and its argument points as the class description explains,
 *  stores the module tree in slot \p inModuleIndex (with the tree's primitive set
 *  index and the number of arguments drawn), and replaces the subtree in \p ioTree
 *  by an invoker made by Beagle::GP::Module::generateInvoker(), followed by the
 *  argument subtrees. The two trees are allocated with the factory's `Genotype`
 *  concept.
 */
bool GP::ModuleCompressOp::compress(unsigned int inModuleIndex,
                                    GP::Tree&    ioTree,
                                    GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();

	// Get candidates for compression.
	std::vector<unsigned int> lCandidates;
	listCompressionCandidates(lCandidates, 0, ioTree);
	if(lCandidates.size() == 0) return false;

	// Log tree before compression.
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Tree before compression");
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		ioTree);

	// Select the node to be the module and its argument.
	const unsigned int lNodeToCompress =
		lCandidates[ioContext.getSystem().getRandomizer().rollInteger(0, lCandidates.size() - 1)];
	std::set<unsigned int, std::less<unsigned int>> lSelectedArgs;
	const unsigned int                              lNodeToCompressSubTreeSize = ioTree[lNodeToCompress].mSubTreeSize;
	std::list<unsigned int>                         lPossibleArgs;
	for(unsigned int i = 1; i < lNodeToCompressSubTreeSize; ++i) {
		lPossibleArgs.push_back(lNodeToCompress + i);
	}
	unsigned int       lNbPossibleArgs = (lNodeToCompressSubTreeSize - 1);
	const unsigned int lNbArgs =
		ioContext.getSystem().getRandomizer().rollInteger(1, mMaxModulesArgs->getWrappedValue());
	for(unsigned int i = 0; (i < lNbArgs) && (lNbPossibleArgs > 0); ++i) {
		const unsigned int lRNDValue =
			ioContext.getSystem().getRandomizer().rollInteger(0, (lNbPossibleArgs - 1));
		unsigned int lArgIndex = 0;
		unsigned int lCounter = 0;
		for(std::list<unsigned int>::iterator lIter = lPossibleArgs.begin();
		    lIter != lPossibleArgs.end(); ++lIter) {
			if(lCounter++ == lRNDValue) {
				lArgIndex = *lIter;
				break;
			}
		}
		lSelectedArgs.insert(lArgIndex);
		const unsigned int lArgSubTreeSize = ioTree[lArgIndex].mSubTreeSize;
		for(std::list<unsigned int>::iterator lIter = lPossibleArgs.begin();
		    lIter != lPossibleArgs.end();) {
			// Nodes that are parents to the selected argument, remove only direct parents.
			if((*lIter) < lArgIndex) {
				if(((*lIter) + ioTree[*lIter].mSubTreeSize) > lArgIndex) {
					std::list<unsigned int>::iterator lEraseIter = lIter;
					++lIter;
					lPossibleArgs.erase(lEraseIter);
					--lNbPossibleArgs;
				} else
					++lIter;
			}
			// Remove selected argument and nodes in its subtree.
			else if((*lIter) < (lArgIndex + lArgSubTreeSize)) {
				std::list<unsigned int>::iterator lEraseIter = lIter;
				++lIter;
				lPossibleArgs.erase(lEraseIter);
				--lNbPossibleArgs;
			}
			// We are over last node of the selected argument subtree, we can stop iterating.
			else
				break;
		}
	}
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Compressing the subtree of the ") + uint2ordinal(lNodeToCompress + 1) +
			std::string(" node of tree as the  ") + uint2ordinal(inModuleIndex + 1) +
			std::string(" module"));

	const Factory&          lFactory = ioContext.getSystem().getFactory();
	GP::Tree::Alloc::Handle lTreeAlloc =
		castHandleT<GP::Tree::Alloc>(lFactory.getConceptAllocator("Genotype"));

	// Create the module.
	ModuleVectorComponent::Handle lModuleVectorComponent =
		castHandleT<ModuleVectorComponent>(ioContext.getSystem().getComponent("GP-ModuleVector"));
	if(lModuleVectorComponent == NULL) {
		throw Beagle_RunTimeExceptionM(std::string("GP system is not configured with a module vector. ") +
		                               std::string("Consider adding a GP::ModuleVectorComponent object to the system."));
	}
	(*lModuleVectorComponent)[inModuleIndex] =
		castHandleT<GP::Tree>(lTreeAlloc->allocate());
	GP::Tree& lModule = *(*lModuleVectorComponent)[inModuleIndex];
	lModule.setPrimitiveSetIndex(ioTree.getPrimitiveSetIndex());
	const unsigned int lNbArgsSelected = lSelectedArgs.size();
	lModule.setNumberArguments(lNbArgsSelected);

	// Get a reference to the module and argument primitives.
	GP::PrimitiveSet&  lPrimitSet = ioTree.getPrimitiveSet(ioContext);
	GP::Module::Handle lModPrimit =
		castHandleT<GP::Module>(lPrimitSet.getPrimitiveByName(mModulePrimitName->getWrappedValue()));
	if(lModPrimit == NULL) {
		std::ostringstream lOSS;
		lOSS << "Used primitive set of actual tree (index: " << ioTree.getPrimitiveSetIndex();
		lOSS << ") doesn't have a module primitive of name '" << mModulePrimitName->getWrappedValue();
		lOSS << "', as specified in parameter 'gp.ema.modulename'.";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	GP::Argument::Handle lArgPrimit =
		castHandleT<GP::Argument>(lPrimitSet.getPrimitiveByName(lModPrimit->getArgsName()));
	if(lArgPrimit == NULL) {
		std::ostringstream lOSS;
		lOSS << "Used primitive set of actual tree (index: " << ioTree.getPrimitiveSetIndex();
		lOSS << ") doesn't have a argument primitive of name '" << lModPrimit->getArgsName();
		lOSS << "', as specified by the module primitive '" << lModPrimit->getName();
		lOSS << "'.";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}

	// Create new compressed tree and module tree.
	GP::Tree::Handle lNewTree =
		castHandleT<GP::Tree>(lTreeAlloc->allocate());
	Primitive::Handle lNewModPrimit = lModPrimit->generateInvoker(inModuleIndex,
	                                                              lModPrimit->getName(),
	                                                              lModPrimit->getArgsName(),
	                                                              ioContext);
	lNewTree->push_back(GP::Node(lNewModPrimit));
	unsigned int lArgIndex = 0;
	for(unsigned int i = 0; i < lNodeToCompressSubTreeSize; ++i) {
		const unsigned int lChildIndex = i + lNodeToCompress;
		if(lSelectedArgs.find(lChildIndex) == lSelectedArgs.end())
			lModule.push_back(ioTree[lChildIndex]);
		else {
			lModule.push_back(GP::Node(lArgPrimit->generateArgument(lArgIndex++)));
			const unsigned int lLastSubTreeIndex = i + ioTree[lChildIndex].mSubTreeSize;
			while(i < lLastSubTreeIndex) {
				lNewTree->push_back(ioTree[lNodeToCompress + i]);
				if((i + 1) == lLastSubTreeIndex)
					break;
				else
					++i;
			}
			Beagle_AssertM(i < lNodeToCompressSubTreeSize);
		}
	}
	Beagle_AssertM(lArgIndex == lNbArgsSelected);
	lModule.fixSubTreeSize();
	ioTree.erase(ioTree.begin() + lNodeToCompress,
	             ioTree.begin() + lNodeToCompress + lNodeToCompressSubTreeSize);
	ioTree.insert(ioTree.begin() + lNodeToCompress, lNewTree->begin(), lNewTree->end());
	ioTree.fixSubTreeSize();

	// Log the module and compressed tree generated.
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"New module generated");
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		lModule);
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Tree after compression");
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		ioTree);

	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Lists, in a subtree, the nodes that can become a module.
 *  \param outCandidates Receives the indices of the candidates, appended in
 *    postfix order (children before their parent); it is not cleared.
 *  \param inNodeIndex Index of the root of the subtree to search.
 *  \param inTree Tree searched.
 *  \return True if the subtree holds a module call (a node whose primitive is named
 *    `gp.ema.modulename`), its root included.
 *
 *  Recurses on the children of \p inNodeIndex, found by skipping subtrees (see
 *  Beagle::GP::Tree). A node is a candidate if it has at least one child and its
 *  subtree holds no module call.
 */
bool GP::ModuleCompressOp::listCompressionCandidates(
	std::vector<unsigned int>& outCandidates,
	unsigned int               inNodeIndex,
	const GP::Tree&            inTree) const
{
	Beagle_StackTraceBeginM();
	const unsigned int lNbArgs = inTree[inNodeIndex].mPrimitive->getNumberArguments();
	bool               lModulesInSubTrees =
		(inTree[inNodeIndex].mPrimitive->getName() == mModulePrimitName->getWrappedValue());
	unsigned int lChildIndex = inNodeIndex + 1;
	for(unsigned int i = 0; i < lNbArgs; ++i) {
		if(listCompressionCandidates(outCandidates, lChildIndex, inTree)) lModulesInSubTrees = true;
		lChildIndex += inTree[lChildIndex].mSubTreeSize;
	}
	if((lNbArgs > 0) && (lModulesInSubTrees == false)) outCandidates.push_back(inNodeIndex);
	return lModulesInSubTrees;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Compresses individuals of a deme into new modules.
 *  \param ioDeme Deme whose individuals may be compressed.
 *  \param ioContext Evolutionary context; must be a Beagle::GP::Context. Its
 *    individual and genotype are set to each compressed individual and tree, and
 *    restored at the end.
 *  \throw Beagle::ValidationException If `gp.ema.maxargs` is 0 (and
 *    `gp.ema.compresspb` is not).
 *  \throw Beagle::RunTimeException If the system has no `GP-ModuleVector`
 *    component.
 *
 *  Follows the steps of the class description: cleanup() on the first deme,
 *  then, in a random order of the individuals, one compression with probability
 *  `gp.ema.compresspb` while a module slot is free. A slot reserved for an
 *  individual that is skipped (no node, a chosen tree of fewer than two nodes) or
 *  that compress() cannot compress is given back for the next individual. The
 *  module vector is logged at the debug level at the end.
 */
void GP::ModuleCompressOp::operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	GP::Context& lGPContext = castObjectT<GP::Context&>(ioContext);

	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("Creating modules of the ") +
			uint2ordinal(ioContext.getDemeIndex() + 1) + " deme");
	if(mCompressProba->getWrappedValue() == 0.0) return;
	Beagle_ValidateParameterM(mMaxModulesArgs->getWrappedValue() > 0, "gp.ema.maxargs", ">0");

	// Cleaning up module vector once at each generation.
	if(ioContext.getDemeIndex() == 0) {
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			std::string("Cleaning up the module vector component of unused modules before ") +
				std::string("apply compression"));
		cleanup(lGPContext.getVivarium(), lGPContext);
	}

	const float lCompressPb = mCompressProba->getWrappedValue();
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Creating modules with probability ") +
			dbl2str(lCompressPb));

	// Generate list of available modules.
	ModuleVectorComponent::Handle lModuleVectorComponent =
		castHandleT<ModuleVectorComponent>(ioContext.getSystem().getComponent("GP-ModuleVector"));
	if(lModuleVectorComponent == NULL) {
		throw Beagle_RunTimeExceptionM(std::string("GP system is not configured with a module vector. ") +
		                               std::string("Consider adding a GP::ModuleVectorComponent object to the system."));
	}
	std::vector<unsigned int> lEmptyModules;
	for(unsigned int i = lModuleVectorComponent->size(); i > 0; --i) {
		if((*lModuleVectorComponent)[i - 1] == NULL) lEmptyModules.push_back(i - 1);
	}
	const unsigned int lMaxModuleVecSize = mMaxModulesVectorSize->getWrappedValue();
	if(lEmptyModules.empty() && (lModuleVectorComponent->size() >= lMaxModuleVecSize)) return;

	GP::Individual::Handle lOldIndividualHandle = lGPContext.getIndividualHandle();
	unsigned int           lOldIndividualIndex = lGPContext.getIndividualIndex();
	GP::Tree::Handle       lOldGenotypeHandle = lGPContext.getGenotypeHandle();
	unsigned int           lOldGenotypeIndex = lGPContext.getGenotypeIndex();

	// Apply compression operation
	std::vector<unsigned int> lIndivIndex(ioDeme.size());
	for(unsigned int i = 0; i < lIndivIndex.size(); ++i) lIndivIndex[i] = i;
	Beagle::randomShuffle(lIndivIndex.begin(), lIndivIndex.end(), ioContext.getSystem().getRandomizer());
	for(unsigned int i = 0; i < lIndivIndex.size(); ++i) {
		if(lEmptyModules.empty() && (lModuleVectorComponent->size() >= lMaxModuleVecSize)) break;
		if(ioContext.getSystem().getRandomizer().rollUniform() <= lCompressPb) {
			unsigned int lNewModIndex = 0;
			if(lEmptyModules.empty()) {
				if(lModuleVectorComponent->size() >= lMaxModuleVecSize) break;
				lNewModIndex = lModuleVectorComponent->size();
				lModuleVectorComponent->add(NULL);
			} else {
				lNewModIndex = lEmptyModules.back();
				lEmptyModules.pop_back();
			}
			unsigned int    lNbNodesIndiv = 0;
			GP::Individual& lCompressedIndiv =
				castObjectT<GP::Individual&>(*ioDeme[lIndivIndex[i]]);
			for(unsigned int j = 0; j < lCompressedIndiv.size(); ++j) {
				lNbNodesIndiv += lCompressedIndiv[j]->size();
			}
			// Give the reserved module slot back when the individual is skipped.
			if(lNbNodesIndiv == 0) {
				lEmptyModules.push_back(lNewModIndex);
				continue;
			}
			unsigned int lNodeIndex =
				lGPContext.getSystem().getRandomizer().rollInteger(0, (lNbNodesIndiv - 1));
			unsigned int lTreeIndex = 0;
			for(; lNodeIndex >= lCompressedIndiv[lTreeIndex]->size(); ++lTreeIndex) {
				lNodeIndex -= lCompressedIndiv[lTreeIndex]->size();
			}
			Beagle_AssertM(lTreeIndex < lCompressedIndiv.size());
			if(lCompressedIndiv[lTreeIndex]->size() < 2) {
				lEmptyModules.push_back(lNewModIndex);
				continue;
			}
			lGPContext.setGenotypeHandle(lCompressedIndiv[lTreeIndex]);
			lGPContext.setGenotypeIndex(lTreeIndex);
			lGPContext.setIndividualHandle(castHandleT<GP::Individual>(ioDeme[lIndivIndex[i]]));
			lGPContext.setIndividualIndex(lIndivIndex[i]);
			bool lCompressCompleted = compress(lNewModIndex, *lCompressedIndiv[lTreeIndex], lGPContext);
			if(lCompressCompleted == false) lEmptyModules.push_back(lNewModIndex);
		}
	}

	lGPContext.setGenotypeHandle(lOldGenotypeHandle);
	lGPContext.setGenotypeIndex(lOldGenotypeIndex);
	lGPContext.setIndividualHandle(lOldIndividualHandle);
	lGPContext.setIndividualIndex(lOldIndividualIndex);

	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		*(ioContext.getSystem().getComponent("GP-ModuleVector")));
	Beagle_StackTraceEndM();
}
