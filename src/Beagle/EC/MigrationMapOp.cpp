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
 *  \file   Beagle/EC/MigrationMapOp.cpp
 *  \brief  Source code of class MigrationMapOp.
 *  \author Matthew Walker
 *  \author Christian Gagne
 */


#include "Beagle/EC.hpp"

using namespace std;
using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs a map migration operator with random selection of emigrants.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 *
 *  The selection operator is a new Beagle::EC::SelectRandomOp and there is no
 *  replacement operator, so the immigrants replace the emigrants.
 */
MigrationMapOp::MigrationMapOp(std::string inName) :
	Beagle::EC::MigrationOp(inName),
	mSelectionOp(new Beagle::EC::SelectRandomOp),
	mReplacementOp(NULL)
{ }


/*!
 *  \brief Constructs a map migration operator with the given selection operators.
 *  \param inSelectionOp Selection operator that chooses the emigrants.
 *  \param inReplacementOp Selection operator that chooses the individuals
 *    replaced by immigrants; NULL to replace the emigrants themselves.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
MigrationMapOp::MigrationMapOp(SelectionOp::Handle inSelectionOp,
                               SelectionOp::Handle inReplacementOp,
                               std::string         inName) :
	Beagle::EC::MigrationOp(inName),
	mSelectionOp(inSelectionOp),
	mReplacementOp(inReplacementOp)
{ }


/*!
 *  \brief Logs the selection operators and the rows of a migration map.
 *  \param inMigrationMap Migration map to log.
 *  \param ioSystem Evolutionary system; its logger is used.
 *
 *  The names of the operators go to the detailed level, the rows of the map
 *  (deme indices counted from 0) to the trace level.
 */
