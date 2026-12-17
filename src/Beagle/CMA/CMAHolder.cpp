/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2004 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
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
 *  \file   beagle/GA/src/CMAHolder.cpp
 *  \brief  Source code of class GA::CMAHolder.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/CMA.hpp"

#include <algorithm>
#include <cmath>

#include <Eigen/Eigenvalues>


using namespace Beagle;


/*!
 *  \brief Set the CMA-ES start state: B = I, D = 1, p_c = p_s = 0 and sigma.
 *  \param inN Dimensionality of the problem.
 *  \param inSigma Initial sigma.
 *
 *  The covariance matrix B D^2 B^T is then the identity. Xmean is left as is.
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
 *  \brief Set B and D from the covariance matrix C = B D^2 B^T.
 *  \param inC Covariance matrix (symmetric; only its lower triangle is read).
 *  \return True if the decomposition succeeded; if not, B and D are left unchanged.
 *
 *  The columns of B are the unit eigenvectors of C, and D holds the square roots
 *  of the eigenvalues, in decreasing order, the order PACC::Matrix::computeEigens
 *  produced before 4.0 (Eigen's SelfAdjointEigenSolver gives increasing order; it
 *  is reversed here). The CMA-ES computations do not need an order, as column i
 *  of B always goes with D[i], but it keeps the largest axis first in the logs
 *  and milestones, and the i-th Gaussian draw of the mutation on the i-th largest
 *  axis, as in earlier versions. The signs of the eigenvectors may differ from
 *  PACC's; B D z has the same distribution either way. With repeated
 *  eigenvalues, any orthonormal basis of their eigenspace is a valid B.
 */
bool CMA::CMAValues::decompose(const Eigen::MatrixXd& inC)
{
	Beagle_StackTraceBeginM();
	Eigen::SelfAdjointEigenSolver<Eigen::MatrixXd> lSolver(inC);
	if(lSolver.info() != Eigen::Success) return false;
	mB.eigen() = lSolver.eigenvectors().rowwise().reverse();
	mD.eigen() = lSolver.eigenvalues().reverse();
	// Rounding can leave an eigenvalue of a positive semi-definite C slightly
	// negative: clamp it to 0 instead of taking the square root of it (NaN).
	for(Eigen::Index i = 0; i < mD.eigen().size(); ++i) mD.eigen()[i] = std::sqrt(std::max(0.0, mD.eigen()[i]));
	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Construct CMA value holder system component, which contain global CMA values.
 */
CMA::CMAHolder::CMAHolder() :
	Beagle::Component("CMAHolder")
{ }


/*!
 *  \brief Read CMA holder system component from XML iterator.
 *  \param inIter Iterator to read CMA holder from.
 *  \param ioSystem Evolutionary system.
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
			for(Beagle::XML::ConstIterator lChild2 = lChild->getFirstChild(); lChild2; ++lChild2) {
				if(lChild2->getType() != Beagle::XML::eData) continue;
				if(lChild2->getFirstChild() == NULL)
					throw Beagle_IOExceptionNodeM(*lChild2, "child expected!");
				if(lChild2->getValue() == "B")
					lValues.mB.read(lChild2->getFirstChild());
				else if(lChild2->getValue() == "D")
					lValues.mD.read(lChild2->getFirstChild());
				else if(lChild2->getValue() == "PC")
					lValues.mPC.read(lChild2->getFirstChild());
				else if(lChild2->getValue() == "PS")
					lValues.mPS.read(lChild2->getFirstChild());
				else if(lChild2->getValue() == "Xmean")
					lValues.mXmean.read(lChild2->getFirstChild());
				else if(lChild2->getValue() == "Sigma")
					lValues.mSigma.read(lChild2->getFirstChild());
			}
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Write CMA system component into XML streamer.
 *  \param ioStreamer XML streamer to write CMA holder into.
 *  \param inIndent Whether output should be indented.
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
