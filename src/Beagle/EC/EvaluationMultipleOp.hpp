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
 *  \file   Beagle/EC/EvaluationMultipleOp.hpp
 *  \brief  Definition of the class EvaluationMultipleOp.
 *  \author Matthew Walker
 *
 *  Declares Beagle::EC::EvaluationMultipleOp, the abstract base of evaluation
 *  operators that evaluate individuals together, by competition or cooperation.
 */

#ifndef Beagle_EC_EvaluationMultipleOp_hpp
#define Beagle_EC_EvaluationMultipleOp_hpp

#include <string>
#include <iostream>

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class EvaluationMultipleOp Beagle/EC/EvaluationMultipleOp.hpp "Beagle/EC/EvaluationMultipleOp.hpp"
 *  \brief Abstract evaluation operator whose fitnesses come from cases involving several individuals.
 *  \ingroup EC
 *  \ingroup Op
 *  \ingroup FitStats
 *
 *  Some problems have no fitness for an individual alone: players are rated by
 *  games against each other, cooperating agents by what they achieve together.
 *  EvaluationMultipleOp evaluates individuals in **groups** of
 *  getIndisPerGroup() individuals. Inside a group, every subset of
 *  getIndisPerCase() individuals forms a **case**, which the subclass evaluates
 *  with evaluateCase(), returning one fitness per individual of the case. Each
 *  individual's fitness is then the combination, by the subclass's
 *  combineFitnesses(), of its fitnesses over all the cases it takes part in.
 *  A subclass implements these two methods; it does not implement evaluate().
 *
 *  \par Cases
 *  The cases are the combinations of \e k = getIndisPerCase() positions among
 *  the \e g = getIndisPerGroup() positions of a group, in lexicographic order,
 *  so there are \f$\binom{g}{k}\f$ of them and each position takes part in
 *  \f$\binom{g-1}{k-1}\f$. For \e g = 4 and \e k = 2 (round-robin pairs):
 *  \verbatim
    (0,1) (0,2) (0,3)
          (1,2) (1,3)
                (2,3)
    \endverbatim
 *  They are built once, by setupCases() at the first evaluation, and kept: changing
 *  the group or case size afterwards does not rebuild them.
 *
 *  \par Algorithm
 *  operate() evaluates the individuals of the deme whose fitness is missing or
 *  invalid:
 *  -# Their indices are listed and shuffled with the system's randomizer.
 *  -# Groups of \e g individuals are taken from the end of the list. The last
 *     group may be short; it is **padded** with individuals of the deme that are
 *     not in the group, drawn uniformly without replacement (they can have a
 *     valid fitness). Beagle::RunTimeException is thrown if the deme has too few
 *     individuals left.
 *  -# Every case of the group that holds at least one non-padding individual is
 *     evaluated. For each individual of the case, the first fitness it gets is
 *     kept as its fitness object, and the next ones are combined into it.
 *  -# The non-padding individuals receive their combined fitness, marked valid;
 *     the padding individuals' fitness is left unchanged. The deme's evaluation
 *     counters are increased by the group's size, padding included, and the
 *     hall-of-fame is updated with the whole deme at the end.
 *
 *  \par
 *  For example, with \e g = 4, \e k = 2 and 10 individuals to evaluate, the
 *  operator makes two groups of 4 and one of 2 padded with 2 other individuals of
 *  the deme. In the padded group, the case (2,3) holds only padding and is
 *  skipped; the 5 others are evaluated.
 *
 *  \par Register parameters and XML
 *  The class registers no parameter beyond those of Beagle::EvaluationOp; the
 *  group and case sizes are set by the constructor or the setters, not from
 *  the register. The XML element is that of Beagle::EvaluationOp.
 *
 *  \par Threading and life cycle
 *  operate() runs sequentially, even under OpenMP. The operator cannot be a
 *  breeder: breed() throws. evaluate(), for one individual, forms a group with it
 *  and pads it from the context's deme.
 *
 *  \sa Beagle::EvaluationOp
 */
class EvaluationMultipleOp : public Beagle::EvaluationOp
{

public:

	//! EvaluationMultipleOp allocator type.
	typedef Beagle::AbstractAllocT<EvaluationMultipleOp, Beagle::EvaluationOp::Alloc>
		Alloc;
	//! EvaluationMultipleOp handle type.
	typedef Beagle::PointerT<EvaluationMultipleOp, Beagle::EvaluationOp::Handle>
		Handle;
	//! EvaluationMultipleOp bag type.
	typedef Beagle::ContainerT<EvaluationMultipleOp, Beagle::EvaluationOp::Bag>
		Bag;

	explicit EvaluationMultipleOp(unsigned int inIndisPerCaseAndGroup = 0,
	                              std::string  inName = "EvaluationMultipleOp");
	explicit EvaluationMultipleOp(unsigned int inIndisPerCase,
	                              unsigned int inIndisPerGroup,
	                              std::string  inName = "EvaluationMultipleOp");
	//! Destructor.
	virtual ~EvaluationMultipleOp()
	{ }

