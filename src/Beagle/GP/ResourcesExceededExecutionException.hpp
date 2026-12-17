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
 *  \file   Beagle/GP/ResourcesExceededExecutionException.hpp
 *  \brief  Definition of class GP::ResourcesExceededExecutionException.
 *  \author Christian Gagne <cgagne@gmail.com>
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 *
 *  Declares Beagle::GP::ResourcesExceededExecutionException, the base class of the
 *  exceptions thrown when the interpretation of a tree exceeds a limit.
 */

#ifndef Beagle_GP_ResourcesExceededExecutionException_hpp
#define Beagle_GP_ResourcesExceededExecutionException_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Exception.hpp"
#include "Beagle/GP/ExecutionException.hpp"


namespace Beagle
{
namespace GP
{

/*!
 *  \class ResourcesExceededExecutionException Beagle/GP/ResourcesExceededExecutionException.hpp "Beagle/GP/ResourcesExceededExecutionException.hpp"
 *  \brief Base class of the exceptions that stop the interpretation of a tree when it
 *    exceeds a resource limit.
 *  \ingroup GPF
 *  \ingroup Except
 *
 *  A Beagle::GP::Context can limit the interpretation of a tree to a number of
 *  executed nodes and to a time (Beagle::GP::Context::setAllowedNodesExecution(),
 *  Beagle::GP::Context::setAllowedExecutionTime()); by default there is no limit.
 *  The argument methods of Beagle::GP::Primitive check both limits before executing
 *  each child, and throw a Beagle::GP::MaxNodesExecutionException or a
 *  Beagle::GP::MaxTimeExecutionException, the two subclasses. Catching this class
 *  catches both: an evaluation operator that sets a limit (for programs that may
 *  loop or grow without bound) catches it around the interpretation and gives the
 *  individual a penalty fitness. No library operator or shipped example catches it.
 *
 *  \sa Beagle::GP::ExecutionException, Beagle::GP::Context
 */
class ResourcesExceededExecutionException : public ExecutionException
{

public:

	//! ResourcesExceededExecutionException allocator type.
	typedef AllocatorT<ResourcesExceededExecutionException, ExecutionException::Alloc>
		Alloc;
	//! ResourcesExceededExecutionException handle type.
	typedef PointerT<ResourcesExceededExecutionException, ExecutionException::Handle>
		Handle;
	//! ResourcesExceededExecutionException bag type.
	typedef ContainerT<ResourcesExceededExecutionException, ExecutionException::Bag>
		Bag;

	explicit ResourcesExceededExecutionException(std::string inMessage = "");
	//! Destructor.
	virtual ~ResourcesExceededExecutionException() throw()
	{ }

	virtual const char* getExceptionName() const throw();
};

}
}

#endif // Beagle_GP_ResourcesExceededExecutionException_hpp
