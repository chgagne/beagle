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
 *  \file   Beagle/Core/Register.hpp
 *  \brief  Definition of the class Register.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Register, the parameters of a system.
 */

#ifndef Beagle_Core_Register_hpp
#define Beagle_Core_Register_hpp

#include <map>
#include <vector>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Map.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/String.hpp"
#include "Beagle/Core/Operator.hpp"
#include "Beagle/Core/Component.hpp"


namespace Beagle
{

// Forward declaration
class Context;
class System;


/*!
 *  \class Register Beagle/Core/Register.hpp "Beagle/Core/Register.hpp"
 *  \brief The parameters of a system: named, typed and described values shared by all its objects.
 *  \ingroup Core
 *  \ingroup Sys
 *
 *  Every configurable value of Open BEAGLE, such as the population size
 *  (`ec.pop.size`) or a crossover probability (`ec.cx1p.prob`), is an entry of the
 *  system's register. An entry has a key, a value held in a Beagle::Object (most
 *  often a wrapper such as Beagle::UInt or Beagle::Double, or an array such as
 *  Beagle::UIntArray), and a Register::Description used by `-OBhelp`, `-OBusage`
 *  and the documentation. Each System has one register, the component named
 *  `Register` (Beagle::System::getRegister()).
 *
 *  \par Life cycle of an entry
 *  1. Before the evolver initializes the system, a program may give a key a
 *     different default with setEntryDefaultValue().
 *  2. When the evolver is initialized, every component and operator registers the
 *     keys it uses in its `registerParams()` method, with insertEntry(). The first
 *     call for a key creates the entry; later calls for the same key return the
 *     existing value object, so all the objects that use a key share one value.
 *     Operators keep the handle returned and read the value through it.
 *  3. The configuration is then read: the `<Register>` elements of the
 *     configuration files (`beagle.conf`, `-OBconf=`), then the `-OB` options of
 *     the command line, which change the values in place. A milestone read with
 *     `-OBrestart=` restores them too.
 *  4. During the run, a value can still change (for example with
 *     Beagle::EC::RegisterReadOp); objects that read the value at each use see
 *     the change.
 *
 *  \par Keys of earlier versions
 *  Keys renamed in 4.0 stay readable: aliasLegacyKey() makes an old key stand for
 *  one or several current keys, and markKeyRemoved() records a key that has no
 *  equivalent. resolveKey() applies both when a key is read from a file or the
 *  command line, and logs a deprecation message. Keys given to the C++ methods
 *  are used as written: passing a legacy key to insertEntry() or
 *  setEntryDefaultValue() logs a warning instead (warnLegacyKey()).
 *
 *  \par XML
 *  A register is a `Register` element holding one `Entry` element per key, whose
 *  content is the value in the format of its object (numbers, arrays separated by
 *  commas or slashes, strings):
 *  \code{.xml}
 *  <Register>
 *    <Entry key="ec.pop.size">100</Entry>
 *    <Entry key="ec.repro.prob">0.6</Entry>
 *    <Entry key="bitstr.mutflip.bitpb">0.1</Entry>
 *  </Register>
 *  \endcode
 *  write() writes every entry, sorted by key. When reading, entries whose key is
 *  unknown are skipped (readWithSystem() logs them), and a value that does not
 *  parse as its type stops the read with an exception naming the key.
 *
 *  \par Threading
 *  The register has no lock. It is filled and read before the evolution starts;
 *  during the evolution, operators only read values, from any thread. Changing
 *  a value while other threads read it is not safe.
 *
 *  \sa Beagle::System, Beagle::Evolver, Beagle::WrapperT, Beagle::ArrayT
 */
class Register : public Component
{

public:

	/*!
	 *  \struct Description Beagle/Core/Register.hpp "Beagle/Core/Register.hpp"
	 *  \brief Text that describes a register key to users.
	 *
	 *  Shown by `-OBusage` (the brief) and `-OBhelp` (type, default and full
	 *  description). The type and default are text, given by the registering
	 *  operator; they are not checked against the registered value.
	 */
	struct Description
	{
		std::string mBrief;         //!< One-line description, for `-OBusage`.
		std::string mType;          //!< Name of the value's type, such as "UInt" or "DoubleArray".
		std::string mDefaultValue;  //!< Default value as text.
		std::string mDescription;   //!< Full description, for `-OBhelp` and the manual.

		Description();
		explicit Description(const std::string& inBrief, const std::string& inType, const std::string& inDefaultValue, const std::string& inDescription);
	};

	//! Register allocator type.
	typedef AllocatorT<Register, Component::Alloc> Alloc;

	//! Register handle type.
	typedef PointerT<Register, Component::Handle> Handle;

	//! Register bag type.
	typedef ContainerT<Register, Component::Bag> Bag;

	Register(void);
	Register(const Register& inOriginal);
	Register& operator=(const Register& inRightHand);
	//! Destructor.
	virtual ~Register()
	{ }

