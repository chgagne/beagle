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
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/GP/MaxNodesExecutionException.hpp
 *  \brief  Definition of class GP::MaxNodesExecutionException.
 *  \author Christian Gagne <cgagne@gmail.com>
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 *
 *  Declares Beagle::GP::MaxNodesExecutionException, thrown when a GP program
 *  exceeds its number of executed nodes.
 */

#ifndef Beagle_GP_MaxNodesExecutionException_hpp
#define Beagle_GP_MaxNodesExecutionException_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Exception.hpp"
#include "Beagle/GP/ExecutionException.hpp"
#include "Beagle/GP/ResourcesExceededExecutionException.hpp"


namespace Beagle
{
namespace GP
{

/*!
 *  \class MaxNodesExecutionException Beagle/GP/MaxNodesExecutionException.hpp "Beagle/GP/MaxNodesExecutionException.hpp"
 *  \brief Thrown when a GP program executes more nodes than allowed.
 *  \ingroup GPF
 *  \ingroup Except
 *
 *  Beagle::GP::Context counts the nodes executed by the current run: run() and
 *  interpret() reset the count and count the root, and each child executed
 *  (Beagle::GP::Primitive::getArgument() and its variants) and each module or
 *  ADF call adds one. Beagle::GP::Context::incrementNodesExecuted() throws this
 *  exception as soon as the count exceeds the limit set by
 *  Beagle::GP::Context::setAllowedNodesExecution(). The limit is UINT_MAX by
 *  default and no library code lowers it, so the exception is thrown only when
 *  the application sets a limit on the context, typically to stop overly long
 *  programs and give them a poor fitness.
 *
 *  \sa Beagle::GP::MaxTimeExecutionException, Beagle::GP::Context
 */
class MaxNodesExecutionException : public ResourcesExceededExecutionException
{

public:

	//! MaxNodesExecutionException allocator type.
	typedef AllocatorT<MaxNodesExecutionException, ResourcesExceededExecutionException::Alloc>
		Alloc;
	//! MaxNodesExecutionException handle type.
	typedef PointerT<MaxNodesExecutionException, ResourcesExceededExecutionException::Handle>
		Handle;
	//! MaxNodesExecutionException bag type.
	typedef ContainerT<MaxNodesExecutionException, ResourcesExceededExecutionException::Bag>
		Bag;

	explicit MaxNodesExecutionException(std::string  inMessage = "",
	                                    unsigned int inNodesExecuted = 0,
	                                    unsigned int inMaxNodesAllowed = 0);
	//! Destructor.
	virtual ~MaxNodesExecutionException() throw()
	{ }

	virtual const char* getExceptionName() const throw();

	/*!
	 *  \brief Returns the number of nodes executed, the one that exceeded the limit included.
	 *  \return Count of executed nodes when the exception was thrown.
	 */
	inline unsigned int getNodesExecuted() const
	{
		Beagle_StackTraceBeginM();
		return mNodesExecuted;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the limit that was exceeded.
	 *  \return Maximum number of executed nodes allowed.
	 */
	inline unsigned int getMaxNodesAllowed() const
	{
		Beagle_StackTraceBeginM();
		return mMaxNodesAllowed;
		Beagle_StackTraceEndM();
	}

protected:

	unsigned int mNodesExecuted;    //!< Number of nodes executed, the one that exceeded the limit included.
	unsigned int mMaxNodesAllowed;  //!< Maximum number of nodes execution allowed.
};

}
}

#endif // Beagle_GP_MaxNodesExecutionException_hpp
