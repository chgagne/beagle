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
 *  \file   Beagle/SAES/MutationOp.hpp
 *  \brief  Definition of the class SAES::MutationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::SAES::MutationOp, the self-adaptive mutation of SA-ES
 *  individuals.
 */

#ifndef Beagle_SAES_MutationOp_hpp
#define Beagle_SAES_MutationOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{

namespace SAES
{

/*!
 *  \class MutationOp Beagle/SAES/MutationOp.hpp "Beagle/SAES/MutationOp.hpp"
 *  \brief Self-adaptive mutation: log-normal update of each step size, then
 *    Gaussian mutation of each value with its new step size.
 *  \ingroup SAESF
 *  \ingroup Op
 *
 *  MutationOp implements mutate() for Beagle::SAES::PairVector genotypes; the
 *  choice of the individuals and the two ways of use (breeder or deme operator)
 *  come from Beagle::EC::MutationOp. It is the `MutationOp` concept of the SA-ES
 *  package and the mutation of Beagle::SAES::Algorithm.
 *
 *  \par Algorithm
 *  This is the uncorrelated self-adaptive mutation with one step size per
 *  variable of Schwefel (1981), as presented by B&auml;ck and Schwefel (1993). For
 *  each genotype of the individual, with \e n its number of pairs:
 *  -# draws one \f$N \sim N(0,1)\f$, common to all the pairs of the genotype;
 *  -# for each pair \e i, draws two independent \f$N_i, Z_i \sim N(0,1)\f$ and
 *     computes
 *     \f[ \sigma'_i = \max\left(\sigma_i\, e^{\tau' N + \tau N_i},\ \sigma_{\min,i}\right), \qquad
 *         x'_i = \min\left(\max\left(x_i + \sigma'_i Z_i,\ \mathrm{min}_i\right),\ \mathrm{max}_i\right), \f]
 *     \f[ \tau' = \frac{1}{\sqrt{2n}}, \qquad \tau = \frac{1}{\sqrt{2\sqrt{n}}}. \f]
 *
 *  \par
 *  The step size is mutated first and the value moves with the new step size,
 *  so a child is judged with the step size it carries. The common factor
 *  \f$e^{\tau' N}\f$ changes the overall scale of the steps, the individual
 *  factors \f$e^{\tau N_i}\f$ their shape. \f$\sigma_{\min,i}\f$ comes from
 *  `saes.mut.minstrategy` and keeps the steps from vanishing;
 *  \f$\mathrm{min}_i\f$ and \f$\mathrm{max}_i\f$ come from `saes.value.min` and
 *  `saes.value.max`. A dimension beyond the end of one of these arrays uses its
 *  last element. The draws use the system's randomizer, in the order
 *  \f$N, N_1, Z_1, N_2, Z_2, \dots\f$. Every call mutates, so mutate() always
 *  returns true.
 *
 *  \par
 *  Since 4.0.0, \f$Z_i\f$ is drawn independently of \f$N_i\f$, as in Schwefel's
 *  rule; earlier versions reused \f$N_i\f$ for the step.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `saes.mut.prob` | Double | 1.0 | Mutation probability: the breeding probability as a breeder, the probability that each individual is mutated as a deme operator; the key is a constructor argument. |
 *  | `saes.mut.minstrategy` | DoubleArray | 0.01 | Lower bound \f$\sigma_{\min,i}\f$ of the step sizes; the key is a constructor argument. |
 *  | `saes.value.max` | DoubleArray | DBL_MAX | Upper bound of the values. |
 *  | `saes.value.min` | DoubleArray | -DBL_MAX | Lower bound of the values. |
 *  The mutation probability is registered before Beagle::EC::MutationOp
 *  registers the same key, so its default is 1.0 rather than the base class's
 *  0.1. The bounds are shared with Beagle::SAES::InitializationOp.
 *
 *  \par XML
 *  Two optional attributes give other register keys: `mutationpb` for the
 *  mutation probability and `minstrategy` for the minimum step sizes. As a
 *  breeder, the element has one child, the subtree that provides the individual
 *  to mutate:
 *  \code{.xml}
 *  <SAES-MutationOp mutationpb="saes.mut.prob" minstrategy="saes.mut.minstrategy">
 *    <SelectRandomOp/>
 *  </SAES-MutationOp>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  As a deme operator under OpenMP, Beagle::EC::MutationOp::operate() mutates
 *  the individuals in parallel; Beagle::System::getRandomizer() returns each
 *  thread's own randomizer.
 *
 *  \sa Beagle::SAES::MutationQROp, Beagle::SAES::PairVector,
 *      Beagle::EC::MutationOp
 */
class MutationOp : public EC::MutationOp
{

public:

	//! SAES::MutationOp allocator type.
	typedef AllocatorT<MutationOp, EC::MutationOp::Alloc>
		Alloc;
	//! SAES::MutationOp handle type.
	typedef PointerT<MutationOp, EC::MutationOp::Handle>
		Handle;
	//! SAES::MutationOp bag type.
	typedef ContainerT<MutationOp, EC::MutationOp::Bag>
		Bag;

	explicit MutationOp(std::string inMutationPbName = "saes.mut.prob",
	                    std::string inMinStrategyName = "saes.mut.minstrategy",
	                    std::string inName = "SAES-MutationOp");
	//! Destructor.
	virtual ~MutationOp()
	{ }

	virtual bool mutate(Beagle::Individual& ioIndividual, Context& ioContext);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void registerParams(System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	DoubleArray::Handle mMaxValue;           //!< Upper bounds of the values (`saes.value.max`).
	DoubleArray::Handle mMinValue;           //!< Lower bounds of the values (`saes.value.min`).
	DoubleArray::Handle mMinStrategy;        //!< Lower bounds of the step sizes.
	std::string         mMinStrategyName;    //!< Register key of the lower bounds of the step sizes.
};

}
}

#endif // Beagle_SAES_MutationOp_hpp
