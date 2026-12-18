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
 *  \file   Beagle/CMA/CMAHolder.cpp
 *  \brief  Source code of the struct CMA::CMAValues and the class CMA::CMAHolder.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/CMA.hpp"

#include <algorithm>
#include <cmath>

#include <Eigen/Eigenvalues>


using namespace Beagle;


/*!
 *  \brief Sets the starting state: \f$B = I\f$, \f$D = 1\f$, \f$p_c = p_\sigma = 0\f$ and the step size.
 *  \param inN Dimension \e n of the problem; the matrices and vectors are resized to it.
 *  \param inSigma Initial step size \f$\sigma_0\f$ (`cma.sigma`).
 *
 *  The covariance matrix \f$B D^2 B^T\f$ is then the identity. `mXmean` is left
 *  as is: the replacement strategy sets it from the deme.
 */
void CMA::CMAValues::initialize(unsigned int inN, double inSigma)
{
	Beagle_StackTraceBeginM();
	mB.eigen().setIdentity(inN, inN);
	mD.eigen().setOnes(inN);
	mPC.eigen().setZero(inN);
	mPS.eigen().setZero(inN);
	mSigma = inSigma;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets \f$B\f$ and \f$D\f$ from the covariance matrix \f$C = B D^2 B^T\f$.
 *  \param inC Covariance matrix, symmetric; only its lower triangle is read.
 *  \return True if the decomposition succeeded; false if Eigen's solver failed
 *    (for example on NaN or infinite elements), in which case \f$B\f$ and
 *    \f$D\f$ are left unchanged.
 *
 *  Uses Eigen's SelfAdjointEigenSolver. The columns of \f$B\f$ are the unit
 *  eigenvectors of \f$C\f$, and \f$D\f$ holds the square roots of the
 *  eigenvalues, in decreasing order, the order PACC::Matrix::computeEigens
 *  produced before 4.0 (Eigen gives increasing order; it is reversed here). The
 *  CMA-ES computations do not need an order, as column \e i of \f$B\f$ always
 *  goes with \f$D_i\f$, but the order keeps the largest axis first in the logs
 *  and milestones, and the \e i-th Gaussian draw of the mutation on the \e i-th
 *  largest axis, as in earlier versions. The signs of the eigenvectors may differ
 *  from PACC's; \f$B D z\f$ has the same distribution either way. With repeated
 *  eigenvalues, any orthonormal basis of their eigenspace is a valid \f$B\f$.
 *
 *  The condition number of \f$C\f$ is limited to \f$10^{14}\f$, as in Hansen's
 *  `cmaes.m`: if the largest eigenvalue exceeds \f$10^{14}\f$ times the
 *  smallest, \f$\lambda_{\max}/10^{14} - \lambda_{\min}\f$ is added to every
 *  eigenvalue (that is, to the diagonal of \f$C\f$), so that every \f$D_i\f$ is
 *  positive and the update can divide by it. Rounding can leave an eigenvalue
 *  of a positive semi-definite \f$C\f$ slightly negative, or exactly zero; the
 *  limit lifts it too (since 4.0; earlier versions gave NaN for a negative
 *  eigenvalue). An eigenvalue still negative after that (only if all are
 *  nonpositive) is clamped to 0 before the square root.
 */
bool CMA::CMAValues::decompose(const Eigen::MatrixXd& inC)
{
	Beagle_StackTraceBeginM();
	Eigen::SelfAdjointEigenSolver<Eigen::MatrixXd> lSolver(inC);
	if(lSolver.info() != Eigen::Success) return false;
	mB.eigen() = lSolver.eigenvectors().rowwise().reverse();
	mD.eigen() = lSolver.eigenvalues().reverse();
	// Limit the condition number of C to 1e14 (Hansen's cmaes.m): a zero or
	// slightly negative eigenvalue (rounding) would give D_i = 0, and the update
	// divides by D_i.
	const Eigen::Index lN = mD.eigen().size();
	if(lN > 0) {
		const double lMaxEW = mD.eigen()[0];
		const double lMinEW = mD.eigen()[lN - 1];
		if(lMaxEW > (1e14 * lMinEW)) mD.eigen().array() += (lMaxEW / 1e14) - lMinEW;
	}
	// If every eigenvalue is nonpositive, clamp to 0 instead of taking the
	// square root of a negative number (NaN).
	for(Eigen::Index i = 0; i < mD.eigen().size(); ++i) mD.eigen()[i] = std::sqrt(std::max(0.0, mD.eigen()[i]));
	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Constructs an empty holder, a component named `CMAHolder`.
 */
CMA::CMAHolder::CMAHolder() :
	Beagle::Component("CMAHolder")
{ }


/*!
 *  \brief Reads the holder from a `<CMAHolder>` element, replacing its content.
 *  \param inIter XML node of the `<CMAHolder>` element.
 *  \param ioSystem Evolutionary system; not used.
 *  \throw Beagle::IOException If the node is not a `<CMAHolder>` element, if a
 *    `<CMAValues>` element has no `index` attribute, if one of its child
 *    elements is empty, or if one of the six (`B`, `D`, `PC`, `PS`, `Xmean`,
 *    `Sigma`) is missing (since 4.0; a missing one kept its previous value, an
 *    indeterminate sigma for a new entry).
 *
 *  Clears the map, then reads each `<CMAValues>` element into the entry of its
 *  index; see the class description for the format. Children of other names
 *  are ignored.
 */
void CMA::CMAHolder::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "CMAHolder"))
		throw Beagle_IOExceptionNodeM(*inIter, "tag <CMAHolder> expected!");
	clear();
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "CMAValues")) {
			std::string lIndexStr = lChild->getAttribute("index");
			if(lIndexStr.empty()) throw Beagle_IOExceptionNodeM(*lChild, "attribute 'index' expected!");
			unsigned int    lIndex = str2uint(lIndexStr);
			CMA::CMAValues& lValues = (*this)[lIndex];
			unsigned int    lRead = 0;   // One bit per child element read.
			for(Beagle::XML::ConstIterator lChild2 = lChild->getFirstChild(); lChild2; ++lChild2) {
				if(lChild2->getType() != Beagle::XML::eData) continue;
				if(lChild2->getFirstChild() == NULL)
					throw Beagle_IOExceptionNodeM(*lChild2, "child expected!");
				if(lChild2->getValue() == "B") {
					lValues.mB.read(lChild2->getFirstChild());
					lRead |= 1;
				} else if(lChild2->getValue() == "D") {
					lValues.mD.read(lChild2->getFirstChild());
					lRead |= 2;
				} else if(lChild2->getValue() == "PC") {
					lValues.mPC.read(lChild2->getFirstChild());
					lRead |= 4;
				} else if(lChild2->getValue() == "PS") {
					lValues.mPS.read(lChild2->getFirstChild());
					lRead |= 8;
				} else if(lChild2->getValue() == "Xmean") {
					lValues.mXmean.read(lChild2->getFirstChild());
					lRead |= 16;
				} else if(lChild2->getValue() == "Sigma") {
					lValues.mSigma.read(lChild2->getFirstChild());
					lRead |= 32;
				}
			}
			if(lRead != 63)
				throw Beagle_IOExceptionNodeM(*lChild, "elements <B>, <D>, <PC>, <PS>, <Xmean> and <Sigma> expected!");
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes one `<CMAValues>` element per deme, in increasing deme index.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 *
 *  Beagle::Component::write() opens and closes the `<CMAHolder>` element around
 *  this content; see the class description for the format.
 */
void CMA::CMAHolder::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	for(CMA::CMAHolder::const_iterator lIterMap = begin(); lIterMap != end(); ++lIterMap) {
		ioStreamer.openTag("CMAValues", inIndent);
		ioStreamer.insertAttribute("index", uint2str(lIterMap->first));
		ioStreamer.openTag("B", inIndent);
		lIterMap->second.mB.write(ioStreamer, inIndent);
		ioStreamer.closeTag();
		ioStreamer.openTag("D", inIndent);
		lIterMap->second.mD.write(ioStreamer, inIndent);
		ioStreamer.closeTag();
		ioStreamer.openTag("PC", inIndent);
		lIterMap->second.mPC.write(ioStreamer, inIndent);
		ioStreamer.closeTag();
		ioStreamer.openTag("PS", inIndent);
		lIterMap->second.mPS.write(ioStreamer, inIndent);
		ioStreamer.closeTag();
		ioStreamer.openTag("Xmean", inIndent);
		lIterMap->second.mXmean.write(ioStreamer, inIndent);
		ioStreamer.closeTag();
		ioStreamer.openTag("Sigma", inIndent);
		lIterMap->second.mSigma.write(ioStreamer, inIndent);
		ioStreamer.closeTag();
		ioStreamer.closeTag();
	}
	Beagle_StackTraceEndM();
}
