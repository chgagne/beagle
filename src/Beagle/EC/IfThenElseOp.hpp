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
 *  \file   Beagle/EC/IfThenElseOp.hpp
 *  \brief  Definition of the class IfThenElseOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::IfThenElseOp, which runs one of two operator sets
 *  depending on the value of a register parameter.
 */

#ifndef Beagle_EC_IfThenElseOp_hpp
#define Beagle_EC_IfThenElseOp_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class IfThenElseOp Beagle/EC/IfThenElseOp.hpp "Beagle/EC/IfThenElseOp.hpp"
 *  \brief Runs one of two operator sets, chosen by the value of a register parameter.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  IfThenElseOp holds two operator sets, the positive and the negative one, and
 *  a condition: a register key and a value. Each call to operate() compares the
 *  current value of the parameter with the condition value and applies, in
 *  order, the operators of the positive set if they are equal, of the negative
 *  set otherwise. It lets a configuration file choose between two sequences of
 *  operators from a parameter, for example from the command line.
 *
 *  \par Algorithm
 *  The comparison is made on values of the parameter's type: the condition
 *  value is read into a new object of the type named in the parameter's
 *  register description, and both that object and the register entry are
 *  serialized (Beagle::Object::serialize(), the text written in a
 *  configuration file) and compared as strings. A Double condition `0.1` thus
 *  matches a Double parameter set to 0.1, although both print as
 *  `0.10000000000000001`. If the parameter has no description, or its type is
 *  not in the factory, the condition value is compared as written. A condition
 *  value that the type cannot read throws a Beagle::RunTimeException. The key
 *  must be registered when operate() runs, otherwise a
 *  Beagle::RunTimeException is thrown; the test is made at each call, so a
 *  parameter changed during the run switches the branch from the next call.
 *
 *  \par Register parameters
 *  The operator registers no parameter of its own. registerParams() and init()
 *  forward to the operators of both sets, once for each operator (operators
 *  whose registered or initialized flag is already set are skipped).
 *
 *  \par XML
 *  The attribute `parameter` (the register key, required) and `value` (the
 *  condition value, empty if absent) give the condition; the child elements
 *  `PositiveOpSet` and `NegativeOpSet` hold the operators, each read by its own
 *  readWithSystem(). Either set may be left out or empty. In this example,
 *  `app.use.eval2` stands for a Bool that the program registers:
 *  \code{.xml}
 *  <IfThenElseOp parameter="app.use.eval2" value="1">
 *    <PositiveOpSet>
 *      <MyEvalOp2/>
 *    </PositiveOpSet>
 *    <NegativeOpSet>
 *      <MyEvalOp/>
 *    </NegativeOpSet>
 *  </IfThenElseOp>
 *  \endcode
 *  The operators are created by the factory under the name written in the file,
 *  then renamed to the current name of their type
 *  (Beagle::Factory::resolveTypeName()), so that a file using an old name is
 *  written back with the current one.
 *
 *  \par Threading and life cycle
 *  The operators of the sets are called from the operate() of this operator,
 *  in the thread and with the context it receives; the class adds no
 *  synchronisation of its own.
 */
class IfThenElseOp : public Beagle::Operator
{

public:

	//! IfThenElseOp allocator type.
	typedef Beagle::AllocatorT<IfThenElseOp, Beagle::Operator::Alloc>
		Alloc;
	//! IfThenElseOp handle type.
	typedef Beagle::PointerT<IfThenElseOp, Beagle::Operator::Handle>
		Handle;
	//! IfThenElseOp bag type.
	typedef Beagle::ContainerT<IfThenElseOp, Beagle::Operator::Bag>
		Bag;

	explicit IfThenElseOp(std::string inConditionTag = "",
	                      std::string inConditionValue = "",
	                      std::string inName = "IfThenElseOp");
	//! Destructor.
	virtual ~IfThenElseOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);
	virtual void init(Beagle::System& ioSystem);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the register key tested by the condition.
	 *  \return Register key of the tested parameter.
	 */
	inline std::string getConditionTag() const
	{
		Beagle_StackTraceBeginM();
		return mConditionTag;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the value for which the positive set is applied.
	 *  \return Condition value, compared with the parameter as a value of its type.
	 */
	inline std::string getConditionValue() const
	{
		Beagle_StackTraceBeginM();
		return mConditionValue;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the positive operator set.
	 *  \return Positive operator set constant reference.
	 */
	inline const Beagle::Operator::Bag& getPositiveSet() const
	{
		Beagle_StackTraceBeginM();
		return mPositiveOpSet;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the positive operator set, for modification.
	 *  \return Positive operator set reference.
	 */
	inline Beagle::Operator::Bag& getPositiveSet()
	{
		Beagle_StackTraceBeginM();
		return mPositiveOpSet;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the negative operator set.
	 *  \return Negative operator set constant reference.
	 */
	inline const Beagle::Operator::Bag& getNegativeSet() const
	{
		Beagle_StackTraceBeginM();
		return mNegativeOpSet;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the negative operator set, for modification.
	 *  \return Negative operator set reference.
	 */
	inline Beagle::Operator::Bag& getNegativeSet()
	{
		Beagle_StackTraceBeginM();
		return mNegativeOpSet;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Appends an operator to the positive set.
	 *  \param inOperator Operator to append.
	 *  \warning Insert the operators before registerParams() and init() run: an
	 *    operator added later is neither registered nor initialized by this
	 *    operator.
	 */
	inline void insertPositiveOp(Beagle::Operator::Handle inOperator)
	{
		Beagle_StackTraceBeginM();
		mPositiveOpSet.push_back(inOperator);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Appends an operator to the negative set.
	 *  \param inOperator Operator to append.
	 *  \warning Insert the operators before registerParams() and init() run: an
	 *    operator added later is neither registered nor initialized by this
	 *    operator.
	 */
	void insertNegativeOp(Beagle::Operator::Handle inOperator)
	{
		Beagle_StackTraceBeginM();
		mNegativeOpSet.push_back(inOperator);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the register key tested by the condition.
	 *  \param inTag Register key of the parameter to test.
	 */
	inline void setConditionTag(std::string inTag)
	{
		Beagle_StackTraceBeginM();
		mConditionTag = inTag;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the value for which the positive set is applied.
	 *  \param inValue Condition value, compared with the parameter as a value of its type.
	 */
	inline void setConditionValue(std::string inValue)
	{
		Beagle_StackTraceBeginM();
		mConditionValue = inValue;
		Beagle_StackTraceEndM();
	}

private:

	std::string normalizeConditionValue(Beagle::System& ioSystem) const;

	Beagle::Operator::Bag mPositiveOpSet;   //!< Operator set to execute when the condition is true.
	Beagle::Operator::Bag mNegativeOpSet;   //!< Operator set to execute when the condition is false.
	std::string           mConditionTag;    //!< Register key of the tested parameter.
	std::string           mConditionValue;  //!< Value for which the positive set is applied.
};

}

}

#endif // Beagle_EC_IfThenElseOp_hpp
