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
 *  \file   Beagle/GP/ModuleExpandOp.cpp
 *  \brief  Implementation of the class GP::ModuleExpandOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 *  \author Christian Gagne <cgagne@gmail.com>
 */

#include "Beagle/GP.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs the expansion operator of evolutionary module acquisition.
 *  \param inName Name of the operator, used as its XML tag.
 */
GP::ModuleExpandOp::ModuleExpandOp(std::string inName) :
	Operator(inName)
{ }


/*!
 *  \brief Registers the parameters of the expansion.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::Operator::registerParams(), then registers `gp.ema.modulename`
 *  (String, default MODULE) and `gp.ema.expandpb` (Float, 0.2), or takes the
 *  existing entries.
 */
void GP::ModuleExpandOp::registerParams(Beagle::System& ioSystem)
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
		std::ostringstream lOSS;
		lOSS << "Probability of each module call being expanded. Expansion replaces the ";
		lOSS << "call by the module's tree, with the call's arguments in place of the ";
		lOSS << "module's arguments.";
		Register::Description lDescription(
			"Probability of a module call being expanded",
			"Float",
			"0.2",
			lOSS.str());
		mExpandProba = castHandleT<Float>(
			ioSystem.getRegister().insertEntry("gp.ema.expandpb", new Float(0.2f), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces one module call of a tree by the body of the module.
 *  \param inNodeToExpand Index of the call in \p ioTree; its primitive must be a
 *    Beagle::GP::Module.
 *  \param ioTree Tree changed in place.
 *  \param ioContext Evolutionary context; its genotype must be \p ioTree. Its call
 *    stack is set to the path to the call (Beagle::GP::Tree::setContextToNode())
 *    and left so.
 *  \throw Beagle::RunTimeException If the system has no `GP-ModuleVector`
 *    component, or the call's slot holds no module.
 *
 *  Copies the module's nodes, each `ARG` node (a node whose primitive has the
 *  module's argument name) replaced by the subtree of the matching child of the
 *  call, found with Beagle::GP::Primitive::getChildrenNodeIndex(); see the class
 *  description. An argument used several times in the module gets as many copies.
 *  The module must be in its slot, which holds as long as cleanup() empties only
 *  the slots that no tree calls.
 */
void GP::ModuleExpandOp::expand(unsigned int inNodeToExpand,
                                GP::Tree&    ioTree,
                                GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	// Log tree before expansion.
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Tree before expansion");
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		ioTree);

	// Get the module index and reference.
	Module::Handle lModuleInstance = castHandleT<Module>(ioTree[inNodeToExpand].mPrimitive);
	unsigned int   lModuleIndex = lModuleInstance->getIndex();
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Expanding ") + uint2ordinal(lModuleIndex + 1) +
			std::string(" module (called from ") + uint2ordinal(inNodeToExpand + 1) +
			std::string(" node of the tree)"));
	ModuleVectorComponent::Handle lModuleVectorComponent =
		castHandleT<ModuleVectorComponent>(ioContext.getSystem().getComponent("GP-ModuleVector"));
	if(lModuleVectorComponent == NULL) {
		throw Beagle_RunTimeExceptionM(std::string("GP system is not configured with a module vector. ") +
		                               std::string("Consider adding a GP::ModuleVectorComponent object to the system."));
	}
	if((lModuleIndex >= lModuleVectorComponent->size()) || ((*lModuleVectorComponent)[lModuleIndex] == NULL)) {
		throw Beagle_RunTimeExceptionM(std::string("Could not expand the call to module ") + uint2str(lModuleIndex) +
		                               ": no module in slot " + uint2str(lModuleIndex) + " of the module vector");
	}
	Beagle::GP::Tree::Handle lModule = (*lModuleVectorComponent)[lModuleIndex];
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		*lModule);

	// Generate new tree.
	const Factory&          lFactory = ioContext.getSystem().getFactory();
	GP::Tree::Alloc::Handle lTreeAlloc =
		castHandleT<GP::Tree::Alloc>(lFactory.getConceptAllocator("Genotype"));
	GP::Tree::Handle lNewTree = castHandleT<GP::Tree>(lTreeAlloc->allocate());
	std::string      lArgName = lModuleInstance->getArgsName();
	ioTree.setContextToNode(inNodeToExpand, ioContext);
	for(unsigned int i = 0; i < lModule->size(); ++i) {
		if((*lModule)[i].mPrimitive->getName() != lArgName) {
			lNewTree->push_back(GP::Node((*lModule)[i].mPrimitive));
		} else {
			GP::Argument::Handle lArg = castHandleT<GP::Argument>((*lModule)[i].mPrimitive);
			const unsigned int   lChildIndex =
				ioTree[inNodeToExpand].mPrimitive->getChildrenNodeIndex(lArg->getIndex(), ioContext);
			lNewTree->insert(lNewTree->end(), ioTree.begin() + lChildIndex,
			                 ioTree.begin() + lChildIndex + ioTree[lChildIndex].mSubTreeSize);
		}
	}
	ioTree.erase(ioTree.begin() + inNodeToExpand,
	             ioTree.begin() + inNodeToExpand + ioTree[inNodeToExpand].mSubTreeSize);
	ioTree.insert(ioTree.begin() + inNodeToExpand, lNewTree->begin(), lNewTree->end());
	ioTree.fixSubTreeSize();

	// Log results.
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Tree after expansion");
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		ioTree);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Expands module calls in the trees of a deme.
 *  \param ioDeme Deme whose trees are scanned.
 *  \param ioContext Evolutionary context; must be a Beagle::GP::Context. Its
 *    individual and genotype are set for each expansion and restored at the end.
 *
 *  Draws once per module call, in the order of the individuals, trees and nodes,
 *  and expands the call with probability `gp.ema.expandpb` (see the class
 *  description). Does nothing when that probability is 0. The module vector is
 *  logged at the debug level at the end.
 */