	/*!
	 *  \brief Combines the fitness of one more case into an individual's fitness.
	 *  \param ioFitness1 Fitness accumulated so far, modified to hold the combination.
	 *  \param inFitness2 Fitness from the next case.
	 *
	 *  Called once per case after the first one an individual takes part in, so
	 *  that the combination over all its cases ends in \p ioFitness1 (for example,
	 *  a sum of scores).
	 */
	virtual void combineFitnesses(Beagle::Fitness::Handle       ioFitness1,
	                              const Beagle::Fitness::Handle inFitness2) const = 0;

	/*!
	 *  \brief Evaluates one case: the getIndisPerCase() individuals evaluated together.
	 *  \param inIndividuals Individuals of the case.
	 *  \param ioContexts Their contexts, in the same order; each holds the
	 *    individual's index in the deme.
	 *  \return One new fitness per individual, in the same order. The fitness
	 *    objects are kept, so a new object must be returned for each call.
	 */
	virtual Beagle::Fitness::Bag::Handle evaluateCase(Beagle::Individual::Bag& inIndividuals,
	                                                  Beagle::Context::Bag&    ioContexts) = 0;

	/*!
	 *  \brief Sets the number of individuals per case.
	 *  \param inIndisPerCase Number of individuals per case; must not exceed the group size.
	 *
	 *  Has no effect on the cases once they are built (see the class description).
	 */
	inline void setIndisPerCase(unsigned int inIndisPerCase)
	{
		Beagle_StackTraceBeginM();
		mIndisPerCase = inIndisPerCase;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the number of individuals per group.
	 *  \param inIndisPerGroup Number of individuals per group; must be at least 1.
	 *
	 *  Has no effect on the cases once they are built (see the class description).
	 */
	inline void setIndisPerGroup(unsigned int inIndisPerGroup)
	{
		Beagle_StackTraceBeginM();
		mIndisPerGroup = inIndisPerGroup;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the number of individuals per case.
	 *  \return Number of individuals per case.
	 */
	inline unsigned int getIndisPerCase() const
	{
		Beagle_StackTraceBeginM();
		return mIndisPerCase;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the number of individuals per group.
	 *  \return Number of individuals per group.
	 */
	inline unsigned int getIndisPerGroup() const
	{
		Beagle_StackTraceBeginM();
		return mIndisPerGroup;
		Beagle_StackTraceEndM();
	}

	virtual Beagle::Individual::Handle   breed(Beagle::Individual::Bag&           inBreedingPool,
	                                           const Beagle::BreederNode::Handle& inChild,
	                                           Beagle::Context&                   ioContext) override;
	virtual Beagle::Fitness::Handle      evaluate(Beagle::Individual& inIndividual, Beagle::Context& ioContext) override;
	virtual Beagle::Fitness::Bag::Handle evaluateIndividuals(Beagle::Individual::Bag& ioIndividuals,
	                                                         Beagle::Context::Bag&    ioContexts);
	virtual void                         operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext) override;


protected:

	/*!
	 *  \brief One evaluation case: the positions, within a group, of the individuals evaluated together.
	 */
	struct Case : public Beagle::Object
	{
		//! Case allocator type.
		typedef Beagle::AbstractAllocT<Case, Beagle::Object::Alloc>
			Alloc;
		//! Case handle type.
		typedef Beagle::PointerT<Case, Beagle::Object::Handle>
			Handle;
		//! Case bag type.
		typedef Beagle::ContainerT<Case, Beagle::Object::Bag>
			Bag;

		// Keep the const Object::getName() visible next to the non-const overload.
		using Beagle::Object::getName;

		/*!
		 *  \brief Returns the name of the object.
		 *  \return `Case`.
		 */
		virtual const std::string& getName()
		{
			const static std::string lName("Case");
			return lName;
		}

		std::vector<unsigned int> mIndices;  //!< Positions in the group, in increasing order.
	};

	void                      checkGroupSizes() const;
	virtual unsigned int      enlargeGroup(Beagle::Individual::Bag& ioIndividuals, Beagle::Context::Bag& ioContexts);
	virtual Case::Bag::Handle pruneIgnorableCases(unsigned int inNumToIgnore);
	virtual void              setupCases(unsigned int inSize, Beagle::Context& ioContext);
	virtual void              setupCaseRecursive(unsigned int inSize,
	                                             unsigned int inLastIndex,
	                                             Case::Handle inCase);

	Case::Bag::Handle mCases;           //!< Cases of a full group, built at the first evaluation.
	unsigned int      mIndisPerCase;    //!< Number of individuals per case.
	unsigned int      mIndisPerGroup;   //!< Number of individuals per group.
};

}

}

#endif // Beagle_EC_EvaluationMultipleOp_hpp
