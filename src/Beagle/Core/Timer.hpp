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
 *  \file   Beagle/Core/Timer.hpp
 *  \brief  Definition of the class Timer.
 *
 *  Declares Beagle::Timer, a stopwatch on a monotonic clock.
 */

#ifndef Beagle_Core_Timer_hpp
#define Beagle_Core_Timer_hpp

#include <chrono>

namespace Beagle
{

/*!
 *  \class Timer Beagle/Core/Timer.hpp "Beagle/Core/Timer.hpp"
 *  \brief Stopwatch that is always running, built on std::chrono::steady_clock.
 *  \ingroup Core
 *
 *  The timer starts at construction and never stops: getValue() returns the
 *  seconds elapsed since construction or the last reset(). In the built
 *  libraries it times the interpretation of GP programs, to bound it
 *  (Beagle::GP::Context). The clock is monotonic, so the value never decreases,
 *  even when the system clock is adjusted.
 *
 *  It replaces PACC::Timer with the same method names, except that getCount() and
 *  the Timer(bool inHardware) constructor are removed. PACC::Timer read
 *  gettimeofday(), which jumps when the system clock is adjusted, and
 *  getCountPeriod() now returns the period of std::chrono::steady_clock,
 *  typically \f$10^{-9}\f$ s instead of \f$10^{-6}\f$ s.
 *
 *  A Timer is not a Beagle::Object and has no lock: each thread uses its own.
 */
class Timer
{

public:

	//! Constructs a timer; it starts running at once.
	Timer() :
		mStart(Clock::now())
	{ }

	//! \return Seconds elapsed since construction or the last reset().
	double getValue() const
	{
		return std::chrono::duration<double>(Clock::now() - mStart).count();
	}

	//! Restarts the timer: getValue() counts from now.
	void reset()
	{
		mStart = Clock::now();
	}

	//! \return Period of the underlying clock, in seconds.
	double getCountPeriod() const
	{
		return double(Clock::period::num) / double(Clock::period::den);
	}

private:

	typedef std::chrono::steady_clock Clock;

	Clock::time_point mStart;   //!< Time of construction or of the last reset().
};

}

#endif // Beagle_Core_Timer_hpp
