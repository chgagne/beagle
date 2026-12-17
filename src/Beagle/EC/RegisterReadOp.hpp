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
 *  \file   Beagle/EC/RegisterReadOp.hpp
 *  \brief  Definition of the class RegisterReadOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::RegisterReadOp, the operator that rereads the register
 *  from a file during a run.
 */

#ifndef Beagle_EC_RegisterReadOp_hpp
#define Beagle_EC_RegisterReadOp_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class RegisterReadOp Beagle/EC/RegisterReadOp.hpp "Beagle/EC/RegisterReadOp.hpp"
 *  \brief Rereads the parameters of the register from a file every few
 *    generations.
 *  \ingroup EC
 *  \ingroup Op
 *  \ingroup Sys
 *
 *  Lets the parameters of a running evolution be changed from outside: edit the
 *  file, and the run picks the new values up at its next reading. Placed in the
 *  main-loop set, it reads the file named by `ec.conf.reread.file` every
 *  `ec.conf.readinterval` generations.
 *
 *  \par Algorithm
 *  operate() does nothing unless all of these hold: the interval is not 0, the
 *  generation is not 0 and is a multiple of the interval, the deme is the first
 *  one of the vivarium (index 0), and the file name is not empty. It then opens
 *  the file (gzip-compressed or plain when zlib is used, plain otherwise), parses
 *  it as XML, and reads every `Register` element found under the `Beagle` root
 *  (path `/Beagle//Register`) with Beagle::Register::readWithSystem(): the
 *  entries of registered keys take the new values in place, so the operators that
 *  hold their handles see them at once; unknown keys are logged. Other elements
 *  of the file, such as the evolver, are ignored. A typical file is a
 *  configuration file written with `-OBdump`.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.conf.readinterval` | UInt | 0 | Interval between readings, in generations; 0 disables the operator. |
 *  | `ec.conf.reread.file` | String | empty | Name of the file to read; empty disables the operator. |
 *  Before Open BEAGLE 4.0 the file key was `ec.conf.file`. It is still accepted in
 *  a configuration file, as a legacy name of `ec.conf.reread.file`
 *  (Beagle::Register::aliasLegacyKey()), but on the command line
 *  `-OBec.conf.file` is the deprecated name of `-OBconf`, so the file must be
 *  given there as `-OBec.conf.reread.file=<name>`.
 *
 *  \par XML
 *  \code{.xml}
 *  <RegisterReadOp/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  The reading happens between operators, in the evolver's thread, at the place
 *  of the operator in the main-loop set; the operators before it in that
 *  generation used the old values. A file that cannot be opened stops the run
 *  with Beagle::RunTimeException. Before 4.0 the operator never found the
 *  `Register` element (relative path).
 *
 *  \sa Beagle::Register, Beagle::System
 */
class RegisterReadOp : public Beagle::Operator
{

public:

	//! RegisterReadOp allocator type
	typedef Beagle::AllocatorT<RegisterReadOp, Beagle::Operator::Alloc> Alloc;
	//! RegisterReadOp handle type.
	typedef Beagle::PointerT<RegisterReadOp, Beagle::Operator::Handle> Handle;
	//! RegisterReadOp bag type.
	typedef Beagle::ContainerT<RegisterReadOp, Beagle::Operator::Bag> Bag;

	explicit RegisterReadOp(std::string inName = "RegisterReadOp");
	//! Destructor.
	virtual ~RegisterReadOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);

private:

	Beagle::UInt::Handle   mReadingInterval;  //!< Interval between readings, in generations (`ec.conf.readinterval`).
	Beagle::String::Handle mFileName;         //!< Name of the file read (`ec.conf.reread.file`).
};

}

}

#endif // Beagle_EC_RegisterReadOp_hpp
