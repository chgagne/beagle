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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/EC/HistoryMarkOp.cpp
 *  \brief  Source code of class HistoryMarkOp.
 *  \author Alexandre Devert
 */

#include "Beagle/EC.hpp"

#include <cstdio>
#include <fstream>

using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs a history mark operator.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
HistoryMarkOp::HistoryMarkOp(std::string inName) :
	Operator(inName)
{ }


/*!
 *  \brief Marks every individual of the deme in the history.
 *  \param ioDeme Deme whose individuals are marked; it is not modified.
 *  \param ioContext Evolutionary context; its System's History component is used.
 *
 *  Calls mark() on the whole deme.
 */
void HistoryMarkOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	// Mark every individual in the deme
	mark(ioDeme, ioContext);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Records a `mark` trace for each individual of a bag.
 *  \param ioIndividuals Individuals to mark; they are not modified.
 *  \param ioContext Evolutionary context; its generation and deme index go into
 *    the traces.
 *
 *  Does nothing if no Beagle::History component is installed. Otherwise calls
 *  Beagle::History::trace() for each individual, with no parent, the operator's
 *  name and the action `mark`.
 */
void HistoryMarkOp::mark(Individual::Bag& ioIndividuals, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	// Get history component
	History::Handle lHistory = castHandleT<History>(ioContext.getSystem().haveComponent("History"));

	// Mark
	if(lHistory != NULL) {
		for(unsigned int i = 0; i < ioIndividuals.size(); ++i) {
			lHistory->trace(ioContext, std::vector<HistoryID>(), ioIndividuals[i], getName(), "mark");
		}
	}

	Beagle_StackTraceEndM();
}
