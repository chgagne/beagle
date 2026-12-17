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
 *  \file   Beagle/STGP/ValidateOp.hpp
 *  \brief  Definition of the class STGP::ValidateOp.
 *  \author Matthew Walker
 *
 *  Declares Beagle::STGP::ValidateOp, an operator that checks that every
 *  individual of a deme is valid.
 */

#ifndef Beagle_STGP_ValidateOp_hpp
#define Beagle_STGP_ValidateOp_hpp

#include "Beagle/Core/Operator.hpp"

namespace Beagle
{
namespace STGP
{


/*!
 *  \class ValidateOp Beagle/STGP/ValidateOp.hpp "Beagle/STGP/ValidateOp.hpp"
 *  \brief Debugging operator: stops the evolution if an individual of the deme is
 *    not valid.
 *  \ingroup STGPF
 *  \ingroup GPOp
 *
 *  Placed in the main-loop set of an evolver, after the operators under
 *  suspicion, it calls Beagle::GP::Individual::validate() on each individual of
 *  the deme: every node of every tree must accept its position (strong typing,
 *  ADF, argument and module rules; see the \ref STGPF "STGP Framework" page). It
 *  changes nothing. Its factory name is `GP-ValidateOp`, and its XML element has
 *  no attribute:
 *  \code{.xml}
 *  <GP-ValidateOp/>
 *  \endcode
 *  The reasons for a failure are logged by the validation methods, at the
 *  verbose level (types, failing node and tree) or the debug level (ADF
 *  checks).
 */
class ValidateOp : public Operator
{

public:

	//! STGP::ValidateOp allocator type.
	typedef AllocatorT<ValidateOp, Operator::Alloc>
		Alloc;
	//! STGP::ValidateOp handle type.
	typedef PointerT<ValidateOp, Operator::Handle>
		Handle;
	//! STGP::ValidateOp bag type.
	typedef ContainerT<ValidateOp, Operator::Bag>
		Bag;

	explicit ValidateOp(std::string inName = "GP-ValidateOp");
	//! Destructor.
	virtual ~ValidateOp()
	{ }

	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);
};

}
}

#endif // Beagle_STGP_ValidateOp_hpp
