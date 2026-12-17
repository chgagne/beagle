/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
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
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/ES/AdaptOneFifthRuleOp.hpp
 *  \brief  Definition of the class ES::AdaptOneFifthRuleOp.
 *  \author Christian Gagne <cgagne@gmail.com>
 */

#ifndef Beagle_ES_AdaptOneFifthRuleOp_hpp
#define Beagle_ES_AdaptOneFifthRuleOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/FltVec.hpp"


namespace Beagle
{

namespace ES
{

/*!
 *  \class AdaptOneFifthRuleOp Beagle/ES/AdaptOneFifthRuleOp.hpp
 *    "Beagle/ES/AdaptOneFifthRuleOp.hpp"
 *  \brief Operator class to adapt mutation sigma according to the 1/5th-rule.
 *  \ingroup ESF
 *
 *  Each bred child is compared with its parent; a child with a better fitness is a
 *  success. After every period of \c es.adapt.period mutations, sigma is divided by
 *  \c es.adapt.alpha if the success rate of that period is above 1/5, multiplied by it
 *  if the rate is below 1/5, and left unchanged otherwise; the counters
 *  \c es.adapt.success and \c es.adapt.count then restart from zero. References:
 *  I. Rechenberg, Evolutionsstrategie (1973); H.-P. Schwefel, Numerical Optimization
 *  of Computer Models (1981).
 */
class AdaptOneFifthRuleOp : public BreederOp
{

public:

	//! ES::AdaptOneFifthRuleOp allocator type.
	typedef AllocatorT<AdaptOneFifthRuleOp, BreederOp::Alloc>
		Alloc;
	//! ES::AdaptOneFifthRuleOp handle type.
	typedef PointerT<AdaptOneFifthRuleOp, BreederOp::Handle>
		Handle;
	//! ES::AdaptOneFifthRuleOp bag type.
	typedef ContainerT<AdaptOneFifthRuleOp, BreederOp::Bag>
		Bag;

	explicit AdaptOneFifthRuleOp(std::string inSigmaName = "fltvec.mutgauss.sigma",
	                             std::string inName = "ES-AdaptOneFifthRuleOp");
	virtual ~AdaptOneFifthRuleOp()
	{ }

	virtual Individual::Handle breed(Individual::Bag&    inBreedingPool,
	                                 BreederNode::Handle inChild,
	                                 Context&            ioContext);
	virtual double             getBreedingProba(BreederNode::Handle inChild);
	virtual void               operate(Deme& ioDeme, Context& ioContext);
	virtual void               readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void               registerParams(System& ioSystem);
	virtual void               writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	UInt::Handle        mAdaptationPeriod;      //!< Number of observations before adapting sigma.
	UInt::Handle        mSuccessCount;          //!< Number of successful mutations observed.
	UInt::Handle        mMutationsCount;        //!< Number of mutations observed.
	Double::Handle      mSigmaAdaptFactor;      //!< Adaptation factor to use to modify sigma.
	DoubleArray::Handle mMutateGaussSigma;      //!< Sigma values.
	std::string         mMutateGaussSigmaName;  //!< Sigma parameter name.
};

}
}

#endif // Beagle_ES_AdaptOneFifthRuleOp_hpp
