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
 *  \file   Beagle/Core/OpenMP.cpp
 *  \brief  Source code of class OpenMP.
 *	\author Francois-Michel De Rainville
 *	\author Felix-Antoine Fortin
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#include <algorithm>
#include <cstdlib>


/*!
 *  \brief Constructs the component, named "OpenMP", with no registered thread count.
 */
Beagle::OpenMP::OpenMP() :
	Beagle::Component("OpenMP"),
	mNumThreads(NULL),
	mBreedParallel(NULL),
	mSerial(NULL),
#if defined(BEAGLE_USE_OMP_R)
	mSerialMode(Beagle::ParallelLoop::eAuto),
#else
	mSerialMode(Beagle::ParallelLoop::eNever),
#endif
	mInitMaxThreads(0)
{ }

/*!
 *  \brief Applies the thread count (STATIC mode); records it (DYNAMIC mode).
 *  \param ioSystem System of the component (unused).
 *  \throw Beagle::RunTimeException In STATIC mode, if `ec.omp.threads` is 0.
 *  \throw Beagle::ValidationException In STATIC mode, if `ec.omp.serial` is not
 *    \c auto, \c never or \c always.
 *
 *  In STATIC mode, turns off dynamic adjustment of the team size
 *  (omp_set_dynamic(0)) and sets the number of threads to `ec.omp.threads`.
 *  In DYNAMIC mode, records omp_get_max_threads(), the count for which the
 *  randomizers are made, as the upper bound of getMaxNumThreads().
 */
void Beagle::OpenMP::init(Beagle::System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
#if defined(BEAGLE_USE_OMP_R)
	if(mNumThreads->getWrappedValue() == 0)
		throw Beagle_RunTimeExceptionM("Parameter ec.omp.threads must be at least 1 (got 0).");
	mSerialMode = parseSerialMode(mSerial->getWrappedValue());
	omp_set_dynamic(0);
	setNumThreads(mNumThreads->getWrappedValue());
#else
	mInitMaxThreads = static_cast<unsigned int>(omp_get_max_threads());
#endif
	Beagle_StackTraceEndM();
}

/*!
 *  \brief Reads the component from its XML element (STATIC mode); does nothing in DYNAMIC mode.
 *  \param inIter XML element `<OpenMP>`.
 *  \param ioSystem System of the component (unused).
 *  \throw Beagle::IOException In STATIC mode, if the element is not `<OpenMP>`, or
 *    if its \c threads attribute is missing or not a non-negative integer (read
 *    strictly since 4.0: "-1" gave 4294967295 and "4x" gave 4).
 *
 *  In STATIC mode, the \c threads attribute overwrites the value of
 *  `ec.omp.threads`, so that a run restarted from a milestone uses the
 *  milestone's thread count. A count given on the command line after
 *  `-OBrestart` is applied after the milestone is read; Beagle::RandomizerMulti
 *  then refuses it if it differs.
 */
void Beagle::OpenMP::readWithSystem([[maybe_unused]] Beagle::XML::ConstIterator inIter, Beagle::System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
#if defined(BEAGLE_USE_OMP_R)
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "OpenMP"))
		throw Beagle_IOExceptionNodeM(*inIter, "tag <OpenMP> expected!");

	std::string lNumThreads = inIter->getAttribute("threads");
	if(lNumThreads.empty())
		throw Beagle_IOExceptionNodeM(*inIter, "expected number of threads!");

	unsigned int lCount = 0;
	if(!Beagle::detail::parseWrappedValue(lNumThreads, lCount)) {
		throw Beagle_IOExceptionNodeM(*inIter, std::string("invalid number of threads '") + lNumThreads + "' (a non-negative integer is expected)!");
	}
	mNumThreads->getWrappedValue() = lCount;
#endif
	Beagle_StackTraceEndM();
}

/*!
 *  \brief Returns the default value of `ec.omp.threads` for a System.
 *  \param inSystem System whose components may give the number of concurrent Systems.
 *  \return omp_get_max_threads() of the calling thread; when the environment
 *    variable \c OMP_NUM_THREADS is not set (or empty) and
 *    Beagle::ConcurrentSystemsHint::findConcurrentSystems() gives k > 1
 *    Systems that evolve at the same time, max(1, omp_get_max_threads() / k).
 *
 *  Each System of such a program runs in its own std::thread, which opens its
 *  own team of OpenMP threads, so k Systems with omp_get_max_threads() each
 *  would put k threads on every core. A count given in \c OMP_NUM_THREADS is
 *  the user's choice and is kept for each System, as in 4.0.0. A count of 0
 *  (unknown) or 1 leaves the default unchanged. With the share,
 *  omp_get_max_threads() modulo k cores stay idle. registerParams() uses it in
 *  STATIC mode only; DYNAMIC mode has no `ec.omp.threads`.
 */
