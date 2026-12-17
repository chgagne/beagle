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
 *  \file   Beagle-Examples/spambase/EphemeralPercent.hpp
 *  \brief  Definition of the class EphemeralPercent.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares EphemeralPercent, the ephemeral constant primitive of the spambase
 *  example.
 */

#ifndef EphemeralPercent_hpp
#define EphemeralPercent_hpp

#include "Beagle/GP.hpp"
#include <string>


/*!
 *  \class EphemeralPercent EphemeralPercent.hpp "EphemeralPercent.hpp"
 *  \brief Ephemeral constant `EPR`: a Double drawn uniformly in \f$[0,100]\f$ when
 *    the primitive is placed in a tree.
 *  \ingroup Spambase
 *
 *  An ephemeral constant is a terminal whose value is drawn once, when a tree
 *  receives it, and then stays fixed in that node. A user-defined ephemeral
 *  derives from Beagle::GP::EphemeralT for its value type and implements
 *  generate(). The instance inserted in the primitive set has no value: it is
 *  the generator. When an initialization or mutation operator selects it,
 *  Beagle::GP::EphemeralT::giveReference() calls generate(), which returns a new
 *  EphemeralPercent holding a fresh value; that instance is the node put in the
 *  tree. Its type for the STGP checks is Double (from Beagle::GP::EphemeralT).
 *
 *  The range \f$[0,100]\f$ is the range of most spambase features, which are
 *  percentages of words or characters in the e-mail.
 *
 *  \par XML
 *  A node is written with its value, which is read back on a restart, for example
 *  \code{.xml}
 *  <EPR value="42.135999999999999"/>
 *  \endcode
 */
class EphemeralPercent : public Beagle::GP::EphemeralT<Beagle::Double>
{

public:

	//! EphemeralPercent allocator type.
	typedef Beagle::AllocatorT<EphemeralPercent, Beagle::GP::EphemeralT<Beagle::Double>::Alloc>
		Alloc;
	//! EphemeralPercent handle type.
	typedef Beagle::PointerT<EphemeralPercent, Beagle::GP::EphemeralT<Beagle::Double>::Handle>
		Handle;
	//! EphemeralPercent bag type.
	typedef Beagle::ContainerT<EphemeralPercent, Beagle::GP::EphemeralT<Beagle::Double>::Bag>
		Bag;

	explicit EphemeralPercent(Beagle::Double::Handle inValue = NULL);
	//! Destructs the primitive.
	virtual ~EphemeralPercent()
	{ }

	virtual Beagle::GP::Primitive::Handle generate(std::string inName, Beagle::GP::Context& ioContext);
};


#endif // EphemeralPercent_hpp
