#include "Util.hpp"

class DefaultSignalHandler : public PACC::SignalHandler {
public:
  DefaultSignalHandler();
  virtual ~DefaultSignalHandler();

  virtual void handleSignal(int inSignalNumber);
};
