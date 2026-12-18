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
 *  \file   Beagle/CMA/CMAHolder.hpp
 *  \brief  Definition of the struct CMA::CMAValues and the class CMA::CMAHolder.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::CMA::CMAValues, the state of one CMA-ES strategy, and
 *  Beagle::CMA::CMAHolder, the system component that keeps one such state per
 *  deme.
 */

#ifndef Beagle_GA_CMAHolder_hpp
#define Beagle_GA_CMAHolder_hpp

#include <string>

#include <Eigen/Core>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Component.hpp"


namespace Beagle
{
namespace CMA
{


/*!
 *  \struct CMAValues Beagle/CMA/CMAHolder.hpp "Beagle/CMA/CMAHolder.hpp"
 *  \brief State of one CMA-ES strategy: mean, step size, covariance factors and evolution paths.
 *  \ingroup CMA
 *
 *  For a problem of dimension \e n, the state holds:
 *  | Member | Size | Symbol | Content |
 *  |---|---|---|---|
 *  | `mB` | \e n x \e n | \f$B\f$ | Unit eigenvectors of the covariance matrix \f$C\f$, one per column. |
 *  | `mD` | \e n | \f$D\f$ | Square roots of the eigenvalues of \f$C\f$, \f$D_i\f$ going with column \e i of \f$B\f$, largest first. |
 *  | `mPC` | \e n | \f$p_c\f$ | Evolution path of the covariance matrix. |
 *  | `mPS` | \e n | \f$p_\sigma\f$ | Evolution path of the step size (conjugate path). |
 *  | `mXmean` | \e n | \f$m\f$ | Mean the current generation's children were sampled from. |
 *  | `mSigma` | 1 | \f$\sigma\f$ | Global step size. |
 *  The covariance matrix is not stored: it is \f$C = B D^2 B^T\f$, with \f$D\f$
 *  read as a diagonal matrix. The mutation samples
 *  \f$x = m + \sigma B D z\f$, \f$z \sim N(0, I)\f$; storing \f$B\f$ and
 *  \f$D\f$ rather than \f$C\f$ saves an eigendecomposition at each mutation.
 *
 *  initialize() sets the starting state (\f$C = I\f$, both paths zero) and
 *  decompose() replaces \f$B\f$ and \f$D\f$ after the covariance update of
 *  Beagle::CMA::MuWCommaLambdaCMAFltVecOp, which owns all the other changes.
 *  `mXmean` is set by the replacement strategy each time it breeds; after its
 *  update, it still holds the mean before the update, since the next mean is
 *  computed from the deme at the next generation.
 */
struct CMAValues
{
	Matrix mB;       //!< Eigenvectors of the covariance matrix, in columns (\f$B\f$).
	Vector mD;       //!< Square roots of the eigenvalues of the covariance matrix, largest first (\f$D\f$).
	Vector mPC;      //!< Evolution path of the covariance matrix (\f$p_c\f$).
	Vector mPS;      //!< Evolution path of the step size (\f$p_\sigma\f$).
	Vector mXmean;   //!< Mean of the distribution the children were sampled from (\f$m\f$).
	Double mSigma;   //!< Global step size (\f$\sigma\f$).

	//! Constructs an empty state (all vectors and matrices of size 0); see initialize().
	CMAValues()
	{ }

	void initialize(unsigned int inN, double inSigma);
	bool decompose(const Eigen::MatrixXd& inC);
};


/*!
 *  \class CMAHolder Beagle/CMA/CMAHolder.hpp "Beagle/CMA/CMAHolder.hpp"
 *  \brief System component holding the CMA-ES state of each deme.
 *  \ingroup CMA
 *  \ingroup Sys
 *
 *  CMA-ES adapts one search distribution per deme; its state (a
 *  Beagle::CMA::CMAValues) belongs to no individual, so it is kept in the system,
 *  in this component, a map from the deme index to the state. The component is
 *  named `CMAHolder`; Beagle::CMA::PackageCMAES adds it.
 *
 *  Its users find it with `getComponent("CMAHolder")` and look up the context's
 *  deme index:
 *  - Beagle::CMA::MuWCommaLambdaCMAFltVecOp creates and initializes the entry of
 *    a deme at generation 0 or 1, or when the entry is missing, and updates it at each
 *    generation;
 *  - Beagle::CMA::MutationCMAFltVecOp and Beagle::CMA::MutationQRCMAFltVecOp read
 *    it, and throw if the entry of the deme is missing;
 *  - Beagle::CMA::TermCMAOp reads it, and skips its tests if the entry is missing.
 *
 *  \par XML
 *  The component is written in milestones inside the `<System>` element, so that
 *  a restarted run continues with the same strategy state. Each entry is a
 *  `CMAValues` element with the deme index; matrices are written row after row,
 *  rows separated by `;` and columns by `,`, vectors with their elements
 *  separated by `;`, all with 17 significant digits. For \e n = 2:
 *  \code{.xml}
 *  <CMAHolder>
 *    <CMAValues index="0">
 *      <B>0.80000000000000004,-0.59999999999999998;0.59999999999999998,0.80000000000000004</B>
 *      <D>1.3;0.69999999999999996</D>
 *      <PC>0.10000000000000001;-0.20000000000000001</PC>
 *      <PS>0.5;-0.40000000000000002</PS>
 *      <Xmean>1.5;-2</Xmean>
 *      <Sigma>0.25</Sigma>
 *    </CMAValues>
 *  </CMAHolder>
 *  \endcode
 *  Reading clears the map first. A `CMAValues` element without `index` is an
 *  error; within it, the six children may come in any order, unknown children
 *  are ignored. A missing `B`, `D`, `PC`, `PS` or `Xmean` leaves its member
 *  empty (size 0); a missing `Sigma` leaves the step size uninitialized.
 *
 *  \par Threading
 *  The component has no lock. The replacement strategy breeds its children one
 *  after the other, on the thread that processes the deme, and changes the
 *  deme's entry only before and after breeding, so the mutations it calls read
 *  a state that does not move.
 *
 *  \sa Beagle::CMA::CMAValues, Beagle::Component
 */
class CMAHolder : public Beagle::Component,
                  public std::map<unsigned int, CMAValues, std::less<unsigned int>>
{

public:

	//! CMA::CMAHolder allocator type.
	typedef AllocatorT<CMAHolder, Beagle::Component::Alloc>
		Alloc;
	//! CMA::CMAHolder handle type.
	typedef PointerT<CMAHolder, Beagle::Component::Handle>
		Handle;
	//! CMA::CMAHolder bag type.
	typedef ContainerT<CMAHolder, Beagle::Component::Bag>
		Bag;

	explicit CMAHolder();
	//! Destructor.
	virtual ~CMAHolder()
	{ }

	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
};

}
}

#endif // Beagle_CMA_CMAHolder_hpp
