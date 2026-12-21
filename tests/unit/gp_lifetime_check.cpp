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

// Breaks the lifetime rule of GP trees on purpose (4.1.0): a tree must not
// outlive the System that owns its primitives. In Debug builds the System keeps
// the primitives it releases and marks them, and the tree's next use stops the
// program with a message:
//   use      the tree is executed after its System was destroyed;
//   destroy  the tree is only destroyed after its System;
//   keepset  the program keeps the primitive set (so the primitives stay
//            alive) and uses the tree after its System;
//   unrefer  an uncounted reference is released through an ordinary pointer
//            (Object::unrefer() throws Beagle::InternalException; the program
//            prints it and exits with status 1).
// Release builds do not check (the first two read freed memory). Run by the
// gp_lifetime_* tests (Debug builds only).

#include "Beagle/Core.hpp"
#include "Beagle/GP.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

namespace
{

Beagle::System::Handle makeSystem(Beagle::GP::PrimitiveSet::Handle inSet)
{
	Beagle::GP::PrimitiveSuperSet::Handle lSuperSet = new Beagle::GP::PrimitiveSuperSet;
	lSuperSet->insert(inSet);
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::GP::PackageBase(lSuperSet));
	lSystem->replaceComponentsByConcepts();
	lSystem->registerComponentParams();
	Beagle::castObjectT<Beagle::UInt&>(*lSystem->getRegister()["lg.console.level"]).getWrappedValue() = 0;
	Beagle::castObjectT<Beagle::String&>(*lSystem->getRegister()["lg.file.name"]).getWrappedValue() = "";
	lSystem->initComponents();
	return lSystem;
}

} // namespace

int main(int argc, char** argv)
{
	const std::string                lMode = (argc > 1) ? argv[1] : "use";
	Beagle::GP::Tree::Handle         lTree = new Beagle::GP::Tree;
	Beagle::GP::PrimitiveSet::Handle lKeptSet;
	{
		Beagle::GP::PrimitiveSet::Handle lSet = new Beagle::GP::PrimitiveSet;
		lSet->insert(new Beagle::GP::And);
		lSet->insert(new Beagle::GP::TokenT<Beagle::Bool>("A", Beagle::Bool(true)));
		Beagle::System::Handle lSystem = makeSystem(lSet);
		lTree->push_back(Beagle::GP::Node(lSet->getPrimitiveByName("AND"), 3));
		lTree->push_back(Beagle::GP::Node(lSet->getPrimitiveByName("A"), 1));
		lTree->push_back(Beagle::GP::Node(lSet->getPrimitiveByName("A"), 1));
		if(lMode == "keepset") lKeptSet = lSet;
		if(lMode == "unrefer") {
			// The node holds A without counting it; releasing that reference through
			// an ordinary pointer is the imbalance the Debug check reports.
			try {
				(*lTree)[1].mPrimitive.getPointer()->unrefer();
			} catch(Beagle::Exception& inException) {
				// The count is now corrupt: stop at once, as the message says.
				std::cerr << inException.getMessage() << std::endl;
				std::exit(1);
			}
		}
	}
	if((lMode == "use") || (lMode == "keepset")) std::cout << (*lTree)[1].mPrimitive->getName() << std::endl;
	lTree = NULL;
	return 0;
}
