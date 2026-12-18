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
 *  \file   beagle/HPC/DistributeDemeToEvaluatorsOp.hpp
 *  \brief  Definition of the class HPC::DistributeDemeToEvaluatorsOp.
 *  \author Felix-Antoine Fortinsize
 *  \author Maxime Girardin
 *  \author Yannick Morin-Rivest
 *  \author Mathieu Couillard
 *  $Revision: 1.3 $
 *  $Date: 2007/08/13 00:57:42 $
 */

#ifndef Beagle_HPC_DistributeDemeToEvaluatorsOp_hpp
#define Beagle_HPC_DistributeDemeToEvaluatorsOp_hpp

#include "Beagle/HPC.hpp"

namespace Beagle{

namespace HPC{

	/*!
	 *  \class DistributeDemeToEvaluatorsOp beagle/HPC/DistributeDemeToEvaluatorsOp.hpp "beagle/HPC/DistributeDemeToEvaluatorsOp.hpp"
	 *  \brief Distribute individuals groups to evaluators nodes childs.
	 */
	class DistributeDemeToEvaluatorsOp : public Beagle::Operator {

	public:

		//! DistributeDemeToEvaluatorsOp allocator type.
		typedef Beagle::AllocatorT<DistributeDemeToEvaluatorsOp,Beagle::Operator::Alloc>
		Alloc;
		//!< DistributeDemeToEvaluatorsOp handle type.
		typedef Beagle::PointerT<DistributeDemeToEvaluatorsOp,Beagle::Operator::Handle>
		Handle;
		//!< DistributeDemeToEvaluatorsOp bag type.
		typedef Beagle::ContainerT<DistributeDemeToEvaluatorsOp,Beagle::Operator::Bag>
		Bag;

		explicit DistributeDemeToEvaluatorsOp(std::string inName=
						      "HPC-DistributeDemeToEvaluatorsOp");
		//! DistributeDemeToEvaluator object destructor.
		virtual ~DistributeDemeToEvaluatorsOp() { }

		virtual void operate(Deme& ioDeme, Context& ioContext);
		virtual void init(System& ioSystem);
	protected:
		//! Handle to the MPICommunication component.
		HPC::MPICommunication::Handle mComm;

	};
}
}

#endif //Beagle_HPC_DistributeDemeToEvaluatorsOp

