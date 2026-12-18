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
 *  \file   Beagle/GP/MutationSwapOp.cpp
 *  \brief  Implementation of the class GP::MutationSwapOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"

#include <algorithm>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs a swap mutation operator.
 *  \param inMutationPbName Register key of the mutation probability; it can also be
 *    set by the XML attribute `mutationpb`.
 *  \param inDistribPbName Register key of the probability that the mutation point is
 *    a branch; it can also be set by the XML attribute `distrpb`.
 *  \param inName Name of the operator, used as its XML tag.
 */
GP::MutationSwapOp::MutationSwapOp(std::string inMutationPbName,
                                   std::string inDistribPbName,
                                   std::string inName) :
	Beagle::EC::MutationOp(inMutationPbName, inName),
	mDistribPbName(inDistribPbName)
{ }


/*!
 *  \brief Registers the mutation probability and the branch probability.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers the mutation probability (Double, default 0.05), calls
 *  Beagle::EC::MutationOp::registerParams(), which finds that entry already there,
 *  then registers the branch probability (Float, 0.5). Existing entries are taken
 *  as they are.
 */
void GP::MutationSwapOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();

	{
		std::ostringstream lOSS;
		lOSS << "Swap mutation probability for an individual. ";
		lOSS << "Swap mutation consists in exchanging the primitive associated to a ";
		lOSS << "node by one having the same number of arguments.";
		Register::Description lDescription(
			"Individual swap mutation prob.",
			"Double",
			"0.05",
			lOSS.str());
		mMutationProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mMutationPbName, new Double(0.05), lDescription));
	}
	Beagle::EC::MutationOp::registerParams(ioSystem);
	{
		std::ostringstream lOSS;
		lOSS << "Probability that a swap mutation point is a branch (node with sub-trees). ";
		lOSS << "Value of 1.0 means that all swap mutation points are branches, ";
		lOSS << "and value of 0.0 means that all swap mutation points are leaves. ";
		lOSS << "Swap mutation consists in exchanging the primitive associated to a ";
		lOSS << "node by one having the same number of arguments.";
		Register::Description lDescription(
			"Swap mutation distrib. prob.",
			"Float",
			"0.5",
			lOSS.str());
		mDistributionProba = castHandleT<Float>(
			ioSystem.getRegister().insertEntry(mDistribPbName, new Float(0.5f), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces the primitive of a random node of a GP individual.
 *  \param ioIndividual Individual to mutate; must be a Beagle::GP::Individual.
 *  \param ioContext Evolutionary context; must be a Beagle::GP::Context. Its
 *    genotype is set to the chosen tree during the call and restored at the end,
 *    also when no primitive can replace the node.
 *  \return True if the node's primitive was replaced, false if the individual has
 *    no node or the primitive set has no primitive with the node's number of
 *    arguments.
 *
 *  See the class description.
 */
bool GP::MutationSwapOp::mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	GP::Individual& lIndividual = castObjectT<GP::Individual&>(ioIndividual);
	GP::Context&    lContext = castObjectT<GP::Context&>(ioContext);
	double          lDistrProba = mDistributionProba->getWrappedValue();

	// Store original values.
	GP::Tree::Handle lOldTreeHandle = lContext.getGenotypeHandle();
	unsigned int     lOldTreeIndex = lContext.getGenotypeIndex();

	// Select the tree to mutate
	unsigned int lNbNodes = 0;
	for(unsigned int i = 0; i < lIndividual.size(); i++) lNbNodes += lIndividual[i]->size();
	if(lNbNodes == 0) return false;
	unsigned int lChosenNode = lContext.getSystem().getRandomizer().rollInteger(0, lNbNodes - 1);
	unsigned int lChosenTree = 0;
	for(; (lChosenTree + 1) < lIndividual.size(); lChosenTree++) {
		if(lChosenNode < lIndividual[lChosenTree]->size())
			break;
		else
			lChosenNode -= lIndividual[lChosenTree]->size();
	}
	GP::Tree& lTree = *lIndividual[lChosenTree];
	if(lTree.size() == 0) return false;

	// Store the new values
	lContext.setGenotypeHandle(lIndividual[lChosenTree]);
	lContext.setGenotypeIndex(lChosenTree);

	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Individual before GP swap mutation");
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		ioIndividual);

	// Choose the node to mutate.
	if(lTree.size() > 1) {
		bool lTypeNode = (lContext.getSystem().getRandomizer().rollUniform(0., 1.) < lDistrProba);
		while((lTree[lChosenNode].mPrimitive->getNumberArguments() != 0) != lTypeNode) {
			lChosenNode = lContext.getSystem().getRandomizer().rollInteger(0, lTree.size() - 1);
		}
	}
	Primitive::Handle lOriginalPrimitive = lTree[lChosenNode].mPrimitive;

	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Swap mutating the ") + uint2ordinal(lChosenNode + 1) +
			std::string(" node (primitive: '") + lOriginalPrimitive->getName() +
			std::string("' nb args: ") + uint2str(lOriginalPrimitive->getNumberArguments()) +
			std::string(") of the ") + uint2ordinal(lChosenTree + 1) + std::string(" tree"));

	GP::PrimitiveSet& lPrimitiveSet = lTree.getPrimitiveSet(lContext);
	unsigned int      lNbArgsPrimit = lTree[lChosenNode].mPrimitive->getNumberArguments();

	// Select primitive to replace choosen one.
	Primitive::Handle lChosenPrimitive = lPrimitiveSet.select(lNbArgsPrimit, lContext);
	if(lChosenPrimitive == NULL) {
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			std::string("Swap mutation failed because no primitive could be found that had ") +
				uint2str(lNbArgsPrimit) + std::string(" arguments"));
		lContext.setGenotypeHandle(lOldTreeHandle);
		lContext.setGenotypeIndex(lOldTreeIndex);
		return false;
	} else {
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			std::string("Swap mutation chose primitive '") + lChosenPrimitive->getName() + std::string("'"));
	}

	// Replace choose primitive.
	lTree[lChosenNode].mPrimitive = lChosenPrimitive->giveReference(lNbArgsPrimit, lContext);

	// Restore the original values.
	lContext.setGenotypeHandle(lOldTreeHandle);
	lContext.setGenotypeIndex(lOldTreeIndex);

	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Individual after GP swap mutation");
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		ioIndividual);

	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator's element.
 *  \param inIter XML element to read.
 *  \param ioSystem Unused.
 *  \throw Beagle::IOException If the element is not named after the operator.
 *
 *  Takes the register keys from the optional attributes `mutationpb` and
 *  `distrpb`; an absent attribute keeps the current key.
 */
void GP::MutationSwapOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	std::string mMutationPbReadName = inIter->getAttribute("mutationpb");
	if(mMutationPbReadName.empty() == false) mMutationPbName = mMutationPbReadName;
	std::string mDistribPbReadName = inIter->getAttribute("distrpb");
	if(mDistribPbReadName.empty() == false) mDistribPbName = mDistribPbReadName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the operator's attributes.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 *
 *  Writes `mutationpb` (through Beagle::EC::MutationOp::writeContent()) and
 *  `distrpb`, the register keys of the two probabilities.
 */
void GP::MutationSwapOp::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	Beagle::EC::MutationOp::writeContent(ioStreamer, inIndent);
	ioStreamer.insertAttribute("distrpb", mDistribPbName);
	Beagle_StackTraceEndM();
}
