// ---------------------------------------------------------------------------
//
// MaxProgress.cpp
//
// Class that handle progress update and cancellation messages in Max
//
// ---------------------------------------------------------------------------

#include "MaxProgress.h"
#include "IProgress.h"
#include "Max.h"

// --------------------------------------------------------------------------

MaxProgress::MaxProgress(Interface* iface, const TCHAR* message) : ip(iface), msg(message ? message : _T("")), active(false) {}

// --------------------------------------------------------------------------

// The thread function is not used for any work, the progress bar is only shown between ProgressStart() and ProgressEnd().
DWORD WINAPI dummyFn(LPVOID arg) { return (0); }

void MaxProgress::progressStart() {
  LPVOID arg = (LPVOID)0;
  ip->SetCancel(FALSE);
  ip->ProgressStart(const_cast<TCHAR*>(msg.c_str()), TRUE, dummyFn, arg);
  active = true;
}

// --------------------------------------------------------------------------

void MaxProgress::progressNotify(int progress, int total) {
  if (!active || total <= 0) return;

  int pct = (int)(100.0f * (float)progress / (float)total);
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;
  ip->ProgressUpdate(pct);
}

// --------------------------------------------------------------------------

void MaxProgress::progressEnd() {
  if (!active) return;
  active = false;
  ip->ProgressEnd();
}

// --------------------------------------------------------------------------

bool MaxProgress::isCancelled() { return active && (ip->GetCancel() == TRUE); }

// --------------------------------------------------------------------------