	void                     addEntry(const std::string& inTag, Object::Handle inEntry, const Description& inDescription);
	void                     aliasLegacyKey(const std::string& inTag, const std::string& inLegacyTag);
	Object::Handle           deleteEntry(const std::string& inTag);
	const Description&       getDescription(const std::string& inTag) const;
	Object::Handle           insertEntry(const std::string& inTag, Object::Handle inEntry, const Description& inDescription);
	bool                     isRegistered(const std::string& inTag) const;
	void                     markKeyRemoved(const std::string& inLegacyTag, const std::string& inReason);
	Object::Handle           modifyEntry(const std::string& inTag, Object::Handle inNewEntry);
	Description              modifyDescription(const std::string& inTag, const Description& inNewDescription);
	virtual void             read(Beagle::XML::ConstIterator inIter);
	virtual void             readFromFile(const std::string& inFileName, System& ioSystem);
	virtual void             readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	std::vector<std::string> resolveKey(const std::string& inTag, System& ioSystem) const;
	void                     setEntryDefaultValue(const std::string& inTag, Object::Handle inValue, const std::string& inValueStr);
	void                     setEntryDefaultValue(const std::string& inTag, const std::string& inValueStr);
	virtual void             write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the system whose logger receives the register's warnings.
	 *  \return The system set with setSystem(), or NULL if none.
	 */
	inline System* getSystem() const
	{
		return mSystem;
	}

	/*!
	 *  \brief Sets the system whose logger receives the register's warnings.
	 *  \param inSystem System that owns this register, or NULL to detach it.
	 *
	 *  Called by the Beagle::System constructors; the register does not own the system.
	 */
	inline void setSystem(System* inSystem)
	{
		mSystem = inSystem;
	}

	/*!
	 *  \brief Returns the legacy keys and the current keys they stand for.
	 *  \return Map from each legacy key (from before Open BEAGLE 4.0) to its
	 *    current keys, as declared with aliasLegacyKey().
	 */
	inline const std::map<std::string, std::vector<std::string>>& getLegacyKeys() const
	{
		return mLegacyKeys;
	}

	/*!
	 *  \brief Returns the legacy keys that were removed, with the reason.
	 *  \return Map from each removed key to its reason, as declared with markKeyRemoved().
	 */
	inline const std::map<std::string, std::string>& getRemovedKeys() const
	{
		return mRemovedKeys;
	}

	/*!
	 *  \brief Returns the value object of a key.
	 *  \param inTag Key, used as written (a legacy key is not translated).
	 *  \return The registered value object, or a NULL handle if the key is not
	 *    registered. Modifying the object changes the value for every user of the key.
	 */
	inline Object::Handle operator[](const std::string& inTag)
	{
		Beagle_StackTraceBeginM();
		Map::iterator lIterObj = mParameters.find(inTag);
		if(lIterObj == mParameters.end())
			return Object::Handle(NULL);
		else
			return lIterObj->second;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the value object of a key.
	 *  \param inTag Key, used as written (a legacy key is not translated).
	 *  \return The registered value object, or a NULL handle if the key is not registered.
	 */
	inline const Object::Handle operator[](const std::string& inTag) const
	{
		Beagle_StackTraceBeginM();
		Map::const_iterator lIterObj = mParameters.find(inTag);
		if(lIterObj == mParameters.end())
			return Object::Handle(NULL);
		else
			return lIterObj->second;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the value object of a key.
	 *  \param inTag Key, used as written (a legacy key is not translated).
	 *  \return The registered value object, or a NULL handle if the key is not
	 *    registered. Modifying the object changes the value for every user of the key.
	 */
	inline Object::Handle getEntry(const std::string& inTag)
	{
		Beagle_StackTraceBeginM();
		Map::iterator lIterObj = mParameters.find(inTag);
		if(lIterObj == mParameters.end())
			return Object::Handle(NULL);
		else
			return lIterObj->second;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the value object of a key.
	 *  \param inTag Key, used as written (a legacy key is not translated).
	 *  \return The registered value object, or a NULL handle if the key is not registered.
	 */
	inline const Object::Handle getEntry(const std::string& inTag) const
	{
		Beagle_StackTraceBeginM();
		Map::const_iterator lIterObj = mParameters.find(inTag);
		if(lIterObj == mParameters.end())
			return Object::Handle(NULL);
		else
			return lIterObj->second;
		Beagle_StackTraceEndM();
	}

protected:

	typedef std::map<std::string, Description, std::less<std::string>>    DescriptionMap;   //!< Description of each key, by key.
	typedef std::vector<Operator::Handle>                                 OperatorVector;   //!< Type of the unused mOperatorUsed.
	typedef std::map<std::string, std::pair<Object::Handle, std::string>> DefaultValuesMap; //!< Default value object and its text, by key (setEntryDefaultValue()).

	void  addDescription(const std::string& inTag, const Description& inDescription);
	char* eraseArg(int inN, int& ioArgc, char**& ioArgv) const;
	void  showHelp(std::ostream& outStream = std::cerr) const;
	void  showUsage(std::ostream& outStream = std::cerr) const;

	Map                                             mParameters;     //!< Value object of each key.
	DefaultValuesMap                                mDefaultValues;  //!< Defaults set by setEntryDefaultValue(), with their text.
	DescriptionMap                                  mDescriptions;   //!< Description of each key.
	OperatorVector                                  mOperatorUsed;   //!< Never filled by the library; only copied with the register.
	std::map<std::string, std::vector<std::string>> mLegacyKeys; //!< Legacy key to current keys.
	std::map<std::string, std::string>              mRemovedKeys;               //!< Removed key to reason of removal.
	System*                                         mSystem;         //!< System whose logger is used. Non-owning (a handle would make a System/Register ownership cycle), may be NULL; NULL in copies, and assignment keeps the target's.

	void warnLegacyKey(const std::string& inTag, const std::string& inMethod) const;

	friend class System;
	friend class Evolver;
};

}

#endif // Beagle_Core_Register_hpp
