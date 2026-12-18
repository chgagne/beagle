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
 *  \file   beagle/HPC/EvaluationOp.hpp
 *  \brief  Definition of the class EvaluationOp.
 *  \author Felix-Antoine Fortin
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: $
 *  $Date: $
 */

#ifndef Beagle_HPC_EvaluationOpBreederOp_hpp
#define Beagle_HPC_EvaluationOp_hpp

#include "Beagle/HPC.hpp"
namespace Beagle
{
namespace HPC
{
/*!
 *  \class EvaluationOp beagle/HPC/EvaluationOp.hpp "beagle/HPC/EvaluationOp.hpp"
 *  \brief Abstract evaluation operator class.
 *  \ingroup ECF
 *  \ingroup Op
 *  \ingroup FitStats
 */
class EvaluationOp : public Beagle::EvaluationOp
{

public:
	//! EvaluationOp allocator type.
	typedef AbstractAllocT<HPC::EvaluationOp,Beagle::EvaluationOp::Alloc> Alloc;
	//! EvaluationOp handle type.
	typedef PointerT<HPC::EvaluationOp,Beagle::EvaluationOp::Handle> Handle;
	//! EvaluationOp bag type.
	typedef ContainerT<HPC::EvaluationOp,Beagle::EvaluationOp::Bag> Bag;

	explicit EvaluationOp(std::string inName="HPC-EvaluationOp");
	virtual ~EvaluationOp()
	{ }
	virtual void operate(Deme& ioDeme, Context& ioContext);
};
}
}

#endif // Beagle_HPC_EvaluationOp_hpp
