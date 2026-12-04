#ifndef _DLGPROGRESS_H_
#define _DLGPROGRESS_H_

#include <functional>

#include "IProgress.h"

// ---------------------------------------------------------------------------
//
// DlgProgress.h
//
// Implementations of IProgress. The former modal progress dialog (DlgProgress) with its worker thread was not in use anymore and is gone.
//
// ---------------------------------------------------------------------------

// Ignores all progress messages.
class NullProgress : public IProgress {
 public:
  NullProgress(){};

  virtual void progressStart(){};
  virtual void progressNotify(int progress, int total){};
  virtual void progressEnd(){};

  virtual bool isCancelled() { return false; };
};

// ----------------------------------------------------------------------------

// Reports the progress as a percentage to a button of the UI. The button itself is not known here: the UI passes the functions that set
// the percentage text, and that reset the text of the button. The percentage is reported only when it changes.
// The optional cancel function is polled by the progress users (once per time step), it returns true to abort the operation.
class ButtonProgress : public IProgress {
 private:
  std::function<void(int)> setPercent;
  std::function<void()> reset;
  std::function<bool()> cancelCheck;
  int curPct;

 public:
  ButtonProgress(std::function<void(int)> setPercentFn, std::function<void()> resetFn, std::function<bool()> cancelCheckFn = nullptr)
      : setPercent(std::move(setPercentFn)), reset(std::move(resetFn)), cancelCheck(std::move(cancelCheckFn)), curPct(0){};

  virtual void progressStart();
  virtual void progressNotify(int progress, int total);
  virtual void progressEnd();

  virtual bool isCancelled() { return cancelCheck && cancelCheck(); };
};

#endif  // _DLGPROGRESS_H_
