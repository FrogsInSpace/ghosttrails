#include "GhostTrails.h"

#include <ParticleFlow/IParticleGroup.h>
#include <ParticleFlow/PFExport.h>
#include "IParticleObjectExt.h"

#include "resource.h"

// Disable deprecated warnings for strcpy etc.
#pragma warning(disable : 4996)

// ----------------------------------------------------------------------------

class MyEnumProc : public DependentEnumProc {
 public:
  virtual int proc(ReferenceMaker *rmaker); 
  INodeTab Nodes;
};

int MyEnumProc::proc(ReferenceMaker *rmaker) {
  if (rmaker->SuperClassID() == BASENODE_CLASS_ID) {
    Nodes.Append(1, (INode **)&rmaker);
  }
  return 0;
}

// ----------------------------------------------------------------------------

// The dialog to choose from the collected events is a Qt dialog (GTAddEventsDialog in GTDialogs.cpp), it is shown by the rollup.
void GhostTrails::CollectPFEvents(Tab<INode *>& events) {
  events.ZeroCount();

  TimeValue t = GetCOREInterface()->GetTime();

  INode *node = NULL;
  Interval ivalid;

  pblock->GetValue(pb_particle_node, t, node, ivalid, 0);

  if (!node) return;

  ObjectState tos = node->EvalWorldState(t, TRUE);

  if (!tos.obj || !tos.obj->IsParticleSystem()) return;

  IParticleObjectExt *epobj = (IParticleObjectExt *)tos.obj->GetInterface(PARTICLEOBJECTEXT_INTERFACE);

  if (!epobj) return;

  MyEnumProc dep;
  tos.obj->DoEnumDependents(&dep);

  for (int i = 0; i < dep.Nodes.Count(); i++) {
    INode *eventNode = dep.Nodes[i];

    Object *obj = eventNode->GetObjectRef();

    if ((obj) && (obj->GetInterface(PARTICLEGROUP_INTERFACE))) {
      events.Append(1, &eventNode);
    }
  }
}

// ----------------------------------------------------------------------------
