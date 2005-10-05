#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <numeric>

#include "beagle/Beagle.hpp"

using namespace std;
using namespace Beagle;

int main(int argc, char** argv) {
  try {
    // Read matrix
    cout << "Please type in the matrix A to use:" << endl;
    std::string lBuffer;
    cin >> lBuffer;
    std::istringstream lISS(lBuffer);
    PACC::XML::Document lParser;
    lParser.parse(lISS);
    PACC::XML::ConstIterator lRootNode = lParser.getFirstRoot();
    Matrix lA;
    lA.read(lRootNode);
    cout << "Matrix A read: " << lA.serialize() << endl;

    // Transpose
    lA.transpose();
    cout << "Transposed matrix A: " << lA.serialize() << endl;
    lA.transpose();
    cout << "Restored matrix A: " << lA.serialize() << endl; 

    // Multiply matrix with itself
    Beagle::Matrix lB(lA), lC;
    lB.transpose();
    lC = lA * lB;
    cout << "A * A': " << lC.serialize() << endl;

    // If matrix is square
    if(lA.getRows() == lA.getCols()) {
      // Inverse
      Matrix lTmp = lA;
      lTmp.invert();
      cout << "Inversed matrix A: " << lTmp.serialize() << endl;
      lTmp.invert();
      cout << "Restored matrix A: " << lTmp.serialize() << endl;

      // Determinant
      double lDet = lA.computeDeterminant();
      cout << "Determinant of matrix A: " << lDet << endl;

      // Eigen vectors and eigen values
      Vector lEigenVal;
      Matrix lEigenVec;
      lA.computeEigens(lEigenVal, lEigenVec);
      cout << "Eigenvalues: "  << lEigenVal.serialize() << endl;
      cout << "Eigenvectors: " << lEigenVec.serialize() << endl;
    }
    
    cout << "Exiting" << endl;
  }
  catch(Exception& inException) {
    inException.terminate(cerr);
  }
  catch(std::exception& inException) {
    cerr << "Standard exception catched:" << endl << flush;
    cerr << inException.what() << endl << flush;
    return 1;
  }
  return 0;
}