void GP::ModuleExpandOp::operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("Expanding modules of the ") +
			uint2ordinal(ioContext.getDemeIndex() + 1) + " deme");
	if(mExpandProba->getWrappedValue() == 0.0) return;

	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Expanding modules with probability ") +
			dbl2str(mExpandProba->getWrappedValue()));

	GP::Context&           lGPContext = castObjectT<GP::Context&>(ioContext);
	GP::Individual::Handle lOldIndividualHandle = lGPContext.getIndividualHandle();
	unsigned int           lOldIndividualIndex = lGPContext.getIndividualIndex();
	GP::Tree::Handle       lOldGenotypeHandle = lGPContext.getGenotypeHandle();
	unsigned int           lOldGenotypeIndex = lGPContext.getGenotypeIndex();
	const std::string      lModuleName = mModulePrimitName->getWrappedValue();
	for(unsigned int i = 0; i < ioDeme.size(); i++) {
		for(unsigned int j = 0; j < ioDeme[i]->size(); ++j) {
			GP::Tree& lTree = castObjectT<GP::Tree&>(*(*ioDeme[i])[j]);
			for(unsigned int k = 0; k < lTree.size(); ++k) {
				if(lTree[k].mPrimitive->getName() == lModuleName) {
					if(ioContext.getSystem().getRandomizer().rollUniform() <= mExpandProba->getWrappedValue()) {
						lGPContext.setIndividualHandle(castHandleT<GP::Individual>(ioDeme[i]));
						lGPContext.setIndividualIndex(i);
						lGPContext.setGenotypeHandle(castHandleT<GP::Tree>((*ioDeme[i])[j]));
						lGPContext.setGenotypeIndex(j);
						Beagle_LogVerboseM(
							ioContext.getSystem().getLogger(),
							std::string("Expanding the ") + uint2ordinal(i + 1) + " individual");
						expand(k, lTree, lGPContext);
					}
				}
			}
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
