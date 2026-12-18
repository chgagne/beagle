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
 *  \file   Beagle/GP/MaxTimeExecutionException.hpp
 *  \brief  Definition of class GP::MaxTimeExecutionException.
 *  \author Christian Gagne <cgagne@gmail.com>
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 *
 *  Declares Beagle::GP::MaxTimeExecutionException, thrown when a GP program
 *  exceeds its execution time.
 */

#ifndef Beagle_GP_MaxTimeExecutionException_hpp
#define Beagle_GP_MaxTimeExecutionException_hpp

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
 *  \class MaxTimeExecutionException Beagle/GP/MaxTimeExecutionException.hpp "Beagle/GP/MaxTimeExecutionException.hpp"
 *  \brief Thrown when a GP program runs longer than allowed.
 *  \ingroup GPF
 *  \ingroup Except
 *
 *  Beagle::GP::Context times the current run with its execution timer, reset by
 *  Beagle::GP::Individual::run() and Beagle::GP::Tree::interpret().
 *  Beagle::GP::Context::checkExecutionTime() throws this exception when the
 *  elapsed time exceeds the limit set by
 *  Beagle::GP::Context::setAllowedExecutionTime(), in seconds. The check is made
 *  before each child is executed (Beagle::GP::Primitive::getArgument() and its
 *  variants), after each module or ADF call and at the end of the run, so a
 *  single long primitive is not interrupted. A limit of 0 (the default) disables the
 *  check; no library code sets one.
 *
 *  \sa Beagle::GP::MaxNodesExecutionException, Beagle::GP::Context
 */
class MaxTimeExecutionException : public ResourcesExceededExecutionException
{

public:

	//! MaxTimeExecutionException allocator type.
	typedef AllocatorT<MaxTimeExecutionException, ResourcesExceededExecutionException::Alloc>
		Alloc;
	//! MaxTimeExecutionException handle type.
	typedef PointerT<MaxTimeExecutionException, ResourcesExceededExecutionException::Handle>
		Handle;
	//! MaxTimeExecutionException bag type.
	typedef ContainerT<MaxTimeExecutionException, ResourcesExceededExecutionException::Bag>
		Bag;

	explicit MaxTimeExecutionException(std::string inMessage = "",
	                                   double      inTimeElapsed = 0.0,
	                                   double      inMaxTimeAllowed = 0.0);
	//! Destructor.
	virtual ~MaxTimeExecutionException() throw()
	{ }

	virtual const char* getExceptionName() const throw();

	/*!
	 *  \brief Returns the time measured when the limit was found exceeded.
	 *  \return Elapsed execution time, in seconds.
	 */
	inline double getTimeElapsed() const
	{
		Beagle_StackTraceBeginM();
		return mTimeElapsed;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the limit that was exceeded.
	 *  \return Maximum execution time allowed, in seconds.
	 */
	inline double getMaxTimeAllowed() const
	{
		Beagle_StackTraceBeginM();
		return mMaxTimeAllowed;
		Beagle_StackTraceEndM();
	}

protected:

	double mTimeElapsed;     //!< Elapsed execution time when the limit was found exceeded, in seconds.
	double mMaxTimeAllowed;  //!< Maximum execution time allowed, in seconds.
};

}
}

#endif // Beagle_GP_MaxTimeExecutionException_hpp
