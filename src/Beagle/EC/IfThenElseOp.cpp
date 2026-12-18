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
 *  \file   Beagle/EC/IfThenElseOp.cpp
 *  \brief  Source code of class IfThenElseOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"

using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs an if-then-else operator with empty operator sets.
 *  \param inConditionTag Register key of the parameter to test; it can also be set
 *    by the XML attribute `parameter`.
 *  \param inConditionValue Value for which the positive set is applied; it can
 *    also be set by the XML attribute `value`.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
IfThenElseOp::IfThenElseOp(std::string inConditionTag,
                           std::string inConditionValue,
                           std::string inName) :
	Beagle::Operator(inName),
	mConditionTag(inConditionTag),
	mConditionValue(inConditionValue)
{ }


/*!
 *  \brief Applies the positive or the negative operator set to the deme.
 *  \param ioDeme Current deme, passed to each operator of the chosen set.
 *  \param ioContext Evolutionary context, passed to each operator of the chosen set.
 *  \throw Beagle::RunTimeException If the condition key is not registered, or
 *    if the condition value cannot be read as a value of its type.
 *
 *  Serializes the register entry of the condition key and compares the text with
 *  the condition value read as a value of the same type and serialized too
 *  (normalizeConditionValue(), see the class description). If they are equal, calls
 *  operate() on each operator of the positive set in order; otherwise on each
 *  operator of the negative set. The trace-level log message shows the key and
 *  the condition value, not the tested value.
 */
void IfThenElseOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	if(ioContext.getSystem().getRegister().isRegistered(mConditionTag) == false) {
		std::ostringstream lOSS;
		lOSS << "Tag '" << mConditionTag << "' does not refer to a registered parameter!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	Object::Handle lTestedObject = ioContext.getSystem().getRegister().getEntry(mConditionTag);
	std::string    lTestedValue = lTestedObject->serialize();
	std::string    lConditionValue = normalizeConditionValue(ioContext.getSystem());

	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("if-then-else parameter is '") + mConditionTag + "=" + mConditionValue + "'");
	if(lTestedValue == lConditionValue) {
		Beagle_LogDetailedM(
			ioContext.getSystem().getLogger(),
			"Applying positive operator set");
		for(unsigned int i = 0; i < mPositiveOpSet.size(); i++) {
			Beagle_LogDetailedM(
				ioContext.getSystem().getLogger(),
				std::string("Applying '") + mPositiveOpSet[i]->getName() + "'");
			mPositiveOpSet[i]->operate(ioDeme, ioContext);
		}
	} else {
		Beagle_LogDetailedM(
			ioContext.getSystem().getLogger(),
			"Applying negative operator set");
		for(unsigned int i = 0; i < mNegativeOpSet.size(); i++) {
			Beagle_LogDetailedM(
				ioContext.getSystem().getLogger(),
				std::string("Applying '") + mNegativeOpSet[i]->getName() + std::string("'"));
			mNegativeOpSet[i]->operate(ioDeme, ioContext);
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the condition value as the register entry of the condition writes it.
 *  \param ioSystem System whose register holds the condition parameter and whose
 *    factory allocates a value of its type.
 *  \return The condition value read into a new object of the parameter's type
 *    (the type named in the parameter's description), then serialized; the
 *    condition value unchanged if the description or the type is unknown.
 *  \throw Beagle::RunTimeException If the parameter's type cannot read the
 *    condition value.
 *
 *  A Double condition value `0.1` thus becomes `0.10000000000000001`, the text
 *  of a Double parameter set to 0.1, so that the two compare equal.
 */
std::string IfThenElseOp::normalizeConditionValue(System& ioSystem) const
{
	Beagle_StackTraceBeginM();
	std::string lType;
	try {
		lType = ioSystem.getRegister().getDescription(mConditionTag).mType;
	} catch(Beagle::RunTimeException&) {
		return mConditionValue;
	}
	Allocator::Handle lAllocator = ioSystem.getFactory().getAllocator(lType);
	if(lAllocator == NULL) return mConditionValue;
	Object::Handle lCondition = lAllocator->allocate();
	try {
		Beagle::XML::Node lNode(mConditionValue, Beagle::XML::eString);
		lCondition->read(Beagle::XML::ConstIterator(&lNode));
	} catch(Beagle::Exception& inException) {
		std::ostringstream lOSS;
		lOSS << "Condition value '" << mConditionValue << "' of operator '" << getName();
		lOSS << "' cannot be read as a value of parameter '" << mConditionTag << "' (type " << lType;
		lOSS << "): " << inException.getMessage();
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	return lCondition->serialize();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Initializes the operators of both sets.
 *  \param ioSystem System passed to the operators' init().
 *
 *  Calls init() on each operator of the positive set, then of the negative set,
 *  that is not yet initialized, and sets its initialized flag.
 */
void IfThenElseOp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	// initializing positive set operators
	for(unsigned int i = 0; i < mPositiveOpSet.size(); i++) {
		if(mPositiveOpSet[i]->isInitialized() == false) {
			Beagle_LogTraceM(
				ioSystem.getLogger(),
				std::string("Initializing positive set operator '") + mPositiveOpSet[i]->getName() + "'");
			mPositiveOpSet[i]->init(ioSystem);
			mPositiveOpSet[i]->setInitializedFlag(true);
		}
	}

	// initializing negative set operators
	for(unsigned int i = 0; i < mNegativeOpSet.size(); i++) {
		if(mNegativeOpSet[i]->isInitialized() == false) {
			Beagle_LogTraceM(
				ioSystem.getLogger(),
				std::string("Initializing negative set operator '") + mNegativeOpSet[i]->getName() + "'");
			mNegativeOpSet[i]->init(ioSystem);
			mNegativeOpSet[i]->setInitializedFlag(true);
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the condition and the operator sets from an XML element.
 *  \param inIter XML element of the operator; its tag must be the operator's name.
 *  \param ioSystem System whose factory creates the operators of the sets.
 *  \throw Beagle::IOException If the tag is not the operator's name or the
 *    attribute `parameter` is missing or empty.
 *  \throw Beagle::RunTimeException If an operator name of a set is unknown to the
 *    factory.
 *
 *  Reads the attributes `parameter` and `value`, then the children
 *  `PositiveOpSet` and `NegativeOpSet` (see the class description for the
 *  format). A set present in the element replaces the current one; a set absent
 *  from it is kept. Other child elements are ignored.
 */
void IfThenElseOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();

	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	mConditionTag = inIter->getAttribute("parameter");
	if(mConditionTag.empty()) {
		std::ostringstream lOSS;
		lOSS << "attribute 'parameter' for operator " << getName() << " expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	mConditionValue = inIter->getAttribute("value");

	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if(lChild->getType() == Beagle::XML::eData) {
			if(lChild->getValue() == "PositiveOpSet") {
				mPositiveOpSet.clear();
				for(Beagle::XML::ConstIterator lChild2 = lChild->getFirstChild(); lChild2; ++lChild2) {
					if(lChild2->getType() == Beagle::XML::eData) {
						std::string             lOpName = lChild2->getValue();
						Operator::Alloc::Handle lOpAlloc =
							castHandleT<Operator::Alloc>(ioSystem.getFactory().getAllocator(lOpName));
						if(lOpAlloc == NULL) {
							std::ostringstream lOSS;
							lOSS << "Operator '" << lOpName << "' not found in factory!";
							throw Beagle_RunTimeExceptionM(lOSS.str());
						}
						Operator::Handle lOp = castHandleT<Operator>(lOpAlloc->allocate());
						lOp->setName(lOpName);
						mPositiveOpSet.push_back(lOp);
						lOp->readWithSystem(lChild2, ioSystem);
						// Read under the name as written, keep the current name
						lOp->setName(ioSystem.getFactory().resolveTypeName(lOpName));
					}
				}
			} else if(lChild->getValue() == "NegativeOpSet") {
				mNegativeOpSet.clear();
				for(Beagle::XML::ConstIterator lChild2 = lChild->getFirstChild(); lChild2; ++lChild2) {
					if(lChild2->getType() == Beagle::XML::eData) {
						std::string             lOpName = lChild2->getValue();
						Operator::Alloc::Handle lOpAlloc =
							castHandleT<Operator::Alloc>(ioSystem.getFactory().getAllocator(lOpName));
						if(lOpAlloc == NULL) {
							std::ostringstream lOSS;
							lOSS << "Operator '" << lOpName << "' not found in factory!";
							throw Beagle_RunTimeExceptionM(lOSS.str());
						}
						Operator::Handle lOp = castHandleT<Operator>(lOpAlloc->allocate());
						lOp->setName(lOpName);
						mNegativeOpSet.push_back(lOp);
						lOp->readWithSystem(lChild2, ioSystem);
						// Read under the name as written, keep the current name
						lOp->setName(ioSystem.getFactory().resolveTypeName(lOpName));
					}
				}
			}
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the parameters of the operators of both sets.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls registerParams() on each operator of the positive set, then of the
 *  negative set, whose parameters are not yet registered, and sets its
 *  registered flag. The operator itself registers nothing.
 */
void IfThenElseOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	// register positive set parameters
	Beagle_AddToLogBufferM(
		ioSystem.getLogger(),
		Beagle::Logger::eTrace,
		"Registering positive set operator parameters");
	for(unsigned int i = 0; i < mPositiveOpSet.size(); i++) {
		if(mPositiveOpSet[i]->hasRegisteredParams() == false) {
			Beagle_AddToLogBufferM(
				ioSystem.getLogger(),
				Beagle::Logger::eTrace,
				std::string("Registering '") + mPositiveOpSet[i]->getName() + "' parameters");
			mPositiveOpSet[i]->registerParams(ioSystem);
			mPositiveOpSet[i]->setRegisteredFlag(true);
		}
	}

	// register negative set parameters
	Beagle_AddToLogBufferM(
		ioSystem.getLogger(),
		Beagle::Logger::eTrace,
		"Registering negative set operator parameters");
	for(unsigned int i = 0; i < mNegativeOpSet.size(); i++) {
		if(mNegativeOpSet[i]->hasRegisteredParams() == false) {
			Beagle_AddToLogBufferM(
				ioSystem.getLogger(),
				Beagle::Logger::eTrace,
				std::string("Registering '") + mNegativeOpSet[i]->getName() + "' parameters");
			mNegativeOpSet[i]->registerParams(ioSystem);
			mNegativeOpSet[i]->setRegisteredFlag(true);
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the operator, its condition and both sets into an XML streamer.
 *  \param ioStreamer XML streamer the element is written into.
 *  \param inIndent Whether the XML output is indented.
 *
 *  Writes the element in the format read by readWithSystem(), with both
 *  `PositiveOpSet` and `NegativeOpSet` always present, possibly empty.
 */
void IfThenElseOp::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();

	ioStreamer.openTag(getName(), inIndent);
	ioStreamer.insertAttribute("parameter", mConditionTag);
	ioStreamer.insertAttribute("value", mConditionValue);
	ioStreamer.openTag("PositiveOpSet", inIndent);
	for(unsigned int i = 0; i < mPositiveOpSet.size(); ++i) mPositiveOpSet[i]->write(ioStreamer, inIndent);
	ioStreamer.closeTag();
	ioStreamer.openTag("NegativeOpSet", inIndent);
	for(unsigned int i = 0; i < mNegativeOpSet.size(); ++i) mNegativeOpSet[i]->write(ioStreamer, inIndent);
	ioStreamer.closeTag();
	ioStreamer.closeTag();

	Beagle_StackTraceEndM();
}
