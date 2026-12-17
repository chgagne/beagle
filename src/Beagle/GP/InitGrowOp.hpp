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
 *  \file   beagle/GP/InitGrowOp.hpp
 *  \brief  Definition of the class GP::InitGrowOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#ifndef Beagle_GP_InitGrowOp_hpp
#define Beagle_GP_InitGrowOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/EC/InitializationOp.hpp"
#include "Beagle/Core/UInt.hpp"
#include "Beagle/Core/Bool.hpp"
#include "Beagle/GP/Tree.hpp"


namespace Beagle
{
namespace GP
{

/*!
 *  \class InitGrowOp beagle/GP/InitGrowOp.hpp "beagle/GP/InitGrowOp.hpp"
 *  \brief GP trees "grow" initialization operator class.
 *  \ingroup GPF
 *  \ingroup GPOp
 *  \ingroup GPPop
 */
class InitGrowOp : public GP::InitializationOp
{

public:

	//! GP::InitGrowOp allocator type.
	typedef AllocatorT<InitGrowOp, Beagle::GP::InitializationOp::Alloc>
		Alloc;
	//! GP::InitGrowOp handle type.
	typedef PointerT<InitGrowOp, Beagle::GP::InitializationOp::Handle>
		Handle;
	//! GP::InitGrowOp bag type.
	typedef ContainerT<InitGrowOp, Beagle::GP::InitializationOp::Bag>
		Bag;

	explicit InitGrowOp(std::string inReproProbaName = "ec.repro.prob",
	                    std::string inName = "GP-InitGrowOp");
	virtual ~InitGrowOp()
	{ }

	virtual void         registerParams(Beagle::System& ioSystem);
	virtual unsigned int initTree(GP::Tree&    outTree,
	                              unsigned int inMinDepth,
	                              unsigned int inMaxDepth,
	                              GP::Context& ioContext) const;

protected:

	unsigned int initSubTreeGrow(GP::Tree&    ioTree,
	                             unsigned int inMinDepth,
	                             unsigned int inMaxDepth,
	                             GP::Context& ioContext) const;

	Bool::Handle mKozaGrow;         //!< Flag to force 'grow' as defined by Koza in GPI (and used in GPII).
};

}
}

#endif // Beagle_GP_InitGrowOp_hpp
