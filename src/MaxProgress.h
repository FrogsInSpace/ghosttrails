#ifndef _MAXPROGRESS_H_
#define _MAXPROGRESS_H_

#include <tchar.h>

#include <string>

#include "IProgress.h"

class Interface;

// ---------------------------------------------------------------------------
//
// MaxProgress.h
//
// Class that handle progress update and cancellation messages in Max
// (progress bar with Cancel button in the status area of 3ds Max).
//
// ---------------------------------------------------------------------------

class MaxProgress : public IProgress {
 public:
  MaxProgress(Interface* iface, const TCHAR* message);

  void progressStart();
  void progressNotify(int progress, int total);
  void progressEnd();

  bool isCancelled();

 private:
  Interface* ip;
  std::basic_string<TCHAR> msg;
  bool active;  // between progressStart() and progressEnd(); the builders may call progressEnd() twice
};

#endif  // _MAXPROGRESS_H_
