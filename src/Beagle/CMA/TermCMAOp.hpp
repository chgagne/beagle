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
 *  \file   Beagle/CMA/TermCMAOp.hpp
 *  \brief  Definition of the class CMA::TermCMAOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::CMA::TermCMAOp, the termination criteria of CMA-ES.
 */

#ifndef Beagle_CMA_TermCMAOp_hpp
#define Beagle_CMA_TermCMAOp_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/EC/TerminationOp.hpp"


namespace Beagle
{
namespace CMA
{

/*!
 *  \class TermCMAOp Beagle/CMA/TermCMAOp.hpp "Beagle/CMA/TermCMAOp.hpp"
 *  \brief CMA-ES termination: stops when the search distribution is degenerate or too small to move the mean.
 *  \ingroup CMA
 *  \ingroup Op
 *
 *  A termination operator (Beagle::EC::TerminationOp) for the main-loop set,
 *  placed after the CMA replacement strategy. It tests the state of the deme in
 *  the Beagle::CMA::CMAHolder component; when one criterion holds, it logs which
 *  one at the info level and clears the context's continue flag: the operators
 *  that follow it in the main-loop set still run on this deme, then the
 *  evolution stops, without processing the next demes of the generation.
 *  It is the `TerminationOp` concept of Beagle::CMA::PackageCMAES, so the
 *  default algorithm (Beagle::CMA::AlgoCMAES) stops on these criteria only.
 *
 *  \par Algorithm
 *  Nothing is tested at generation 0, nor when the deme has no entry in the
 *  holder or its dimension \e n is 0. Otherwise, with \f$\sigma_0\f$ =
 *  `cma.sigma`, \f$\sigma\f$, \f$m\f$, \f$p_c\f$ and \f$C = B D^2 B^T\f$ from the
 *  state, the criteria are tested in this order, and the first one that holds
 *  stops the run (their names are those of Hansen's `cmaes.m`, written in the
 *  log message):
 *  -# **conditioncov**: \f$\max_i D_i^2 \cdot \max_i (1 / D_i^2)\f$, the
 *     condition number of \f$C\f$, exceeds `cma.tolcond`. A \f$D_i\f$ of 0 next
 *     to a nonzero one gives an infinite condition number, so it stops the run.
 *  -# **TolX**: for every \e i, \f$\sigma \sqrt{C_{ii}} < \f$ `cma.tolval`
 *     \f$\cdot\, \sigma_0\f$ and \f$|\sigma p_{c,i}| < \f$ `cma.tolval`
 *     \f$\cdot\, \sigma_0\f$: every coordinate's standard deviation and every
 *     element of the step of the covariance path are below the tolerance.
 *  -# **noeffectaxis**: for every column \e i of \f$B D\f$, adding
 *     \f$\sigma (B D)_{\cdot i}\f$ to \f$m\f$ leaves \f$m\f$ unchanged in floating
 *     point: no principal axis can move the mean.
 *  -# **noeffectcoord**: for every \e i, adding \f$\sigma \sqrt{C_{ii}}\f$ to
 *     \f$m_i\f$ leaves it unchanged.
 *
 *  \par
 *  \f$m\f$ is the state's `mXmean`, the mean the last children were sampled
 *  from, not the mean after the last update (see Beagle::CMA::CMAValues), while
 *  \f$\sigma\f$ and \f$C\f$ are the updated ones. The tests use every axis and
 *  every coordinate and so do not depend on the order of the eigenvalues.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `cma.sigma` | Double | 0.5 | Initial step size \f$\sigma_0\f$; the TolX tolerance is relative to it. Shared with Beagle::CMA::MuWCommaLambdaCMAFltVecOp. |
 *  | `cma.tolval` | Double | 1e-12 | TolX tolerance, as a fraction of \f$\sigma_0\f$. |
 *  | `cma.tolcond` | Double | 1e14 | Largest accepted condition number of \f$C\f$. |
 *
 *  \par XML
 *  \code{.xml}
 *  <CMA-TermCMAOp/>
 *  \endcode
 *  The legacy name `GA-TermCMAOp` is also accepted.
 *
 *  \sa Beagle::CMA::MuWCommaLambdaCMAFltVecOp, Beagle::EC::TerminationOp
 */
class TermCMAOp : public EC::TerminationOp
{

public:

	//! CMA::TermCMAOp allocator type.
	typedef AllocatorT<CMA::TermCMAOp, EC::TerminationOp::Alloc>
		Alloc;
	//! CMA::TermCMAOp handle type.
	typedef PointerT<CMA::TermCMAOp, EC::TerminationOp::Handle>
		Handle;
	//! CMA::TermCMAOp bag type.
	typedef ContainerT<CMA::TermCMAOp, EC::TerminationOp::Bag>
		Bag;

	explicit TermCMAOp(std::string inName = "CMA-TermCMAOp");
	//! Destructor.
	virtual ~TermCMAOp()
	{ }

	virtual void registerParams(System& ioSystem);
	virtual bool terminate(const Deme& inDeme, Context& ioContext);

protected:

	Double::Handle mSigma;       //!< Initial step size \f$\sigma_0\f$ (`cma.sigma`).
	Double::Handle mTolX;        //!< Step tolerance, relative to \f$\sigma_0\f$ (`cma.tolval`).
	Double::Handle mTolCond;     //!< Largest condition number of \f$C\f$ (`cma.tolcond`).
};

}
}

#endif // Beagle_CMA_TermCMAOp_hpp
