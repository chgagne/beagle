/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2026 by Christian Gagne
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

// Execution timer: GP::Context::getExecutionTimer() measures wall-clock seconds
// since its last reset(). The tests use the type the context returns, so they
// hold for PACC::Timer (before 4.0) and Beagle::Timer alike.

#include "doctest.h"

#include "Beagle/GP.hpp"

#include <chrono>
#include <thread>
#include <type_traits>
#include <utility>

namespace
{

using ExecutionTimer =
	std::decay_t<decltype(std::declval<Beagle::GP::Context&>().getExecutionTimer())>;

void sleepMs(int inMs)
{
	std::this_thread::sleep_for(std::chrono::milliseconds(inMs));
}

} // namespace

TEST_CASE("Timer value is not negative and grows with time")
{
	ExecutionTimer lTimer;
	lTimer.reset();
	const double lFirst = lTimer.getValue();
	CHECK(lFirst >= 0.0);
	sleepMs(10);
	const double lSecond = lTimer.getValue();
	CHECK(lSecond >= 0.009);
	CHECK(lSecond > lFirst);
	CHECK(lSecond < 5.0);
}

TEST_CASE("Timer reset brings the value back near zero")
{
	ExecutionTimer lTimer;
	sleepMs(20);
	REQUIRE(lTimer.getValue() >= 0.019);
	lTimer.reset();
	CHECK(lTimer.getValue() < 0.015);
}

TEST_CASE("A copied timer keeps the elapsed time")
{
	ExecutionTimer lTimer;
	lTimer.reset();
	sleepMs(20);
	ExecutionTimer lCopy(lTimer);
	CHECK(lCopy.getValue() >= 0.019);
	ExecutionTimer lAssigned;
	lAssigned.reset();
	lAssigned = lTimer;
	CHECK(lAssigned.getValue() >= 0.019);
}

TEST_CASE("Timer count period is positive and small")
{
	ExecutionTimer lTimer;
	CHECK(lTimer.getCountPeriod() > 0.0);
	CHECK(lTimer.getCountPeriod() < 1.0e-3);
}
