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
 *  \file   Beagle/GP/InitializationOp.cpp
 *  \brief  Source code of class GP::InitializationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs a GP initialization operator.
 *  \param inReproProbaName Register key of the reproduction probability, passed
 *    to Beagle::EC::InitializationOp; it can also be set by the XML attribute
 *    `repropb`.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
GP::InitializationOp::InitializationOp(std::string inReproProbaName, std::string inName) :
	Beagle::EC::InitializationOp(inReproProbaName, inName)
{ }


/*!
 *  \brief Registers the depth, tree and argument parameters, and those of the base class.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::EC::InitializationOp::registerParams(), then registers
 *  `gp.init.maxdepth`, `gp.init.mindepth`, `gp.init.maxtree`, `gp.init.mintree`,
 *  `gp.tree.maxargs` and `gp.tree.minargs` (see the class description), or takes
 *  the existing entries if another operator registered them first.
 */
void GP::InitializationOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Beagle::EC::InitializationOp::registerParams(ioSystem);
	{
		Register::Description lDescription(
			"Maximum initial tree depth",
			"UInt",
			"5",
			"Maximum depth for newly initialized trees.");
		mMaxTreeDepth = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("gp.init.maxdepth", new UInt(5), lDescription));
	}
	{
		Register::Description lDescription(
			"Minimum initial tree depth",
			"UInt",
			"2",
			"Minimum depth for newly initialized trees.");
		mMinTreeDepth = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("gp.init.mindepth", new UInt(2), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Maximum number of GP tree in newly initialized individuals. More than one tree ";
		lOSS << "is usually useful with ADFs (and other ADx).";
		Register::Description lDescription(
			"Maximum number of trees",
			"UInt",
			"1",
			lOSS.str());
		mMaxNumberTrees = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("gp.init.maxtree", new UInt(1), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Minimum number of GP tree in newly initialized individuals. More than one tree ";
		lOSS << "is usually useful with ADFs (and other ADx).";
		Register::Description lDescription(
			"Minimum number of trees",
			"UInt",
			"1",
			lOSS.str());
		mMinNumberTrees = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("gp.init.mintree", new UInt(1), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Maximum number of arguments in GP tree.  The first element in the array "
		     << "specifies the maximum number of arguments in the first tree of an individual, "
		     << "the second element specifies the second tree and so on.  If there are more "
		     << "trees in an individual than elements in the array then the last element is "
		     << "recycled.  Tree arguments are usually useful with ADFs (and similar).";
		Register::Description lDescription(
			"Max. number of tree arguments",
			"UIntArray",
			"0/2",
			lOSS.str());
		mMaxTreeArgs = new UIntArray;
		mMaxTreeArgs->push_back(0);
		mMaxTreeArgs->push_back(2);
		mMaxTreeArgs = castHandleT<UIntArray>(
			ioSystem.getRegister().insertEntry("gp.tree.maxargs", mMaxTreeArgs, lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Minimum number of arguments in GP tree.  The first element in the array "
		     << "specifies the minimum number of arguments in the first tree of an individual, "
		     << "the second element specifies the second tree and so on.  If there are more "
		     << "trees in an individual than elements in the array then the last element is "
		     << "recycled.  Tree arguments are usually useful with ADFs (and similar).";
		Register::Description lDescription(
			"Min. number of tree arguments",
			"UIntArray",
			"0/2",
			lOSS.str());
		mMinTreeArgs = new UIntArray;
		mMinTreeArgs->push_back(0);
		mMinTreeArgs->push_back(2);
		mMinTreeArgs = castHandleT<UIntArray>(
			ioSystem.getRegister().insertEntry("gp.tree.minargs", mMinTreeArgs, lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces the trees of an individual by new random trees.
 *  \param outIndividual Individual to initialize; it must be a
 *    Beagle::GP::Individual. Its trees are cleared and new ones allocated.
 *  \param ioContext Evolutionary context; it must be a Beagle::GP::Context. Its
 *    genotype handle and index are restored at the end; its call stack is left
 *    empty.
 *  \throw Beagle::ValidationException If `gp.init.mindepth` is 0 or greater than
 *    `gp.init.maxdepth`, if `gp.init.mintree` is greater than `gp.init.maxtree`, or
 *    if `gp.tree.maxargs` or `gp.tree.minargs` is empty, or if the number of
 *    arguments of a tree has a minimum (`gp.tree.minargs`) greater than its
 *    maximum (`gp.tree.maxargs`).
 *  \throw Beagle::RunTimeException If the system has no primitive super set, if
 *    the super set is empty, or (Debug builds only) if registerParams() has not run.
 *
 *  See the class description for the steps. The fitness is not touched here;
 *  Beagle::EC::InitializationOp invalidates it.
 */
void GP::InitializationOp::initIndividual(Beagle::Individual& outIndividual,
                                          Beagle::Context&    ioContext)
{
	Beagle_StackTraceBeginM();
#ifndef BEAGLE_NDEBUG
	if(mMinTreeDepth == NULL || mMaxTreeDepth == NULL)
		throw Beagle_RunTimeExceptionM(std::string("GP::InitializationOp has not been initialized.").append(" Consider the GP::InitializationOp::registerParams() method."));
#endif // BEAGLE_NDEBUG
	Beagle_ValidateParameterM(mMinTreeDepth->getWrappedValue() > 0, "gp.init.mindepth", ">0");
	Beagle_ValidateParameterM(mMaxTreeDepth->getWrappedValue() >= mMinTreeDepth->getWrappedValue(),
	                          "gp.init.maxdepth", "below gp.init.mindepth");
	Beagle_ValidateParameterM(mMaxNumberTrees->getWrappedValue() >= mMinNumberTrees->getWrappedValue(),
	                          "gp.init.maxtree", "below gp.init.mintree");
	Beagle_ValidateParameterM(!mMaxTreeArgs->empty(), "gp.tree.maxargs", "empty");
	Beagle_ValidateParameterM(!mMinTreeArgs->empty(), "gp.tree.minargs", "empty");

	GP::Individual& lIndividual = castObjectT<GP::Individual&>(outIndividual);
	GP::Context&    lContext = castObjectT<GP::Context&>(ioContext);

	GP::PrimitiveSuperSet::Handle lSuperSet =
		castHandleT<GP::PrimitiveSuperSet>(ioContext.getSystem().getComponent("GP-PrimitiveSuperSet"));
	if(lSuperSet == NULL) {
		throw Beagle_RunTimeExceptionM("There should be a GP::PrimitiveSuperSet component in the system");
	}
	const unsigned int lPrimitiveSuperSetSize = lSuperSet->size();
	const Factory&     lFactory = ioContext.getSystem().getFactory();
	if(lPrimitiveSuperSetSize == 0)
		throw Beagle_RunTimeExceptionM(std::string("GP::InitializationOp::initIndividual(): there are no primitive sets in the primitive super set; there needs to be at least one.").append(" See the examples that are included with Beagle to learn how").append(" to create a PrimitiveSet, add Primitives to it, and then construct a System based").append(" on the PrimitiveSet."));

	// Choose randomly the number of individuals in tree
	const unsigned int lMaxDepth = mMaxTreeDepth->getWrappedValue();
	const unsigned int lMinDepth = mMinTreeDepth->getWrappedValue();
	const unsigned int lMaxNbTrees = mMaxNumberTrees->getWrappedValue();
	const unsigned int lMinNbTrees = mMinNumberTrees->getWrappedValue();
	const unsigned int lNbTrees =
		ioContext.getSystem().getRandomizer().rollInteger(lMinNbTrees, lMaxNbTrees);
	Genotype::Alloc::Handle lGenotypeAlloc =
		castHandleT<Genotype::Alloc>(lFactory.getConceptAllocator("Genotype"));
	lIndividual.clear();
	for(unsigned int i = 0; i < lNbTrees; ++i) {
		lIndividual.push_back(castHandleT<Genotype>(lGenotypeAlloc->allocate()));
	}
	GP::Tree::Handle lOldTreeHandle = lContext.getGenotypeHandle();
	unsigned int     lOldTreeIndex = lContext.getGenotypeIndex();
	for(unsigned int i = 0; i < lIndividual.size(); ++i) {
		if(i < lPrimitiveSuperSetSize)
			lIndividual[i]->setPrimitiveSetIndex(i);
		else
			lIndividual[i]->setPrimitiveSetIndex(lPrimitiveSuperSetSize - 1);
		const unsigned int lMaxArgs =
			(i < mMaxTreeArgs->size()) ? (*mMaxTreeArgs)[i] : mMaxTreeArgs->back();
		const unsigned int lMinArgs =
			(i < mMinTreeArgs->size()) ? (*mMinTreeArgs)[i] : mMinTreeArgs->back();
		Beagle_ValidateParameterM(lMaxArgs >= lMinArgs, "gp.tree.maxargs",
		                          std::string("below gp.tree.minargs for tree ") + uint2str(i + 1));
		const unsigned int lNbArgs =
			ioContext.getSystem().getRandomizer().rollInteger(lMinArgs, lMaxArgs);
		lIndividual[i]->setNumberArguments(lNbArgs);
	}
	for(unsigned int i = 0; i < lIndividual.size(); ++i) {
		lContext.setGenotypeHandle(lIndividual[i]);
		lContext.setGenotypeIndex(i);
		const unsigned int lTreeDepth =
			lContext.getSystem().getRandomizer().rollInteger(lMinDepth, lMaxDepth);
		lContext.emptyCallStack();
		lIndividual[i]->clear();
		initTree(*lIndividual[i], lMinDepth, lTreeDepth, lContext);
	}

	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Initialized individual:"));
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		lIndividual);

	lContext.setGenotypeIndex(lOldTreeIndex);
	lContext.setGenotypeHandle(lOldTreeHandle);
	Beagle_StackTraceEndM();
}
