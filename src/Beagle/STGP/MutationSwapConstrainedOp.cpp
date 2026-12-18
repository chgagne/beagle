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
 *  https://github.com/chgagne/beagle
 *
 */

/*!
 *  \file   Beagle/STGP/MutationSwapConstrainedOp.cpp
 *  \brief  Source code of class STGP::MutationSwapConstrainedOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/STGP.hpp"

#include <algorithm>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs a constrained swap (point) mutation operator.
 *  \param inMutationPbName Register key of the mutation probability; the XML
 *    attribute `mutationpb` can change it.
 *  \param inDistribPbName Register key of the probability that the mutated node
 *    is a branch; the XML attribute `distrpb` can change it.
 *  \param inName Name of the operator, used as its XML tag.
 */
STGP::MutationSwapConstrainedOp::MutationSwapConstrainedOp(std::string inMutationPbName,
                                                           std::string inDistribPbName,
                                                           std::string inName) :
	GP::MutationSwapOp(inMutationPbName, inDistribPbName, inName)
{ }


/*!
 *  \brief Registers `gp.try` and the parameters of the base classes.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::GP::MutationSwapOp::registerParams(), then registers `gp.try`
 *  (UInt, default 2), or takes the existing entry if another operator registered
 *  it first.
 */
void STGP::MutationSwapConstrainedOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	MutationSwapOp::registerParams(ioSystem);
	std::ostringstream lOSS;
	lOSS << "Maximum number of attempts to modify a GP tree in a genetic ";
	lOSS << "operation. As there is topological constraints on GP trees (i.e. tree ";
	lOSS << "depth limit), it is often necessary to try a genetic operation several times.";
	Register::Description lDescription(
		"Max number of attempts",
		"UInt",
		"2",
		lOSS.str());
	mNumberAttempts = castHandleT<UInt>(
		ioSystem.getRegister().insertEntry("gp.try", new UInt(2), lDescription));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces the primitive of one node of a GP individual by another valid
 *    primitive of the same arity.
 *  \param ioIndividual Individual to mutate, a Beagle::GP::Individual; modified
 *    in place.
 *  \param ioContext Context, a Beagle::GP::Context whose individual is
 *    \p ioIndividual; its randomizer makes the draws. Its genotype handle and
 *    index are restored; its call stack is left on the path to the mutated node.
 *  \return True if a valid primitive was put at the node (possibly the original
 *    one); false if the individual has no node, if the chosen tree is empty, or
 *    if no primitive drawn was valid, in which cases the individual is unchanged.
 *
 *  Follows the algorithm of the class description.
 */
bool STGP::MutationSwapConstrainedOp::mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	GP::Individual& lIndividual = castObjectT<GP::Individual&>(ioIndividual);
	GP::Context&    lContext = castObjectT<GP::Context&>(ioContext);
	double          lDistrProba = mDistributionProba->getWrappedValue();
	unsigned int    lNumberAttempts = mNumberAttempts->getWrappedValue();
	bool            lMutationDone = false;

	unsigned int lNbNodes = 0;
	for(unsigned int i = 0; i < lIndividual.size(); i++) lNbNodes += lIndividual[i]->size();
	if(lNbNodes == 0) return false;
	unsigned int lChoosenNode = lContext.getSystem().getRandomizer().rollInteger(0, lNbNodes - 1);
	unsigned int lChoosenTree = 0;
	for(; (lChoosenTree + 1) < lIndividual.size(); lChoosenTree++) {
		if(lChoosenNode < lIndividual[lChoosenTree]->size())
			break;
		else
			lChoosenNode -= lIndividual[lChoosenTree]->size();
	}
	GP::Tree& lTree = *lIndividual[lChoosenTree];
	if(lTree.size() == 0) return false;

	GP::Tree::Handle lOldTreeHandle = lContext.getGenotypeHandle();
	unsigned int     lOldTreeIndex = lContext.getGenotypeIndex();
	lContext.setGenotypeHandle(lIndividual[lChoosenTree]);
	lContext.setGenotypeIndex(lChoosenTree);

	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Individual before constrained GP tree swap mutation");
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		ioIndividual);

	if(lTree.size() > 1) {
		bool lTypeNode = (lContext.getSystem().getRandomizer().rollUniform(0., 1.) < lDistrProba);
		while((lTree[lChoosenNode].mPrimitive->getNumberArguments() != 0) != lTypeNode) {
			lChoosenNode = lContext.getSystem().getRandomizer().rollInteger(0, lTree.size() - 1);
		}
	}
	GP::Primitive::Handle lOriginalPrimitive = lTree[lChoosenNode].mPrimitive;

	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Trying to constrained GP tree swap mutate the ") + uint2ordinal(lChoosenNode + 1) +
			std::string(" node (primitive: '") + lOriginalPrimitive->getName() +
			std::string("' nb args: ") + uint2str(lOriginalPrimitive->getNumberArguments()) +
			std::string(") of the ") + uint2ordinal(lChoosenTree + 1) + std::string(" tree"));

	GP::PrimitiveSet& lPrimitiveSet = lTree.getPrimitiveSet(lContext);
	unsigned int      lNbArgsPrimit = lTree[lChoosenNode].mPrimitive->getNumberArguments();
	lTree.setContextToNode(lChoosenNode, lContext);
	for(unsigned int lAttempt = 0; lAttempt < lNumberAttempts; ++lAttempt) {
		GP::Primitive::Handle lChoosenPrimitive = lPrimitiveSet.select(lNbArgsPrimit, lContext);
		if(lChoosenPrimitive == NULL) break;

		lTree[lChoosenNode].mPrimitive = lChoosenPrimitive->giveReference(lNbArgsPrimit, lContext);

		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			std::string("Trying the primitive '") + lChoosenPrimitive->getName() +
				std::string("'"));

		if(lTree.validateSubTree(lChoosenNode, lContext)) {
			lMutationDone = true;
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"Constrained GP tree swap mutation valid");
			break;
		} else {
			lTree[lChoosenNode].mPrimitive = lOriginalPrimitive;
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"Constrained GP tree swap mutation invalid");
		}
	}

	lContext.setGenotypeHandle(lOldTreeHandle);
	lContext.setGenotypeIndex(lOldTreeIndex);

	if(lMutationDone) {
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			"Individual after constrained GP swap mutation");
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			ioIndividual);
	} else {
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			"Unable to swap mutate the constrained individual");
	}

	return lMutationDone;
	Beagle_StackTraceEndM();
}
