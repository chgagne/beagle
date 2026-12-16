/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2007 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 3 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 *
 */

/*!
 *  \file   Beagle/Core/Timer.hpp
 *  \brief  Definition of the class Timer.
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
 *  Replaces PACC::Timer with the same method names, except that getCount() and the
 *  Timer(bool inHardware) constructor are removed. The clock is monotonic (PACC::Timer
 *  read gettimeofday, which jumps when the system clock is adjusted), and
 *  getCountPeriod() returns the clock period, typically 1e-9 s instead of 1e-6 s.
 *  The value is in seconds since construction or the last reset().
 */
class Timer
{

public:

	//! Construct a timer; it starts running at once.
	Timer() :
		mStart(Clock::now())
	{ }

	//! \return Seconds elapsed since construction or the last reset().
	double getValue() const
	{
		return std::chrono::duration<double>(Clock::now() - mStart).count();
	}

	//! Set the timer value back to 0 seconds.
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

	Clock::time_point mStart;   //!< Time of construction or last reset.
};

}

#endif // Beagle_Core_Timer_hpp
