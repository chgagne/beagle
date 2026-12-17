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
 *  \file   IPDEvalOp.hpp
 *  \brief  Definition of the type IPDEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

/*!
 *  \defgroup IPD Iterated Prisoner's Dilemma Co-evolution GA Example
 *  \brief Iterated Prisoner's Dilemma (ipd): Co-evolution GA example with Open BEAGLE.
 *
 *  \par Objective
 *  Find solutions to the iterated prisoner's dilemma that get the highest reward for
 *  its actions.
 *
 *  \par Representation
 *  Bit strings made of 3 bits, each an action (0=defect, 1=cooperate). The first bit
 *  is the action at the first turn, the second bit the action to take when the
 *  companion cooperated at the last turn, and the third bit the action to take when
 *  the companion defected at the last turn. For example, 1-1-0 is tit for tat.
 *
 *  \par Fitness
 *  Each evaluation is a game of 8 turns (iterations); the fitness is the sum of the
 *  points of the turns. The points of a turn are the standard prisoner's dilemma
 *  payoffs (T > R > P > S and 2R > T + S, so that mutual cooperation pays more than
 *  alternating exploitation, while defecting is better in a single turn):
 *  - T = 5 points (temptation) if the player defects and the companion cooperates.
 *  - R = 3 points (reward) if both cooperate.
 *  - P = 1 point (punishment) if both defect.
 *  - S = 0 points (sucker) if the player cooperates and the companion defects.
 *
 */

#ifndef IPDEvalOp_hpp
#define IPDEvalOp_hpp

#include "Beagle/Coev.hpp"
#include <vector>


/*!
 *  \class IPDEvalOp IPDEvalOp.hpp "IPDEvalOp.hpp"
 *  \brief Co-evolution evaluation class operator for the iterated prisoner's dilemma.
 *  \ingroup IPD
 */
class IPDEvalOp : public Beagle::Coev::EvaluationOp
{

public:

	//! IPDEvalOp allocator type.
	class Alloc : public Beagle::Coev::EvaluationOp::Alloc
	{
	public:
		explicit Alloc(unsigned int inSetID) :
			mSetID(inSetID)
		{ }
		virtual Beagle::Object* allocate() const;
		virtual Beagle::Object* clone(const Beagle::Object& inOriginal) const;
		virtual void            copy(Beagle::Object& outCopy, const Beagle::Object& inOriginal) const;
	protected:
		unsigned int mSetID;   //!< ID of the evaluation sets of the population.
	};
	//!< IPDEvalOp handle type.
	typedef Beagle::PointerT<IPDEvalOp, Beagle::Coev::EvaluationOp::Handle>
		Handle;
	//!< IPDEvalOp bag type.
	typedef Beagle::ContainerT<IPDEvalOp, Beagle::Coev::EvaluationOp::Bag>
		Bag;

	explicit IPDEvalOp(unsigned int inSetID);

	virtual void evaluateSets(Beagle::Coev::EvaluationOp::EvalSetVector& ioSets);
	virtual void makeSets(Beagle::Individual::Bag& ioIndivBag,
	                      Beagle::Context::Handle  ioContext);

protected:

	unsigned int mSetID;   //!< ID of the evaluation sets of the population (0 or 1).

	void playIPD(const Beagle::Individual& inInd1, const Beagle::Individual& inInd2,
	             unsigned int& outScoreInd1, unsigned int& outScoreInd2) const;
};

#endif // IPDEvalOp_hpp
