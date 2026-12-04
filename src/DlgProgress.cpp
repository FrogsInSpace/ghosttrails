// ---------------------------------------------------------------------------
//
// DlgProgress.cpp
//
// IProgress implementation that shows the progress as text of a button, see DlgProgress.h
//
// ---------------------------------------------------------------------------

#include "DlgProgress.h"

// ----------------------------------------------------------------------------

void ButtonProgress::progressStart() {
  curPct = 0;
  if (setPercent) setPercent(curPct);
}

void ButtonProgress::progressNotify(int progress, int total) {
  if (total <= 0) return;

  int newPct = static_cast<int>(100.0f * static_cast<float>(progress) / static_cast<float>(total));
  if (newPct != curPct) {
    curPct = newPct;
    if (setPercent) setPercent(curPct);
  }
}

void ButtonProgress::progressEnd() {
  if (reset) reset();
}

// ----------------------------------------------------------------------------
