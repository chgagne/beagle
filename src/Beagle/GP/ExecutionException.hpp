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
 *  \file   Beagle/GP/ExecutionException.hpp
 *  \brief  Definition of class GP::ExecutionException.
 *  \author Christian Gagne <cgagne@gmail.com>
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 *
 *  Declares Beagle::GP::ExecutionException, the base of the exceptions thrown
 *  while a GP program runs.
 */

#ifndef Beagle_GP_ExecutionException_hpp
#define Beagle_GP_ExecutionException_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Exception.hpp"


namespace Beagle
{
namespace GP
{

/*!
 *  \class ExecutionException Beagle/GP/ExecutionException.hpp "Beagle/GP/ExecutionException.hpp"
 *  \brief Base of the exceptions that stop the execution of a GP program.
 *  \ingroup GPF
 *  \ingroup Except
 *
 *  These exceptions report a problem with the program being run, not with the
 *  framework, so an evaluation operator can catch them and give the individual
 *  a poor fitness. The library throws only the resource-limit subclasses,
 *  derived through Beagle::GP::ResourcesExceededExecutionException:
 *  Beagle::GP::MaxNodesExecutionException and
 *  Beagle::GP::MaxTimeExecutionException, both from Beagle::GP::Context.
 *  Nothing in the library catches them: an exception not caught by the
 *  application's evaluation operator stops the evolution.
 *
 *  \sa Beagle::GP::ResourcesExceededExecutionException
 */
class ExecutionException : public Beagle::Exception
{

public:

	//! ExecutionException allocator type.
	typedef AllocatorT<GP::ExecutionException, Beagle::Exception::Alloc>
		Alloc;
	//! ExecutionException handle type.
	typedef PointerT<GP::ExecutionException, Beagle::Exception::Handle>
		Handle;
	//! ExecutionException bag type.
	typedef ContainerT<GP::ExecutionException, Beagle::Exception::Bag>
		Bag;

	explicit ExecutionException(std::string inMessage = "");
	//! Destructor.
	virtual ~ExecutionException() throw()
	{ }

	virtual const char* getExceptionName() const throw();
};

}
}

#endif // Beagle_GP_ExecutionException_hpp
