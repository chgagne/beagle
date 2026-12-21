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
 *  \file   Beagle/ES/AdaptOneFifthRuleOp.cpp
 *  \brief  Source code of class ES::AdaptOneFifthRuleOp.
 *  \author Christian Gagne
 */

#include "Beagle/ES.hpp"

#include <string>

using namespace std;
using namespace Beagle;


/*!
 *  \brief Constructs a 1/5th success rule operator.
 *  \param inSigmaName Register key of the adapted standard deviations; it can
 *    also be set by the XML attribute `mutgausssigma`.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
ES::AdaptOneFifthRuleOp::AdaptOneFifthRuleOp(std::string inSigmaName, std::string inName) :
	BreederOp(inName),
	mMutateGaussSigmaName(inSigmaName)
{ }


/*!
 *  \brief Returns the breeding probability of the child subtree.
 *  \param inChild Node of this operator's child in the breeder tree; must not be
 *    NULL.
 *  \return The breeding probability that the child's operator reports for its
 *    own first child.
 *
 *  The operator has no probability of its own: a replacement strategy that
 *  chooses between several breeder subtrees weighs this one by the probability
 *  of the operator below it (for example the mutation probability).
 */
double ES::AdaptOneFifthRuleOp::getBreedingProba(const BreederNode::Handle& inChild)
{
	Beagle_StackTraceBeginM();
	Beagle_NonNullPointerAssertM(inChild);
	Beagle_NonNullPointerAssertM(inChild->getBreederOp());
	return inChild->getBreederOp()->getBreedingProba(inChild->getFirstChild());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the parameters of the 1/5th success rule.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::BreederOp::registerParams(), then registers `es.adapt.period`,
 *  `es.adapt.success`, `es.adapt.count`, `es.adapt.alpha` and the standard
 *  deviations (`fltvec.mutgauss.sigma` by default), or takes the existing
 *  entries; the keys, types and defaults are in the class description.
 */
void ES::AdaptOneFifthRuleOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	BreederOp::registerParams(ioSystem);
	{
		std::ostringstream lOSS;
		lOSS << "Number of mutation observations before adapting the value of the sigma ";
		lOSS << "according to the 1/5th-rule.";
		Register::Description lDescription(
			"Sigma adaptation period",
			"UInt",
			"10",
			lOSS.str());
		mAdaptationPeriod = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("es.adapt.period", new UInt(10), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Number of successful mutation since last adaptation of sigma mutation parameter ";
		lOSS << "(internal parameter of the 1/5th-rule, do not modify).";
		Register::Description lDescription(
			"Internal adaptation parameter",
			"UInt",
			"0",
			lOSS.str());
		mSuccessCount = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("es.adapt.success", new UInt(0), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Number of mutation observed since last adaptation of sigma mutation parameter ";
		lOSS << "(internal parameter of the 1/5th-rule, do not modify).";
		Register::Description lDescription(
			"Internal adaptation parameter",
			"UInt",
			"0",
			lOSS.str());
		mMutationsCount = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("es.adapt.count", new UInt(0), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Modulation factor when adapting sigma values. Lower value means stronger ";
		lOSS << "modification of the sigma values at each adaptation. Value domain is ]0,1[.";
		Register::Description lDescription(
			"Sigma adaptation factor",
			"Double",
			"0.85",
			lOSS.str());
		mSigmaAdaptFactor = castHandleT<Double>(
			ioSystem.getRegister().insertEntry("es.adapt.alpha", new Double(0.85), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Standard deviation of values added to real-values vector numbers at ";
		lOSS << "each Gaussian mutation. Value can be a scalar, which state the sigma for ";
		lOSS << "all float vector parameters, or a vector which state the sigma ";
		lOSS << "for the parameters individually. If the sigma vector size is smaller than the ";
		lOSS << "float vector size, the sigma used for the last values of the ";
		lOSS << "float vector is equal to the last value of the sigma vector.";
		Register::Description lDescription(
			"Gaussian mutation std deviation",
			"DoubleArray",
			"0.1",
			lOSS.str());
		mMutateGaussSigma = castHandleT<DoubleArray>(
			ioSystem.getRegister().insertEntry(mMutateGaussSigmaName, new DoubleArray(1, 0.1), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Breeds one child through the subtree and updates the 1/5th rule.
 *  \param inBreedingPool Breeding pool, passed to the subtree; the parent is read
 *    from it.
 *  \param inChild Node of this operator's child in the breeder tree; must not be
 *    NULL.
 *  \param ioContext Evolutionary context; its individual index designates the
 *    parent after the subtree has run.
 *  \return The individual the subtree produced, unchanged.
 *  \throw Beagle::ValidationException If `es.adapt.alpha` is not in ]0,1[.
 *
 *  Counts the mutation and its success, and at the end of a period adapts the
 *  standard deviations and resets the counters, as described in the class
 *  description. Logs each success or failure at the verbose level and each
 *  adaptation at the detailed level.
 */
Individual::Handle ES::AdaptOneFifthRuleOp::breed(Individual::Bag&           inBreedingPool,
                                                  const BreederNode::Handle& inChild,
                                                  Context&                   ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_NonNullPointerAssertM(inChild);
	Beagle_NonNullPointerAssertM(inChild->getBreederOp());
	Beagle_ValidateParameterM((mSigmaAdaptFactor->getWrappedValue() > 0.0) && (mSigmaAdaptFactor->getWrappedValue() < 1.0),
	                          "es.adapt.alpha",
	                          "not in ]0,1[");
	Individual::Handle lIndiv =
		inChild->getBreederOp()->breed(inBreedingPool, inChild->getFirstChild(), ioContext);

	// Look whether the mutation is successful.
	Fitness::Handle lFitParent = inBreedingPool[ioContext.getIndividualIndex()]->getFitness();
	Fitness::Handle lFitChild = lIndiv->getFitness();
	if((lFitChild != NULL) && (lFitParent != NULL)) {

		// Check whether the mutation is successful or not.
		const bool lSuccessful = (*lFitChild) > (*lFitParent);
		if(lSuccessful) {
			++mSuccessCount->getWrappedValue();
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"Successful mutation");
		} else {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"The mutation is not successful");
		}
		++mMutationsCount->getWrappedValue();

		// At the end of each adaptation period, adapt sigma from the success rate of
		// that period, then start a new period (1/5th success rule: Rechenberg 1973,
		// Schwefel 1981).
		if(mMutationsCount->getWrappedValue() >= mAdaptationPeriod->getWrappedValue()) {
			const double lSuccessRate = double(mSuccessCount->getWrappedValue()) /
				double(mMutationsCount->getWrappedValue());
			if(lSuccessRate > 0.2) {
				for(unsigned int i = 0; i < mMutateGaussSigma->size(); ++i) {
					(*mMutateGaussSigma)[i] /= mSigmaAdaptFactor->getWrappedValue();
				}
				Beagle_LogDetailedM(
					ioContext.getSystem().getLogger(),
					string("Increasing the sigma value by a factor ") +
						dbl2str(1. / mSigmaAdaptFactor->getWrappedValue()));
				Beagle_LogVerboseM(
					ioContext.getSystem().getLogger(),
					string("Sigma value after the increase: ") + mMutateGaussSigma->serialize());
			} else if(lSuccessRate < 0.2) {
				for(unsigned int i = 0; i < mMutateGaussSigma->size(); ++i) {
					(*mMutateGaussSigma)[i] *= mSigmaAdaptFactor->getWrappedValue();
				}
				Beagle_LogDetailedM(
					ioContext.getSystem().getLogger(),
					string("Reducing the sigma value by a factor ") +
						dbl2str(mSigmaAdaptFactor->getWrappedValue()));
				Beagle_LogVerboseM(
					ioContext.getSystem().getLogger(),
					string("Sigma value after the reduction: ") + mMutateGaussSigma->serialize());
			} else {
				Beagle_LogDetailedM(
					ioContext.getSystem().getLogger(),
					"Sigma value unchanged");
			}
			mSuccessCount->getWrappedValue() = 0;
			mMutationsCount->getWrappedValue() = 0;
		}
	}

	return lIndiv;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Not implemented: the operator works only as a breeder.
 *  \param ioDeme Unused.
 *  \param ioContext Unused.
 *  \throw Beagle::InternalException Always (undefined method).
 */
void ES::AdaptOneFifthRuleOp::operate(Deme& /*ioDeme*/, Context& /*ioContext*/)
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("operate", "ES::AdaptOneFifthRuleOp", getName());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator's element.
 *  \param inIter XML node of the element, whose tag must be the operator's name.
 *  \param ioSystem Evolutionary system; unused.
 *  \throw Beagle::IOException If the node is not an element named after the
 *    operator.
 *
 *  Reads the optional attribute `mutgausssigma`, the register key of the adapted
 *  standard deviations; the child subtree is read by the breeder node, not here.
 */
void ES::AdaptOneFifthRuleOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	string lMutateGaussSigmaReadName = inIter->getAttribute("mutgausssigma");
	if(lMutateGaussSigmaReadName.empty() == false) mMutateGaussSigmaName = lMutateGaussSigmaReadName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the attributes of the operator's element.
 *  \param ioStreamer XML streamer, positioned inside the opened element.
 *  \param inIndent Whether the output is indented.
 *
 *  Writes what Beagle::BreederOp::writeContent() writes, then the attribute
 *  `mutgausssigma`.
 */
void ES::AdaptOneFifthRuleOp::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	Beagle::BreederOp::writeContent(ioStreamer, inIndent);
	ioStreamer.insertAttribute("mutgausssigma", mMutateGaussSigmaName);
	Beagle_StackTraceEndM();
}
