#ifndef DefaultSignalHandler_hpp
#define DefaultSignalHandler_hpp

#include "Util.hpp"

class DefaultSignalHandler : public PACC::SignalHandler {

public:

  DefaultSignalHandler();
  virtual ~DefaultSignalHandler();

  virtual void handleSignal(int inSignalNumber);

};

#endif // DefaultSignalHandler_hpp
