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
 *  \file   Beagle/Core/ReplacementStrategyOp.cpp
 *  \brief  Implementation of class ReplacementStrategyOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#include <cmath>

using namespace Beagle;


/*!
 *  \brief Constructs a replacement strategy with no breeder tree.
 *  \param inName Name of the operator, used as its XML tag.
 */
ReplacementStrategyOp::ReplacementStrategyOp(std::string inName) :
	Operator(inName)
{ }


/*!
 *  \brief Builds the roulette wheel that picks the alternative breeding each offspring.
 *  \param outRoulette Roulette filled; its values are the indices of the
 *    alternatives (0 for the root node, 1 for its next sibling, and so on).
 *  \param ioContext Evolutionary context; its logger is used.
 *  \throw Beagle::RunTimeException If no breeder tree is set (an empty element
 *    of the operator in the configuration), checked in every build.
 *
 *  Inserts each alternative (see the class description) with the weight
 *  Beagle::BreederOp::getBreedingProba() of its operator. If the weights do not sum
 *  to 1 within \f$10^{-4}\f$, a message is logged at the Info level, and the wheel
 *  is used as is: selection is proportional to the weights, whatever their sum
 *  (Beagle::RouletteT). The wheel is then reordered by decreasing weight
 *  (Beagle::RouletteT::optimize()). Subclasses call it at each operate(), so that
 *  probabilities changed during the run apply at once.
 */
void ReplacementStrategyOp::buildRoulette(RouletteT<unsigned int>& outRoulette,
                                          Context&                 ioContext) const
{
	Beagle_StackTraceBeginM();
	if(getRootNode() == NULL) {
		throw Beagle_RunTimeExceptionM(std::string("Replacement strategy '") + getName() +
		                               "' has no breeder tree: give it at least one breeder operator in the configuration.");
	}

	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		"Building routing tables of the replacement strategy");

	outRoulette.clear();
	unsigned int i = 0;
	for(BreederNode::Handle lChild = getRootNode(); lChild != NULL; lChild = lChild->getNextSibling()) {
		outRoulette.insert(i++, lChild->getBreederOp()->getBreedingProba(lChild->getFirstChild()));
	}

	if(std::fabs(1.0 - outRoulette.back().first) > 0.0001) {
		Beagle_LogInfoM(
			ioContext.getSystem().getLogger(),
			std::string("Sum of probabilities of breeder operators children to ") +
				std::string("replacement strategy named '") + getName() +
				std::string("' is different from 1.0 (value: ") + dbl2str(outRoulette.back().first) +
				std::string(")"));
	}

	outRoulette.optimize();

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the parameters of every operator of the breeder trees.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Walks every tree, depth first (Beagle::BreederNode::registerParams()); does
 *  nothing if no tree is set. This class registers no parameter of its own.
 */
void ReplacementStrategyOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	if(getRootNode() != NULL) getRootNode()->registerParams(ioSystem);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Initializes every operator of the breeder trees.
 *  \param ioSystem Evolutionary system.
 *
 *  Walks every tree, depth first (Beagle::BreederNode::init()); does nothing if no
 *  tree is set.
 */
void ReplacementStrategyOp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	if(getRootNode() != NULL) getRootNode()->init(ioSystem);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the breeder trees from the operator's XML element.
 *  \param inIter XML node of the element, named after the operator.
 *  \param ioSystem Evolutionary system; its factory creates the operators.
 *  \throw Beagle::IOException If the element does not have the operator's name, if
 *    a child element names an operator unknown to the factory, or one that is not
 *    a Beagle::BreederOp.
 *
 *  The trees held are dropped. Each child element becomes one alternative,
 *  appended to the sibling chain of the root in file order, and its content is
 *  read by Beagle::BreederNode::readWithSystem(), which builds the subtree. The
 *  operators get the name the factory resolves for the element's name, so that
 *  an alias reads as the type's name. See the class description for the format.
 */
void ReplacementStrategyOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();

	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}

	setRootNode(NULL);
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if(lChild->getType() == Beagle::XML::eData) {
			std::string       lOpName = lChild->getValue();
			Allocator::Handle lOpAlloc = ioSystem.getFactory().getAllocator(lOpName);
			if(lOpAlloc == NULL) {
				std::ostringstream lOSS;
				lOSS << "Operator named '" << lOpName << "' is unknown to the object factory!";
				throw Beagle_IOExceptionNodeM(*lChild, lOSS.str());
			}

			// Checked here: castHandleT does not check the type in a Release build.
			Object::Handle lObject = lOpAlloc->allocate();
			if(dynamic_cast<BreederOp*>(lObject.getPointer()) == NULL) {
				std::ostringstream lOSS;
				lOSS << "Operator '" << lChild->getValue() << "' is not a breeder operator!";
				throw Beagle_IOExceptionNodeM(*lChild, lOSS.str());
			}
			BreederOp::Handle lOp = castHandleT<BreederOp>(lObject);
			lOp->setName(ioSystem.getFactory().resolveTypeName(lOpName));

			if(getRootNode() == NULL) {
				setRootNode(new BreederNode(lOp));
				getRootNode()->readWithSystem(lChild, ioSystem);
			} else {
				BreederNode::Handle lBreederChild;
				for(lBreederChild = getRootNode(); lBreederChild->getNextSibling() != NULL;
				    lBreederChild = lBreederChild->getNextSibling());
				lBreederChild->setNextSibling(new BreederNode(lOp));
				lBreederChild->getNextSibling()->readWithSystem(lChild, ioSystem);
			}
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the operator's element with its breeder trees.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 *
 *  Writes an element named after the operator holding each alternative's tree, in
 *  order, in the format read by readWithSystem().
 */
void ReplacementStrategyOp::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();

	ioStreamer.openTag(getName(), inIndent);
	for(BreederNode::Handle lNode = getRootNode(); lNode != NULL; lNode = lNode->getNextSibling()) {
		lNode->write(ioStreamer, inIndent);
	}
	ioStreamer.closeTag();

	Beagle_StackTraceEndM();
}