unsigned int Beagle::OpenMP::getDefaultNumThreads(const Beagle::System& inSystem) const
{
	Beagle_StackTraceBeginM();
	const unsigned int lMaxThreads = omp_get_max_threads();
	const char*        lEnvironment = std::getenv("OMP_NUM_THREADS");
	if((lEnvironment != NULL) && (*lEnvironment != '\0')) return lMaxThreads;
	const unsigned int lConcurrent = Beagle::ConcurrentSystemsHint::findConcurrentSystems(inSystem);
	if(lConcurrent <= 1) return lMaxThreads;
	return std::max(1u, lMaxThreads / lConcurrent);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers `ec.omp.threads` and `ec.omp.serial` (STATIC mode only) and `ec.omp.breed`.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  The default value of `ec.omp.threads` is omp_get_max_threads() at the time of
 *  the call, divided among the concurrent Systems when \c OMP_NUM_THREADS is
 *  not set and a component of \p ioSystem gives their number (see
 *  getDefaultNumThreads() and the class description).
 */
void Beagle::OpenMP::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Beagle::Component::registerParams(ioSystem);
#if defined(BEAGLE_USE_OMP_R)
	const unsigned int            lNumThreads = getDefaultNumThreads(ioSystem);
	Beagle::Register::Description lDescription(
		"Number of threads to use in parallel sections.",
		"UInt",
		uint2str(lNumThreads),
		std::string("Selection, Crossover, Mutation and Evaluation are parallelized with OpenMP; this ") +
			std::string("variable sets the number of threads to use. To reproduce a run, set it to the same ") +
			std::string("value, which may exceed the number of processors of the machine. If not set, the ") +
			std::string("default value is omp_get_max_threads() (OMP_NUM_THREADS if set, else usually the ") +
			std::string("number of logical processors); when OMP_NUM_THREADS is not set and k Systems of the ") +
			std::string("program evolve at the same time (islands, co-evolving populations), each one gets ") +
			std::string("max(1, omp_get_max_threads() / k)."));
	mNumThreads = Beagle::castHandleT<Beagle::UInt>(
		ioSystem.getRegister().insertEntry("ec.omp.threads", new Beagle::UInt(lNumThreads), lDescription));
	{
		Beagle::Register::Description lSerialDescription(
			"Run parallel loops serially.",
			"String",
			"auto",
			std::string("How the parallel loops of the library (evaluation, breeding, selection, crossover, ") +
				std::string("mutation) run the blocks of their threads: 'auto' runs each loop either in parallel or ") +
				std::string("with its blocks one after the other in the calling thread, whichever its previous ") +
				std::string("executions show to be faster; 'never' runs a team whenever the runtime can give all the threads ") +
				std::string("(otherwise the blocks run one after the other, as with 'always'); 'always' always runs them ") +
				std::string("one after the other. The value is read when the System is initialized. The results are the same in all three cases; only the time differs. ") +
				std::string("Code that runs in these loops must take its thread number from Beagle (the context, ") +
				std::string("OpenMP::getThreadNum()), not from omp_get_thread_num(), or the run needs 'never'."));
		mSerial = Beagle::castHandleT<Beagle::String>(
			ioSystem.getRegister().insertEntry("ec.omp.serial", new Beagle::String("auto"), lSerialDescription));
	}
#endif
	{
		Beagle::Register::Description lDescription(
			"Breed offspring in parallel.",
			"Bool",
			"1",
			std::string("If true, the replacement strategies (generational, (mu,lambda), (mu+lambda), oversize, ") +
				std::string("(1,lambda) adapted, NSGA-II, CMA-ES) breed their offspring in parallel when every ") +
				std::string("operator of the breeder tree allows it and the system has no History; if false, they ") +
				std::string("breed them one after the other, as in 4.0.0."));
		mBreedParallel = Beagle::castHandleT<Beagle::Bool>(
			ioSystem.getRegister().insertEntry("ec.omp.breed", new Beagle::Bool(true), lDescription));
	}
	Beagle_StackTraceEndM();
}

/*!
 *  \brief Parses a value of `ec.omp.serial`.
 *  \param inValue Value of the parameter.
 *  \return Beagle::ParallelLoop::eAuto, eNever or eAlways for \c auto, \c never and \c always.
 *  \throw Beagle::ValidationException For any other value.
 */
Beagle::ParallelLoop::Mode Beagle::OpenMP::parseSerialMode(const std::string& inValue)
{
	Beagle_StackTraceBeginM();
	if(inValue == "auto") return Beagle::ParallelLoop::eAuto;
	if(inValue == "never") return Beagle::ParallelLoop::eNever;
	if(inValue == "always") return Beagle::ParallelLoop::eAlways;
	Beagle_ValidateParameterM(false, "ec.omp.serial", std::string("'") + inValue + "' is not 'auto', 'never' or 'always'");
	return Beagle::ParallelLoop::eAuto;
	Beagle_StackTraceEndM();
}

/*!
 *  \brief Writes the \c threads attribute (STATIC mode); writes nothing in DYNAMIC mode.
 *  \param ioStreamer XML streamer written into.
 *  \param inIndent Whether the output is indented (unused).
 */
void Beagle::OpenMP::writeContent([[maybe_unused]] Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/ /*=true*/) const
{
	Beagle_StackTraceBeginM();
#if defined(BEAGLE_USE_OMP_R)
	ioStreamer.insertAttribute("threads", Beagle::uint2str(getMaxNumThreads()));
#endif
	Beagle_StackTraceEndM();
}
