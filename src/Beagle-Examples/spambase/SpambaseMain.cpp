/*
 *  SPAM e-mail database (spambase):
 *  Machine learning using strongly-typed GP with Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle-Examples/spambase/SpambaseMain.cpp
 *  \brief  Main routine of the spambase example.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/STGP.hpp"
#include "SpambaseEvalOp.hpp"
#include "LessThan.hpp"
#include "EqualTo.hpp"
#include "IfThenElse.hpp"
#include "EphemeralPercent.hpp"

#include <cstdlib>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <numeric>
#include <typeinfo>

using namespace std;
using namespace Beagle;


/*!
 *  \brief Sets up and runs the spambase evolution.
 *  \param argc Number of arguments on the command line.
 *  \param argv Arguments on the command line: `-OB<key>=<value>` options, for
 *    example `-OBconf=spambase-generational.conf` (see Beagle::Evolver).
 *  \return 0 when the evolution ends, 1 after a standard or unknown exception. An Open
 *    BEAGLE exception is written to the standard error and aborts the program
 *    (Beagle::Exception::terminate()).
 *  \ingroup Spambase
 *
 *  Builds the typed primitive set (root type Bool), adds
 *  Beagle::STGP::PackageConstrained with it to a new Beagle::System, reads
 *  `spambase.data` from the current directory into the `DataSet` component,
 *  registers the evaluation operator, initializes the evolver from `beagle.conf`
 *  and the command line, and evolves a new vivarium. The data file is read
 *  before the evolver is initialized; on a restart, the data set written in the
 *  milestone replaces it. If `spambase.data` cannot be opened, the
 *  Beagle::RunTimeException thrown is caught here like every Open BEAGLE
 *  exception and ends the program through Beagle::Exception::terminate().
 */
