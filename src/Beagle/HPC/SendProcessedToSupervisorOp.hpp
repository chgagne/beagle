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
 *  \file   beagle/HPC/SendProcessedToSupervisorOp.hpp
 *  \brief  Definition of the class HPC::SendProcessedToSupervisorOp.
 *  \author Felix-Antoine Fortin
 *  $Revision: 1.3 $
 *  $Date: 2007/08/13 01:04:52 $
 */
 
#ifndef Beagle_HPC_SendProcessedToSupervisorOp_hpp
#define Beagle_HPC_SendProcessedToSupervisorOp_hpp

#include "Beagle/HPC.hpp"

namespace Beagle{

namespace HPC{

	/*!
	 *  \class SendProcessedToSupervisorOp beagle/HPC/SendProcessedToSupervisorOp.hpp "beagle/HPC/SendProcessedToSupervisorOp.hpp"
	 *  \brief Send processed individuals to supervisor parent node.
	 *  \warning This operator cannot be used if the number of individuals is variable during the evolution.
	 *  This operator uses the ProcessingBuffer member of the deme to determine which individuals
	 *  were modified during the current generation. It sends three messages. The first message
	 *  contains the number of individuals who where modified. The second message contains a list
	 *  of the individual's index. The third message is the individual's genotypes.
	 */
	class SendProcessedToSupervisorOp : public Beagle::Operator {

	public:

		//! MaxFctEvalOp allocator type.
		typedef Beagle::AllocatorT<SendProcessedToSupervisorOp,Beagle::Operator::Alloc> Alloc;
		//!< MaxFctEvalOp handle type.
		typedef Beagle::PointerT<SendProcessedToSupervisorOp,Beagle::Operator::Handle> Handle;
		//!< MaxFctEvalOp bag type.
		typedef Beagle::ContainerT<SendProcessedToSupervisorOp,Beagle::Operator::Bag> Bag;

		explicit SendProcessedToSupervisorOp(std::string inName="HPC-SendProcessedToSupervisorOp");
		virtual ~SendProcessedToSupervisorOp() { }

		virtual void operate(Deme& ioDeme, Context& ioContext);
		virtual void init(System& ioSystem);
	protected:
		HPC::MPICommunication::Handle mComm;
	};
}
}
#endif 