void MigrationMapOp::logMap(const std::vector<std::vector<unsigned int>>& inMigrationMap,
                            System&                                       ioSystem) const
{
	Beagle_StackTraceBeginM();

	Beagle_LogDetailedM(
		ioSystem.getLogger(),
		string("'") + getName() + "' will use '" + mSelectionOp->getName() + "' for selection");
	if(mReplacementOp != NULL) {
		// Have replacement operator
		Beagle_LogDetailedM(
			ioSystem.getLogger(),
			string("'") + getName() + "' will use '" + mReplacementOp->getName() + "' for replacement");
	} else {
		// Do not have a replacement operator
		Beagle_LogTraceM(
			ioSystem.getLogger(),
			string("'") + getName() + "' does not have a replacement operator installed");
	}

	for(unsigned int i = 0; i < inMigrationMap.size(); ++i) {
		std::ostringstream lOSS;
		lOSS << "Emigration connections for deme " << i << " are: ";
		const unsigned int lNbNeighborsI = inMigrationMap[i].size();
		for(unsigned int j = 0; j < lNbNeighborsI; ++j) {
			lOSS << inMigrationMap[i][j];
			if(j != (lNbNeighborsI - 1)) lOSS << ",";
		}
		Beagle_LogTraceM(
			ioSystem.getLogger(),
			lOSS.str());
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sends the emigrants of a deme along its row of the migration map.
 *  \param ioDeme Deme the emigrants come from; immigrants already waiting in its
 *    buffer may replace some of its individuals.
 *  \param ioContext Evolutionary context; its deme index selects the row of the
 *    map, and its vivarium gives the destination demes.
 *  \throw Beagle::RunTimeException If the row asks for more emigrants than the
 *    deme holds.
 *
 *  Follows the steps given in the class description. In a debug build, the
 *  number of demes of the vivarium is checked against the length of the row.
 */
void MigrationMapOp::migrate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	// Count number of emigrants.
	Beagle_AssertM(mMigrationMap.size() > ioContext.getDemeIndex());
	const std::vector<unsigned int>& lMigrationConn = mMigrationMap[ioContext.getDemeIndex()];
	unsigned int                     lNbEmigrants = 0;
	for(unsigned int i = 0; i < lMigrationConn.size(); ++i) lNbEmigrants += lMigrationConn[i];
	if(lNbEmigrants > ioDeme.size()) {
		std::ostringstream lOSS;
		lOSS << "Number of emigrants for deme " << ioContext.getDemeIndex();
		lOSS << " according to migration map (" << lNbEmigrants;
		lOSS << ") is higher than the number of individuals in actual deme (" << ioDeme.size();
		lOSS << "); could not proceed to migration.";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}

	// Get index of individuals to migrate.
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("Selecting ") + uint2str(lNbEmigrants) + " individuals for migration from " +
			uint2ordinal(ioContext.getDemeIndex() + 1) + " deme using '" + mSelectionOp->getName() + "'");
	std::vector<unsigned int> lEmigrantIndices;
	const unsigned int        lOldSelectionIndex = ioContext.getSelectionIndex();
	ioContext.setSelectionIndex(0);
	mSelectionOp->selectManyIndividuals(lNbEmigrants, ioDeme, ioContext, lEmigrantIndices);
	mSelectionOp->convertToList(lNbEmigrants, lEmigrantIndices);
	Beagle::randomShuffle(lEmigrantIndices.begin(), lEmigrantIndices.end(),
	                      ioContext.getSystem().getRandomizer());
	std::vector<unsigned int> lReplacedIndices;
	if(mReplacementOp == NULL)
		lReplacedIndices = lEmigrantIndices;
	else {
		Beagle_LogTraceM(
			ioContext.getSystem().getLogger(),
			std::string("Selecting ") + uint2str(lNbEmigrants) + " individuals for replacement from " +
				uint2ordinal(ioContext.getDemeIndex() + 1) + " deme using '" + mReplacementOp->getName() + "'");
		ioContext.setSelectionIndex(0);
		mReplacementOp->selectManyIndividuals(lNbEmigrants, ioDeme, ioContext, lReplacedIndices);
		mReplacementOp->convertToList(lNbEmigrants, lReplacedIndices);
		Beagle::randomShuffle(lReplacedIndices.begin(), lReplacedIndices.end(),
		                      ioContext.getSystem().getRandomizer());
	}
	ioContext.setSelectionIndex(lOldSelectionIndex);

	MigrationBuffer::Handle lMigBuffer =
		castHandleT<MigrationBuffer>(ioDeme.getMember("MigrationBuffer"));
	if(lMigBuffer == NULL) {
		const Factory&                 lFactory = ioContext.getSystem().getFactory();
		MigrationBuffer::Alloc::Handle lMigBufferAlloc =
			castHandleT<MigrationBuffer::Alloc>(lFactory.getConceptAllocator("MigrationBuffer"));
		lMigBuffer = castHandleT<MigrationBuffer>(lMigBufferAlloc->allocate());
		ioDeme.addMember(lMigBuffer);
	}

	// Do effective migration.
	lMigBuffer->insertEmigrants(lEmigrantIndices, ioDeme, ioContext);
	lMigBuffer->insertReplaced(lReplacedIndices, ioDeme);
	const unsigned int lNbDeme = ioContext.getVivarium().size();
	Beagle_AssertM(lNbDeme == lMigrationConn.size());
	for(unsigned int i = 0; i < lNbDeme; ++i) {
		if(lMigrationConn[i] > 0) {
			std::ostringstream lOSS;
			lOSS << "Migrating " << lMigrationConn[i] << " individuals from the ";
			lOSS << uint2ordinal(ioContext.getDemeIndex() + 1) << " deme to the ";
			lOSS << uint2ordinal(i + 1) << " deme";
			Beagle_LogTraceM(
				ioContext.getSystem().getLogger(),
				lOSS.str());
			Deme& lDestDeme = *ioContext.getVivarium()[i];
			lMigBuffer->moveMigrants(lMigrationConn[i], lDestDeme, ioContext);
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Logs and validates the migration map.
 *  \param ioSystem Evolutionary system.
 *  \throw Beagle::ValidationException If the map does not fit the demes (see
 *    validateMap()).
 *
 *  Calls Beagle::EC::MigrationOp::init(), logMap() and validateMap(). Subclasses
 *  fill #mMigrationMap first, then call this method.
 */
void MigrationMapOp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Beagle::EC::MigrationOp::init(ioSystem);
	logMap(mMigrationMap, ioSystem);
	validateMap(mMigrationMap, ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the migration parameters and those of the selection operators.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::EC::MigrationOp::registerParams(), then registerParams() of the
 *  selection and of the replacement operators, when they are set.
 */
void MigrationMapOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	MigrationOp::registerParams(ioSystem);
	if(mSelectionOp != NULL)
		mSelectionOp->registerParams(ioSystem);
	if(mReplacementOp != NULL)
		mReplacementOp->registerParams(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator's XML element and its selection operators.
 *  \param inIter XML element of the operator; its tag must be the operator's name.
 *  \param ioSystem Evolutionary system; its factory creates the operators.
 *  \throw Beagle::IOException If the tag is not the operator's name.
 *  \throw Beagle::RunTimeException If `select` or `replace` names an operator
 *    unknown to the factory.
 *
 *  Each attribute present, `select` or `replace`, replaces the corresponding
 *  operator by a new one created by the factory and named with the current
 *  name of its type (Beagle::Factory::resolveTypeName()); an absent attribute
 *  keeps the current operator. The operator named must be a
 *  Beagle::EC::SelectionOp.
 */
void MigrationMapOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	MigrationOp::readWithSystem(inIter, ioSystem);
	if(inIter->isDefined("select")) {
		std::string             lSelectOpName = inIter->getAttribute("select");
		Operator::Alloc::Handle lOpAlloc =
			castHandleT<Operator::Alloc>(ioSystem.getFactory().getAllocator(lSelectOpName));
		if(lOpAlloc == NULL) {
			std::ostringstream lOSS;
			lOSS << "Operator '" << lSelectOpName << "' not found in operator map!";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		mSelectionOp = castHandleT<SelectionOp>(lOpAlloc->allocate());
		mSelectionOp->setName(ioSystem.getFactory().resolveTypeName(lSelectOpName));
	}

	if(inIter->isDefined("replace")) {
		std::string             lReplaceOpName = inIter->getAttribute("replace");
		Operator::Alloc::Handle lOpAlloc =
			castHandleT<Operator::Alloc>(ioSystem.getFactory().getAllocator(lReplaceOpName));
		if(lOpAlloc == NULL) {
			std::ostringstream lOSS;
			lOSS << "Operator '" << lReplaceOpName << "' not found in operator map!";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		mReplacementOp = castHandleT<SelectionOp>(lOpAlloc->allocate());
		mReplacementOp->setName(ioSystem.getFactory().resolveTypeName(lReplaceOpName));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Checks that a migration map fits the demes and keeps their sizes.
 *  \param inMigrationMap Migration map to check.
 *  \param ioSystem Evolutionary system; not used.
 *  \throw Beagle::ValidationException If the map does not have one row per
 *    entry of `ec.pop.size`, if a row does not have one entry per deme, or if a
 *    deme sends a number of individuals different from the number it receives.
 */
void MigrationMapOp::validateMap(const std::vector<std::vector<unsigned int>>& inMigrationMap,
                                 System& /*ioSystem*/) const
{
	Beagle_StackTraceBeginM();

	// Be sure that the size of the migration map fit the population size.
	const unsigned int lNbDeme = mPopSize->size();
	if(lNbDeme != inMigrationMap.size()) {
		std::ostringstream lOSS;
		lOSS << "Size of migration map (" << inMigrationMap.size() << ") does not correspond to ";
		lOSS << "number of demes in population (" << lNbDeme << "); validation of migration map failed.";
		throw Beagle::ValidationException(lOSS.str());
	}

	// Count number of emigrants and immigrants for each deme, be sure that it is correctly balanced.
	std::vector<unsigned int> lIngoing(lNbDeme, 0);
	std::vector<unsigned int> lOutgoing(lNbDeme, 0);
	for(unsigned int i = 0; i < inMigrationMap.size(); ++i) {
		const unsigned int lMigMapISize = inMigrationMap[i].size();
		if(lMigMapISize != inMigrationMap.size()) {
			std::ostringstream lOSS;
			lOSS << "Topology of migration map is not square, for example the number emigration entries ";
			lOSS << "for the " << uint2ordinal(i + 1);
			lOSS << " deme (" << lMigMapISize << ") differ from the total number of demes in ";
			lOSS << "the population (" << inMigrationMap.size() << "); ";
			lOSS << "validation of migration map failed.";
			throw Beagle::ValidationException(lOSS.str());
		}
		for(unsigned int j = 0; j < lMigMapISize; ++j) {
			lOutgoing[i] += inMigrationMap[i][j];
			lIngoing[j] += inMigrationMap[i][j];
		}
	}
	for(unsigned int i = 0; i < lIngoing.size(); ++i) {
		if(lIngoing[i] != lOutgoing[i]) {
			std::ostringstream lOSS;
			lOSS << "Number of emigrants (outgoing) individual for the " << uint2ordinal(i + 1);
			lOSS << " deme (" << lOutgoing[i] << ") mismatch the number of immigrants (ingoing) ";
			lOSS << "individuals in this deme (" << lIngoing[i] << "); ";
			lOSS << "validation of migration map as it requires the number emigrants/immigrants to ";
			lOSS << "be balanced for each deme.";
			throw Beagle::ValidationException(lOSS.str());
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the operator's XML element.
 *  \param ioStreamer XML streamer the element is written into.
 *  \param inIndent Whether the XML output is indented.
 *
 *  Opens the element with the operator's name, writes the attributes with
 *  writeContent() and closes it.
 */
void MigrationMapOp::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag(getName(), inIndent);
	writeContent(ioStreamer, inIndent);
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the attributes `select` and `replace` of the operator's element.
 *  \param ioStreamer XML streamer the attributes are written into.
 *  \param inIndent Not used.
 *
 *  Each attribute is the name of the installed operator, and is left out when
 *  that operator is NULL. The map itself is not written: subclasses rebuild it
 *  from the register at init().
 */
void MigrationMapOp::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	if(mSelectionOp != NULL) {
		ioStreamer.insertAttribute("select", mSelectionOp->getName());
	}
	if(mReplacementOp != NULL) {
		ioStreamer.insertAttribute("replace", mReplacementOp->getName());
	}
	Beagle_StackTraceEndM();
}
