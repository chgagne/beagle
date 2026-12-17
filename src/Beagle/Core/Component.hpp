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
 *  \file   Beagle/Core/Component.hpp
 *  \brief  Definition of class Component.
 *  \author Matthew Walker
 *  \author Christian Gagne
 *
 *  Declares Beagle::Component, the base class of the parts of a Beagle::System.
 */

#ifndef Beagle_Core_Component_hpp
#define Beagle_Core_Component_hpp

#include "Beagle/Core/XML.hpp"

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/NamedObject.hpp"

namespace Beagle
{

// Forward declaration
class System;


/*!
 *  \class Component Beagle/Core/Component.hpp "Beagle/Core/Component.hpp"
 *  \brief Base class of the named parts of a system, such as the register, the logger
 *    or a data set.
 *  \ingroup Core
 *  \ingroup Sys
 *
 *  A Beagle::System is a map from names to components (Beagle::ComponentMap). The
 *  Core library adds the Beagle::Register, the Beagle::Factory, the
 *  Beagle::Logger and the Beagle::Randomizer (and Beagle::OpenMP in an OpenMP
 *  build); packages and programs add others (the primitive super set of GP, a
 *  Beagle::DataSetClassification, a Beagle::History...) with
 *  System::addComponent(). Operators find them by name with
 *  System::getComponent() or System::haveComponent(). The name given to the
 *  constructor is the key in the system and the XML tag of the component, so two
 *  components of a system cannot share a name.
 *
 *  \par Life cycle
 *  The system drives three steps:
 *  1. registerParams(): registers the component's parameters in the register.
 *     System::registerComponentParams() calls it for every component whose
 *     registered flag is not set, then sets the flag, so that it can be called again
 *     (it is, after `-OBsystem=` reads a file) without registering a component
 *     twice.
 *  2. readWithSystem(): reads the component's element, a child of `<System>` in a
 *     configuration file or a milestone. System::read() calls it for each child
 *     element, found by name; an element with no matching component is an error.
 *  3. init(): initializes the component once the configuration is read, so that it
 *     sees the final parameter values. System::initComponents() calls it for the
 *     logger first, then the OpenMP component (in an OpenMP build) and the
 *     randomizer, whatever their flags, and then every other component whose
 *     initialized flag is not set; it sets the flag of each component it
 *     initializes.
 *
 *  \par XML
 *  A component is written as an element named after it, whose attributes and
 *  content are written by writeContent(); System::write() writes the components
 *  sorted by name inside `<System>`, in milestones and configuration dumps:
 *  \code{.xml}
 *  <System>
 *    ...
 *    <Randomizer>...</Randomizer>
 *    <Register>...</Register>
 *  </System>
 *  \endcode
 *  The base class reads and writes no content: a subclass with state overrides
 *  readWithSystem() and writeContent().
 *
 *  \sa Beagle::System, Beagle::ComponentMap
 */
class Component : public NamedObject
{

public:

	//! Component allocator type.
	typedef AllocatorT<Component, NamedObject::Alloc> Alloc;

	//! Component handle type.
	typedef PointerT<Component, NamedObject::Handle> Handle;

	//! Component bag type.
	typedef ContainerT<Component, NamedObject::Bag> Bag;

	explicit Component(std::string inName = "Unnamed component");
	//! Destroys the component.
	virtual ~Component()
	{ }

	virtual void init(System& ioSystem);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void registerParams(System& ioSystem);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief  Returns whether the system has registered the parameters of this component.
	 *  \return The registered flag, set by System::registerComponentParams().
	 */
	bool hasRegisteredParams(void) const
	{
		return mRegistered;
	}

	/*!
	 *  \brief  Returns whether the system has initialized this component.
	 *  \return The initialized flag, set by System::initComponents().
	 */
	bool isInitialized(void) const
	{
		return mInitialized;
	}

	/*!
	 *  \brief Sets the registered flag.
	 *  \param inValue New value; true makes the system skip registerParams().
	 */
	void setRegisteredFlag(bool inValue = true)
	{
		mRegistered = inValue;
	}

	/*!
	 *  \brief Sets the initialized flag.
	 *  \param inValue New value; true makes the system skip init().
	 */
	void setInitializedFlag(bool inValue = true)
	{
		mInitialized = inValue;
	}

protected:

	bool mRegistered; //!< Whether registerParams() has been called by the system.
	bool mInitialized; //!< Whether init() has been called by the system.
};

}

#endif // Beagle_Core_Component_hpp
