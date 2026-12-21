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
 *  \file   Beagle/EC/MutationOp.cpp
 *  \brief  Source code of class MutationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include <algorithm>

#include "Beagle/EC.hpp"

#include <exception>

#ifdef BEAGLE_HAVE_OPENMP
#include <omp.h>
#endif //BEAGLE_HAVE_OPENMP

using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs a mutation operator.
 *  \param inMutationPbName Register key of the mutation probability; it can also
 *    be set by the XML attribute `mutationpb`.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
MutationOp::MutationOp(std::string inMutationPbName, std::string inName) :
	BreederOp(inName),
	mMutationPbName(inMutationPbName)
{ }


/*!
 *  \brief Gets one individual from the child breeder and mutates it.
 *  \param inBreedingPool Breeding pool, passed to the child breeder.
 *  \param inChild Child node in the breeder tree; it must hold a breeder operator.
 *  \param ioContext Evolutionary context, passed to the child breeder and to
 *    mutate().
 *  \return The individual returned by the child breeder, mutated; NULL if the
 *    child breeder returned NULL.
 *
 *  The child breeder (usually a selection operator) returns a copy, so the pool
 *  itself is not changed. mutate() is always called: the mutation probability only
 *  weighs the choice of this breeder (see the class description). If the individual
 *  was changed, its fitness is invalidated and, with a History component, the
 *  mutation is traced.
 */
Individual::Handle MutationOp::breed(Individual::Bag&           inBreedingPool,
                                     const BreederNode::Handle& inChild,
                                     Context&                   ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_NonNullPointerAssertM(inChild);
	Beagle_NonNullPointerAssertM(inChild->getBreederOp());
	Individual::Handle lIndiv =
		inChild->getBreederOp()->breed(inBreedingPool, inChild->getFirstChild(), ioContext);

	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Mutating the ") + uint2ordinal(ioContext.getIndividualIndex() + 1) + " individual");

	if(lIndiv != NULL) {
		bool lMutated = mutate(*lIndiv, ioContext);
		if(lMutated) {
			if(lIndiv->getFitness() != NULL) lIndiv->getFitness()->setInvalid();
			History* lHistory = getBreedHistory(ioContext.getSystem());
			if(lHistory != NULL) {
				std::vector<HistoryID> lParent;
				HistoryID::Handle      lHID = castHandleT<HistoryID>(lIndiv->getMember("HistoryID"));
				if(lHID != NULL) lParent.push_back(*lHID);
				lHistory->incrementHistoryVar(*lIndiv);
				lHistory->trace(ioContext, lParent, lIndiv, getName(), "mutation");
			}
		}
	}

	return lIndiv;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the mutation probability, the weight of this breeder.
 *  \param inChild Child node in the breeder tree; ignored.
 *  \return Current value of the mutation probability.
 */
double MutationOp::getBreedingProba(const BreederNode::Handle&)
{
	Beagle_StackTraceBeginM();

	return mMutationProba->getWrappedValue();

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the mutation probability.
 *  \param ioSystem System whose register receives the parameter.
 *
 *  Calls Beagle::BreederOp::registerParams(), then registers the key named by the
 *  constructor or by `mutationpb` (Double, default 0.1), or takes the existing
 *  entry if another operator registered it first.
 */
void MutationOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	BreederOp::registerParams(ioSystem);
	{
		Register::Description lDescription(
			"Individual mutation probability",
			"Double",
			"0.1",
			"Mutation probability for a single individual.");
		mMutationProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mMutationPbName, new Double(0.1), lDescription));
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Mutates each individual of the deme with the mutation probability.
 *  \param ioDeme Deme whose individuals are mutated in place.
 *  \param ioContext Context of the evolution; its individual index and handle are
 *    restored on return.
 *
 *  For each individual, draws a uniform number in [0, 1) and calls mutate() if it
 *  is not greater than the mutation probability. A mutated individual gets an
 *  invalid fitness and, with a History component, a trace. Under OpenMP the loop
 *  is split between threads; see the class description.
 */
void MutationOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Individual::Handle lOldIndividualHandle = ioContext.getIndividualHandle();
	unsigned int       lOldIndividualIndex = ioContext.getIndividualIndex();
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("Mutating individuals of the ") +
			uint2ordinal(ioContext.getDemeIndex() + 1) + " deme");
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Mutating individuals with probability ") +
			dbl2str(mMutationProba->getWrappedValue()));

	History::Handle lHistory = castHandleT<History>(ioContext.getSystem().haveComponent("History"));

	const int lSize = ioDeme.size();

