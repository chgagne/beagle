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
 *  \file   beagle/HPC/RecvFitnessFromEvaluatorOp.hpp
 *  \brief  Definition of the class HPC::RecvFitnessFromEvaluatorOp.
 *  \author Felix-Antoine Fortin
 *  $Revision: $
 *  $Date: $
 */
 
#ifndef Beagle_HPC_RecvDemeFromEvaluatorOp_hpp
#define Beagle_HPC_RecvDemeFromEvaluatorOp_hpp

#include "Beagle/HPC.hpp"

namespace Beagle {

namespace HPC {

	/*!
	 *  \class RecvFitnessFromEvaluatorOp beagle/HPC/RecvFitnessFromEvaluatorOp.hpp "beagle/HPC/RecvFitnessFromEvaluatorOp.hpp"
	 *  \brief Reception of groups of individuals fitness from evaluators childs.
	 *	This operator should be used by an Evolver node. It receives the fitnesses from the evaluators
	 *	and then using the ProcessingBuffer, it associates each fitness to its corresponding individual.
	 */
	class RecvFitnessFromEvaluatorOp : public Beagle::EvaluationOp {

	public:

		//! RecvFitnessFromEvaluatorOp allocator type.
		typedef Beagle::AllocatorT<RecvFitnessFromEvaluatorOp,Beagle::EvaluationOp::Alloc> Alloc;
		//!< RecvFitnessFromEvaluatorOp handle type.
		typedef Beagle::PointerT<RecvFitnessFromEvaluatorOp,Beagle::EvaluationOp::Handle> Handle;
		//!< RecvFitnessFromEvaluatorOp bag type.
		typedef Beagle::ContainerT<RecvFitnessFromEvaluatorOp,Beagle::EvaluationOp::Bag> Bag;

		explicit RecvFitnessFromEvaluatorOp(std::string inName="HPC-RecvFitnessFromEvaluatorOp");
		virtual ~RecvFitnessFromEvaluatorOp() { }
		
		virtual Beagle::Fitness::Handle evaluate(Individual& inIndividual, Context& ioContext);
		virtual void operate(Deme& ioDeme, Context& ioContext);
		
		virtual void init(System& ioSystem);
	protected:
		HPC::MPICommunication::Handle mComm;
	};
}
}

#endif //Beagle_HPC_RecvDemeFromEvaluatorOp_hpp

