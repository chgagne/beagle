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
 *  \file   Beagle/EC/SelectFirstOp.cpp
 *  \brief  Source code of class SelectFirstOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"

using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs a selection operator of the first individuals.
 *  \param inReproProbaName Register key of the reproduction probability, passed to
 *    Beagle::EC::SelectionOp.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
SelectFirstOp::SelectFirstOp(std::string inReproProbaName, std::string inName) :
	Beagle::EC::SelectionOp(inReproProbaName, inName)
{ }


/*!
 *  \brief Returns the index of the first individual.
 *  \param ioPool Pool of individuals; only its emptiness is tested.
 *  \param ioContext Evolutionary context; not used.
 *  \return Always 0.
 *  \throw Beagle::RunTimeException If the pool is empty.
 */
unsigned int SelectFirstOp::selectOneIndividual(Individual::Bag& ioPool, Context& /*ioContext*/)
{
	Beagle_StackTraceBeginM();
	if(ioPool.empty()) throw Beagle_RunTimeExceptionM("Pool for selection is empty!");
	return 0;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Selects \p inN individuals in pool order, cyclically.
 *  \param inN Number of selections to make.
 *  \param ioPool Pool of individuals; only its size is used.
 *  \param ioContext Evolutionary context; not used.
 *  \param outSelections Selection table written: resized to the pool size, entry
 *    \e j is the number of times individual \e j was selected.
 *  \throw Beagle::RunTimeException If the pool is empty and \p inN is not 0.
 *
 *  See the class description for the counts.
 */
void SelectFirstOp::selectManyIndividuals(unsigned int     inN,
                                          Individual::Bag& ioPool,
                                          Context& /*ioContext*/,
                                          std::vector<unsigned int>& outSelections)
{
	Beagle_StackTraceBeginM();
	if(ioPool.empty()) {
		outSelections.clear();
		if(inN == 0) return;
		throw Beagle_RunTimeExceptionM("Pool for selection is empty!");
	}
	const unsigned int lDivNP = inN / ioPool.size();
	const unsigned int lModNP = inN % ioPool.size();
	outSelections.resize(ioPool.size());
	for(unsigned int i = 0; i < ioPool.size(); ++i) {
		outSelections[i] = (i < lModNP) ? lDivNP + 1 : lDivNP;
	}
	Beagle_StackTraceEndM();
}