#if defined(BEAGLE_USE_OMP_NR) || defined(BEAGLE_USE_OMP_R)
	OpenMP::Handle         lOpenMP = castHandleT<OpenMP>(ioContext.getSystem().getComponent("OpenMP"));
	const Factory&         lFactory = ioContext.getSystem().getFactory();
	const std::string&     lContextName = lFactory.getConceptTypeName("Context");
	Context::Alloc::Handle lContextAlloc = castHandleT<Context::Alloc>(lFactory.getAllocator(lContextName));
	Context::Bag           lContexts(lOpenMP->getMaxNumThreads());
	for(unsigned int i = 0; i < lOpenMP->getMaxNumThreads(); ++i) {
		lContexts[i] = castHandleT<Context>(lContextAlloc->clone(ioContext));
		lContexts[i]->setThreadIndex(i);
	}
	// An exception must not leave an OpenMP parallel region: each individual catches
	// it, the loop runs to its end, and the exception of the lowest individual index
	// is rethrown after the loop (as in Beagle::EvaluationOp), so that the error
	// reported does not depend on the thread schedule.
	std::exception_ptr lException;
	int                lExceptionIndex = lSize;
	// Mutates individual i, maybe, with the context and randomizer of thread t.
	const auto lMutate = [&](int i, unsigned int t) {
		try {
			if(ioContext.getSystem().getRandomizer().rollUniform() <= mMutationProba->getWrappedValue()) {
				Context& lContext = *lContexts[t];
				lContext.setIndividualIndex(i);
				lContext.setIndividualHandle(ioDeme[i]);
				Beagle_LogVerboseM(
					ioContext.getSystem().getLogger(),
					std::string("Mutating the ") + uint2ordinal(i + 1) + " individual");
				if(mutate(*ioDeme[i], lContext)) {
					if(ioDeme[i]->getFitness() != NULL) {
						ioDeme[i]->getFitness()->setInvalid();
					}
					if(lHistory != NULL) {
#pragma omp critical(Beagle_History)
						{
							std::vector<HistoryID> lParent;
							HistoryID::Handle      lHID = castHandleT<HistoryID>(ioDeme[i]->getMember("HistoryID"));
							if(lHID != NULL) lParent.push_back(*lHID);
							lHistory->incrementHistoryVar(*ioDeme[i]);
							lHistory->trace(lContext, lParent, ioDeme[i], getName(), "mutation");
						}
					}
				}
			}
		} catch(...) {
#pragma omp critical(Beagle_MutationOp_Exception)
			{
				if(i < lExceptionIndex) {
					lException = std::current_exception();
					lExceptionIndex = i;
				}
			}
		}
	};
	// A quasi-random operator draws from one sequence shared by the threads; it
	// runs the loop in the calling thread (a team of one), so that the points go
	// to the individuals in index order and the run is reproducible.
	const bool lParallel = !isOperateSerial();
#if defined(BEAGLE_USE_OMP_R)
	// One contiguous block per thread, run by a team of threads or block after
	// block in this thread (Beagle::ParallelLoop), with the team of the 4.0.0
	// `parallel for` (omp_get_max_threads(), which ec.omp.threads sets), at most
	// one thread per prepared context (and randomizer), even if the program raised
	// omp_set_num_threads() above ec.omp.threads after init() (4.1.0).
	lOpenMP->runStatic(mMutationLoop, lSize,
	                   lParallel ? std::min(ParallelLoop::getImplicitTeamSize(), lOpenMP->getMaxNumThreads()) : 1u, lMutate);
#else
	// At most one thread per prepared context (see Beagle::OpenMP::getMaxNumThreads()).
	const int lNumThreads = int(lContexts.size());
#pragma omp parallel for schedule(dynamic) if(lParallel) num_threads(lNumThreads)
	for(int i = 0; i < lSize; ++i) lMutate(i, ThreadIndex::current());
#endif
	if(lException) {
		ioContext.setIndividualIndex(lOldIndividualIndex);
		ioContext.setIndividualHandle(lOldIndividualHandle);
		std::rethrow_exception(lException);
	}
#else
	for(int i = 0; i < lSize; ++i) {
		if(ioContext.getSystem().getRandomizer().rollUniform() <= mMutationProba->getWrappedValue()) {
			ioContext.setIndividualIndex(i);
			ioContext.setIndividualHandle(ioDeme[i]);
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				std::string("Mutating the ") + uint2ordinal(i + 1) + " individual");
			if(mutate(*ioDeme[i], ioContext)) {
				if(ioDeme[i]->getFitness() != NULL) {
					ioDeme[i]->getFitness()->setInvalid();
				}
				if(lHistory != NULL) {
					std::vector<HistoryID> lParent;
					HistoryID::Handle      lHID = castHandleT<HistoryID>(ioDeme[i]->getMember("HistoryID"));
					if(lHID != NULL) lParent.push_back(*lHID);
					lHistory->incrementHistoryVar(*ioDeme[i]);
					lHistory->trace(ioContext, lParent, ioDeme[i], getName(), "mutation");
				}
			}
		}
	}
#endif

	ioContext.setIndividualIndex(lOldIndividualIndex);
	ioContext.setIndividualHandle(lOldIndividualHandle);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator's element.
 *  \param inIter Iterator on the operator's XML element.
 *  \param ioSystem Evolutionary system; not used.
 *  \throw Beagle::IOException If the element is not a tag named after the operator.
 *
 *  If the element has a non-empty attribute `mutationpb`, its value becomes the
 *  register key of the mutation probability. The child breeder is read by the
 *  breeder tree (Beagle::BreederNode), not here.
 */
void MutationOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();

	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	std::string mMutationPbReadName = inIter->getAttribute("mutationpb");
	if(mMutationPbReadName.empty() == false) mMutationPbName = mMutationPbReadName;

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the attribute `mutationpb`, the register key of the mutation
 *    probability.
 *  \param ioStreamer XML streamer, positioned inside the operator's tag.
 *  \param inIndent Whether the output is indented; not used.
 */
void MutationOp::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();

	ioStreamer.insertAttribute("mutationpb", mMutationPbName);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tells whether breed() can be called from several threads at once.
 *  \return True unless isOperateSerial() is true: breed() writes only its context
 *    and the individual it mutates, and mutate() is already called concurrently by
 *    operate(). An operator that must run serially in operate() (the quasi-random
 *    mutations) runs serially in a breeder tree too. See
 *    Beagle::BreederOp::isBreedParallelSafe().
 */
bool MutationOp::isBreedParallelSafe() const
{
	return !isOperateSerial();
}
