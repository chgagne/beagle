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
 *  \file   Beagle/STGP/ValidateOp.cpp
 *  \brief  Source code of class STGP::ValidateOp.
 *  \author Matthew Walker
 */

#include "Beagle/STGP.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs the validation operator.
 *  \param inName Name of the operator, used as its XML tag.
 */
STGP::ValidateOp::ValidateOp(std::string inName) :
	Operator(inName)
{ }


/*!
 *  \brief Checks that every individual of the deme is valid.
 *  \param ioDeme Deme of Beagle::GP::Individual objects; it is not modified.
 *  \param ioContext Evolutionary context, a Beagle::GP::Context; its individual
 *    handle and index are set to each individual in turn, and restored at the
 *    end when every individual is valid.
 *  \throw Beagle::RunTimeException At the first individual that
 *    Beagle::GP::Individual::validate() refuses.
 *
 *  Logs a message at the detailed level when every individual passed.
 */
void STGP::ValidateOp::operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	GP::Context& lContext = castObjectT<GP::Context&>(ioContext);

	// Store original values.
	GP::Individual::Handle lOldIndi = lContext.getIndividualHandle();
	unsigned int           lOldIndiIndex = lContext.getIndividualIndex();

	// Loop through every individual in the deme.
	for(unsigned int i = 0; i < ioDeme.size(); i++) {
		// Get individual.
		GP::Individual::Handle lIndividual = castHandleT<GP::Individual>(ioDeme[i]);

		// Set current values.
		lContext.setIndividualHandle(lIndividual);
		lContext.setIndividualIndex(i);

		// Check the individual is valid.
		if(!lIndividual->validate(lContext)) {
			throw Beagle_RunTimeExceptionM("Individual failed validation during ValidateOp check.");
		}
	}

	Beagle_LogDetailedM(
		ioContext.getSystem().getLogger(),
		std::string("Every individual passed validation testing."));

	// Restore original values.
	lContext.setIndividualHandle(lOldIndi);
	lContext.setIndividualIndex(lOldIndiIndex);
	Beagle_StackTraceEndM();
}