int main(int argc, char* argv[])
{
	try {

		// Build the primitive set; its trees must return a Bool (true for spam)
		GP::PrimitiveSet::Handle lSet = new GP::PrimitiveSet(&typeid(Bool));
		lSet->insert(new GP::And);
		lSet->insert(new GP::Or);
		lSet->insert(new GP::Not);
		lSet->insert(new GP::Add);
		lSet->insert(new GP::Subtract);
		lSet->insert(new GP::Multiply);
		lSet->insert(new GP::Divide);
		lSet->insert(new LessThan);
		lSet->insert(new EqualTo);
		lSet->insert(new IfThenElse);
		lSet->insert(new EphemeralPercent);
		lSet->insert(new GP::TokenT<Bool>("FALSE", Bool(false)));
		lSet->insert(new GP::TokenT<Bool>("TRUE", Bool(true)));
		// Names before 4.0 ("0" and "1" are not valid XML element names), so that
		// milestones written by earlier versions still load.
		lSet->addAlias("0", "FALSE");
		lSet->addAlias("1", "TRUE");
		lSet->insert(new GP::TokenT<Double>("IN0"));
		lSet->insert(new GP::TokenT<Double>("IN1"));
		lSet->insert(new GP::TokenT<Double>("IN2"));
		lSet->insert(new GP::TokenT<Double>("IN3"));
		lSet->insert(new GP::TokenT<Double>("IN4"));
		lSet->insert(new GP::TokenT<Double>("IN5"));
		lSet->insert(new GP::TokenT<Double>("IN6"));
		lSet->insert(new GP::TokenT<Double>("IN7"));
		lSet->insert(new GP::TokenT<Double>("IN8"));
		lSet->insert(new GP::TokenT<Double>("IN9"));
		lSet->insert(new GP::TokenT<Double>("IN10"));
		lSet->insert(new GP::TokenT<Double>("IN11"));
		lSet->insert(new GP::TokenT<Double>("IN12"));
		lSet->insert(new GP::TokenT<Double>("IN13"));
		lSet->insert(new GP::TokenT<Double>("IN14"));
		lSet->insert(new GP::TokenT<Double>("IN15"));
		lSet->insert(new GP::TokenT<Double>("IN16"));
		lSet->insert(new GP::TokenT<Double>("IN17"));
		lSet->insert(new GP::TokenT<Double>("IN18"));
		lSet->insert(new GP::TokenT<Double>("IN19"));
		lSet->insert(new GP::TokenT<Double>("IN20"));
		lSet->insert(new GP::TokenT<Double>("IN21"));
		lSet->insert(new GP::TokenT<Double>("IN22"));
		lSet->insert(new GP::TokenT<Double>("IN23"));
		lSet->insert(new GP::TokenT<Double>("IN24"));
		lSet->insert(new GP::TokenT<Double>("IN25"));
		lSet->insert(new GP::TokenT<Double>("IN26"));
		lSet->insert(new GP::TokenT<Double>("IN27"));
		lSet->insert(new GP::TokenT<Double>("IN28"));
		lSet->insert(new GP::TokenT<Double>("IN29"));
		lSet->insert(new GP::TokenT<Double>("IN30"));
		lSet->insert(new GP::TokenT<Double>("IN31"));
		lSet->insert(new GP::TokenT<Double>("IN32"));
		lSet->insert(new GP::TokenT<Double>("IN33"));
		lSet->insert(new GP::TokenT<Double>("IN34"));
		lSet->insert(new GP::TokenT<Double>("IN35"));
		lSet->insert(new GP::TokenT<Double>("IN36"));
		lSet->insert(new GP::TokenT<Double>("IN37"));
		lSet->insert(new GP::TokenT<Double>("IN38"));
		lSet->insert(new GP::TokenT<Double>("IN39"));
		lSet->insert(new GP::TokenT<Double>("IN40"));
		lSet->insert(new GP::TokenT<Double>("IN41"));
		lSet->insert(new GP::TokenT<Double>("IN42"));
		lSet->insert(new GP::TokenT<Double>("IN43"));
		lSet->insert(new GP::TokenT<Double>("IN44"));
		lSet->insert(new GP::TokenT<Double>("IN45"));
		lSet->insert(new GP::TokenT<Double>("IN46"));
		lSet->insert(new GP::TokenT<Double>("IN47"));
		lSet->insert(new GP::TokenT<Double>("IN48"));
		lSet->insert(new GP::TokenT<Double>("IN49"));
		lSet->insert(new GP::TokenT<Double>("IN50"));
		lSet->insert(new GP::TokenT<Double>("IN51"));
		lSet->insert(new GP::TokenT<Double>("IN52"));
		lSet->insert(new GP::TokenT<Double>("IN53"));
		lSet->insert(new GP::TokenT<Double>("IN54"));
		lSet->insert(new GP::TokenT<Double>("IN55"));
		lSet->insert(new GP::TokenT<Double>("IN56"));

		// Build a system.
		System::Handle lSystem = new System();

		// Add the constrained GP package, which brings the GP package
		lSystem->addPackage(new STGP::PackageConstrained(lSet));

		// Read the data set (one e-mail per line: 57 features, then the class) and
		// add it as the component "DataSet", where SpambaseEvalOp finds it
		DataSetClassification::Handle lDataSet = new DataSetClassification("DataSet");
		std::ifstream                 lIFS("spambase.data");
		if(!lIFS) {
			throw Beagle_RunTimeExceptionM("Could not open spambase data file 'spambase.data'!");
			;
		}
		lDataSet->readCSV(lIFS);
		lIFS.close();
		lSystem->addComponent(lDataSet);

		// Register the evaluation operator under the name the .conf files use
		lSystem->setEvaluationOp("SpambaseEvalOp", new SpambaseEvalOp::Alloc);

		// Initialize the evolver: beagle.conf, then the command line
		Evolver::Handle lEvolver = new Evolver;
		lEvolver->initialize(lSystem, argc, argv);

		// Create the vivarium; evolve() creates its demes (ec.pop.size)
		Vivarium::Handle lVivarium = new Vivarium;

		// Launch evolution
		lEvolver->evolve(lVivarium, lSystem);

	} catch(Exception& inException) {
		inException.terminate();
	} catch(exception& inException) {
		cerr << "Standard exception caught:" << endl;
		cerr << inException.what() << endl
		     << flush;
		return 1;
	} catch(...) {
		cerr << "Unknown exception caught!" << endl
		     << flush;
		return 1;
	}
	return 0;
}
