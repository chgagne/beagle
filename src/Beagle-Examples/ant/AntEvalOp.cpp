/*
 *  Artifical ant (ant)
 *  Copyright (C) 2006-2026 by Christian Gagne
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
 *  \file   ant/AntEvalOp.cpp
 *  \brief  Implementation of class AntEvalOp.
 *  \author Christian Gagne <cgagne@gmail.com>
 */

#include "Beagle/GP.hpp"
#include "AntEvalOp.hpp"
#include "AntSimulator.hpp"

#include <cmath>

using namespace Beagle;
using namespace std;


/*!
 *  \brief Constructs the evaluation operator, named "AntEvalOp".
 *
 *  The simulator and the trail file name are set by init() and registerParams().
 */
AntEvalOp::AntEvalOp() :
	GP::EvaluationOp("AntEvalOp")
{ }


/*!
 *  \brief Registers `ant.trail.filename` and the parameters of the base class.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::GP::EvaluationOp::registerParams(), then registers
 *  `ant.trail.filename` (String, default `santafe.trail`), or takes the existing
 *  entry.
 */
void AntEvalOp::registerParams(System& ioSystem)
{
	GP::EvaluationOp::registerParams(ioSystem);
	std::ostringstream lOSS;
	lOSS << "Name of the file to read the trail configuration from, in order to evaluate performance ";
	lOSS << "of artificial ants.";
	Register::Description lDescription(
		"Ant trail filename",
		"String",
		"santafe.trail",
		lOSS.str());
	mTrailFileName = castHandleT<String>(
		ioSystem.getRegister().insertEntry("ant.trail.filename", new String("santafe.trail"), lDescription));
}


/*!
 *  \brief Evaluates an individual: food pieces eaten within the action budget.
 *  \param inIndividual Individual to evaluate; its first tree is run.
 *  \param ioContext Evolutionary context; its individual must be \p inIndividual
 *    (checked by Beagle::GP::Individual::run()).
 *  \return New Beagle::EC::FitnessSimple holding the number of pieces eaten.
 *
 *  Resets the calling thread's simulator and runs the tree until the budget is
 *  spent (see the class description). The simulator keeps the final state of
 *  the trail, which the main routine logs for the hall-of-fame individuals.
 */
Fitness::Handle AntEvalOp::evaluate(GP::Individual& inIndividual, GP::Context& ioContext)
{
	AntSimulator& lSimulator = *mSimulator.local();
	lSimulator.reset();
	while(lSimulator.getMovesDone() < lSimulator.getMaxMoves()) {
		inIndividual.run(lSimulator, ioContext);
	}
	return new EC::FitnessSimple(float(lSimulator.getPiecesEaten()));
}


/*!
 *  \brief Gives each thread its own copy of the ant simulator.
 *  \param inCount Number of threads of the coming parallel evaluations.
 *
 *  Resizes the per-thread slots to \p inCount. Slot 0 holds the System's
 *  AntSimulator component; each slot added by this call gets a new copy of it
 *  (trail included), so that no two threads share a simulator. Slots that
 *  already existed are kept. Called by Beagle::GP::EvaluationOp::operate()
 *  outside parallel regions, and by init() and setSimulator().
 */
void AntEvalOp::setNumberOfThreads(unsigned int inCount)
{
	const unsigned int lOldCount = mSimulator.size();
	mSimulator.resize(inCount);
	for(unsigned int i = lOldCount; i < inCount; ++i) {
		if(mSimulator[0] != NULL) mSimulator[i] = new AntSimulator(*mSimulator[0]);
	}
}


/*!
 *  \brief Takes the System's simulator and loads the trail into it if needed.
 *  \param ioSystem System holding the "AntSimulator" component.
 *  \throw Beagle::RunTimeException If the System has no "AntSimulator"
 *    component, if that component is not an AntSimulator, or if the trail file
 *    cannot be opened or holds no element.
 *
 *  Calls Beagle::GP::EvaluationOp::init(), makes the System component slot 0,
 *  and, if that simulator holds no trail yet, reads the first element of the
 *  file named by `ant.trail.filename` into it with AntSimulator::read(). A
 *  malformed file throws (std::runtime_error from the XML parser,
 *  Beagle::IOException from read()); a missing or empty file throws a
 *  Beagle::RunTimeException (since 4.0; it ended the program with a
 *  segmentation fault). A simulator that already holds a
 *  trail, read from a configuration file or a milestone, is kept as is. The
 *  number of per-thread slots is then restored, with fresh copies of slot 0.
 */
void AntEvalOp::init(System& ioSystem)
{
	GP::EvaluationOp::init(ioSystem);
	const unsigned int lCount = mSimulator.size();
	mSimulator.resize(1);
	// getComponent() throws if the System has no "AntSimulator" component.
	Component::Handle lComponent = ioSystem.getComponent("AntSimulator");
	mSimulator[0] = dynamic_cast<AntSimulator*>(lComponent.getPointer());
	if(mSimulator[0] == NULL) {
		throw Beagle_RunTimeExceptionM("The component 'AntSimulator' of the system is not an AntSimulator!");
	}
	if(mSimulator[0]->getNumberRows() != 0) {
		setNumberOfThreads(lCount);
		return;
	}
	std::ifstream lIFS(mTrailFileName->getWrappedValue().c_str());
	if(!lIFS) {
		throw Beagle_RunTimeExceptionM(std::string("Could not open the ant trail file '") +
		                               mTrailFileName->getWrappedValue() + "' (parameter 'ant.trail.filename')!");
	}
	Beagle::XML::Document      lDocument(lIFS, mTrailFileName->getWrappedValue());
	Beagle::XML::ConstIterator lTrail = lDocument.getFirstDataTag();
	if(!lTrail) {
		throw Beagle_RunTimeExceptionM(std::string("The ant trail file '") + mTrailFileName->getWrappedValue() +
		                               "' holds no <AntSimulator> element!");
	}
	mSimulator[0]->read(lTrail);
	lIFS.close();
	setNumberOfThreads(lCount);
}
