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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/EC/OversizeOp.cpp
 *  \brief  Source code of class OversizeOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"

#include <cmath>
#include <algorithm>

using namespace std;
using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs an oversize operator.
 *  \param inOversizeRatioName Register key of the oversize ratio; it can also be
 *    set by the XML attribute `ratio_name`.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
OversizeOp::OversizeOp(std::string inOversizeRatioName, std::string inName) :
	Beagle::ReplacementStrategyOp(inName),
	mOversizeRatioName(inOversizeRatioName)
{ }


/*!
 *  \brief Registers the oversize ratio and the parameters of the base class.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers the key named by the constructor or by `ratio_name` (Float, default
 *  7.0), or takes the existing entry.
 */
void OversizeOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	ReplacementStrategyOp::registerParams(ioSystem);
	{
		std::ostringstream lOSS;
		lOSS << "Oversizing ratio, which mean how much bigger is the child population from ";
		lOSS << "the parent population.";
		Register::Description lDescription(
			"Oversizing ratio",
			"Float",
			"7.0",
			lOSS.str());
		mOversizeRatio = castHandleT<Float>(ioSystem.getRegister().insertEntry(mOversizeRatioName, new Float(7.0f), lDescription));
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Breeds \f$\lambda\f$ individuals from the deme and appends them to it.
 *  \param ioDeme Deme to enlarge.
 *  \param ioContext Evolutionary context of the operation; its deme index selects
 *    the entry of `ec.pop.size` when the ratio is -1.
 *  \throw Beagle::ValidationException If the ratio is neither at least 1 nor -1,
 *    or if it is -1 and `ec.pop.size` has no entry for the deme.
 *  \throw Beagle::RunTimeException If the ratio is -1 and `ec.pop.size` is not
 *    registered, or gives a size smaller than the current deme.
 *
 *  See the class description for \f$\lambda\f$.
 */
void OversizeOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_NonNullPointerAssertM(getRootNode());
	Beagle_ValidateParameterM(mOversizeRatio->getWrappedValue() >= 1.0 || mOversizeRatio->getWrappedValue() == -1.0,
	                          mOversizeRatioName,
	                          "The oversize ratio must be greater than or equal to 1.0, or equal to -1.0.");

	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		string("Using oversize replacement strategy to process the ") +
			uint2ordinal(ioContext.getDemeIndex() + 1) + " deme");
	Beagle_LogTraceM(ioContext.getSystem().getLogger(), (*this));

	RouletteT<unsigned int> lRoulette;
	buildRoulette(lRoulette, ioContext);

	// Calculate the increase in size (lambda)
	float        lRatio = mOversizeRatio->getWrappedValue();
	unsigned int lLambda;
	if(lRatio == -1.0) {
		// Using special ratio of -1.0 ensures deme grows to size specified in 'ec.pop.size'
		if(!ioContext.getSystem().getRegister().isRegistered("ec.pop.size")) {
			throw Beagle_RunTimeExceptionM(getName() + " requires register variable 'ec.pop.size'");
		}
		UIntArray::Handle lPopSize = castHandleT<UIntArray>(ioContext.getSystem().getRegister().getEntry("ec.pop.size"));
		Beagle_ValidateParameterM(ioContext.getDemeIndex() < lPopSize->size(),
		                          "ec.pop.size",
		                          std::string("it has no size for the ") + uint2ordinal(ioContext.getDemeIndex() + 1) + " deme");
		unsigned int lSpecifiedDemeSize = (*lPopSize)[ioContext.getDemeIndex()];
		unsigned int lCurrentDemeSize = ioDeme.size();
		if(lSpecifiedDemeSize < lCurrentDemeSize) {
			throw Beagle_RunTimeExceptionM(std::string("For the ") + uint2ordinal(ioContext.getDemeIndex() + 1) +
			                               " deme, the size specified in 'ec.pop.size' (" + uint2str(lSpecifiedDemeSize) +
			                               ") is less than the current deme size (" + uint2str(lCurrentDemeSize) +
			                               ").  " + getName() + " can only increase the size of the deme.  Consider using DecimateOp " +
			                               "if you wish to decrease the size of the deme");
		}
		lLambda = lSpecifiedDemeSize - lCurrentDemeSize;
	} else {
		// Using ratio to scale the deme's population
		lLambda = (unsigned int)ceil((lRatio - 1.0) * float(ioDeme.size()));
	}
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		string("Population will be increased in size by ") + uint2str(lLambda) + " individuals");

	// Create the new individuals.
	Individual::Bag lOffsprings;
	for(unsigned int i = 0; i < lLambda; ++i) {
		unsigned int        lIndexBreeder = lRoulette.select(ioContext.getSystem().getRandomizer());
		BreederNode::Handle lSelectedBreeder = getRootNode();
		for(unsigned int j = 0; j < lIndexBreeder; ++j)
			lSelectedBreeder = lSelectedBreeder->getNextSibling();
		Beagle_NonNullPointerAssertM(lSelectedBreeder);
		Beagle_NonNullPointerAssertM(lSelectedBreeder->getBreederOp());
		Individual::Handle lBredIndiv =
			lSelectedBreeder->getBreederOp()->breed(ioDeme, lSelectedBreeder->getFirstChild(), ioContext);
		Beagle_NonNullPointerAssertM(lBredIndiv);
		lOffsprings.push_back(lBredIndiv);
	}

	// Add the new individuals into the deme.
	ioDeme.insert(ioDeme.end(), lOffsprings.begin(), lOffsprings.end());
	Beagle_LogDetailedM(
		ioContext.getSystem().getLogger(),
		string("There are now ") + uint2str(ioDeme.size()) + " individuals in the " +
			uint2ordinal(ioContext.getDemeIndex() + 1) + " deme");
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the attribute `ratio_name` and the breeder trees.
 *  \param inIter Iterator on the operator's XML element.
 *  \param ioSystem Evolutionary system, used to allocate the breeders.
 *  \throw Beagle::IOException If the element is not a tag named after the operator,
 *    or a breeder cannot be read (see Beagle::ReplacementStrategyOp::readWithSystem()).
 *
 *  A non-empty `ratio_name` replaces the register key of the ratio.
 */
void OversizeOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	string lOversizeRatioReadName = inIter->getAttribute("ratio_name");
	if(lOversizeRatioReadName.empty() == false) mOversizeRatioName = lOversizeRatioReadName;

	ReplacementStrategyOp::readWithSystem(inIter, ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the operator's element: the attribute `ratio_name` and the breeder
 *    trees.
 *  \param ioStreamer XML streamer the element is written into.
 *  \param inIndent Whether the output is indented.
 */
void OversizeOp::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag(getName(), inIndent);
	ioStreamer.insertAttribute("ratio_name", mOversizeRatioName);
	for(BreederNode::Handle lNode = getRootNode(); lNode != NULL; lNode = lNode->getNextSibling()) {
		lNode->write(ioStreamer, inIndent);
	}
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
