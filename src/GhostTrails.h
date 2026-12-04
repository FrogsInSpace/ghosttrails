/**********************************************************************
 *<
        FILE: GhostTrails.h

        DESCRIPTION:	Template Utility

        CREATED BY:

        HISTORY:

 *>	Copyright (c) 1997, All Rights Reserved.
 **********************************************************************/

#ifndef __GHOSTTRAILS__H
#define __GHOSTTRAILS__H

#include "max.h"

// defined in both resource.h and winuser.h - undef here
// to get rid of annoying compiler warning
#ifdef IDC_HELP
#undef IDC_HELP
#endif

#include <string>

#include "resource.h"

#include "iparamb2.h"
#include "iparamm2.h"
#include "istdplug.h"
#include "meshadj.h"

#include "ParticleState.h"
#include "ghosttrailsparams.h"

#include "FunPub.h"

// ----------------------------------------------------------------------------

extern TCHAR* GetString(int id);

extern HINSTANCE hInstance;

class GTWorkingValues;
class ITrailSource;
class IProgress;

// ----------------------------------------------------------------------------

// The parameter IDs (pb_xxx) and the rollup IDs are defined in ghosttrailsparams.h (GTParamIds), so that the Qt UI can use them too.
class GhostTrails : public Modifier, public GTInterface, public GTParamIds {
 public:
  enum GTMapType { eString = 0, eStretch };

  // Parameter block
  IParamBlock2* pblock;     // ref 0
  IParamBlock2* pblockBAD;  // ref 0
  static IObjParam* ip;     // Access to the interface

// From Animatable
#if MAX_RELEASE_R15
#if MAX_RELEASE_R24
  const TCHAR* GetObjectName(bool localized) const override;
#else
  const TCHAR* GetObjectName();
#endif
#else
  TCHAR* GetObjectName();
#endif

  virtual int RenderBegin(TimeValue t, ULONG flags);
  virtual int RenderEnd(TimeValue t);

  // From Modifier
  ChannelMask ChannelsUsed();
  ChannelMask ChannelsChanged();
  void ModifyObject(TimeValue t, ModContext& mc, ObjectState* os, INode* node);
  Class_ID InputType();
  Interval LocalValidity(TimeValue t);

  // From BaseObject
  BOOL ChangeTopology();

  CreateMouseCallBack* GetCreateMouseCallBack();
  void BeginEditParams(IObjParam* ip, ULONG flags, Animatable* prev);
  void EndEditParams(IObjParam* ip, ULONG flags, Animatable* next);

  Interval GetValidity(TimeValue t);

  // Automatic texture support
  BOOL HasUVW();
  void SetGenUVW(BOOL sw);

  // Loading/Saving
  IOResult Load(ILoad* iload);
  IOResult Save(ISave* isave);

  // From Animatable
  Class_ID ClassID();
  SClass_ID SuperClassID();
#if MAX_RELEASE_R24
  void GetClassName(MSTR& s, bool localized) const override;
#else
  void GetClassName(TSTR& s);
#endif

  RefTargetHandle Clone(RemapDir& remap);
#if MAX_RELEASE_R17
  virtual RefResult NotifyRefChanged(const Interval& changeInt,RefTargetHandle hTarget, PartID& partID, RefMessage message, BOOL propagate);
#else
  RefResult NotifyRefChanged(Interval changeInt, RefTargetHandle hTarget, PartID& partID, RefMessage message);
#endif

  int NumSubs();
#if MAX_RELEASE_R24
  TSTR SubAnimName(int i, BOOL isLocalized);
#else
  TSTR SubAnimName(int i);
#endif
  Animatable* SubAnim(int i);
  int NumRefs();
  RefTargetHandle GetReference(int i);
  void SetReference(int i, RefTargetHandle rtarg);

  int NumParamBlocks();
  IParamBlock2* GetParamBlock(int i);
  IParamBlock2* GetParamBlockByID(BlockID id);
  virtual void DeleteThis();

  // Gets the shape just below the modifier at the given time. inputState (the object state ModifyObject() has been called with) is used
  // instead of evaluating the stack below the modifier, if it is valid at that time. Evaluating the stack from inside ModifyObject()
  // can end up in ModifyObject() again.
  BOOL GetShapeAtTime(INode*, PolyShape&, TimeValue, int, ObjectState* inputState = nullptr);

  int ElimVStretch(GTWorkingValues& wv);  // new to Ghost Trails version 2.0
  double GetDistanceOverRange(
      INode* pNode, TimeValue start, TimeValue end,
      TimeValue step);  // new to Ghost Trails version 2.0

  // Constructor/Destructor
  GhostTrails();
  ~GhostTrails();
  INode* GetNode();

  std::vector<double> caElimVStretchCache;
  TCHAR _pchApplyTexFilename[MAX_PATH];

  // Is this modifier using the particle trails feature?
  BOOL IsParticleTrails();

  // Recalculate the ParticleSystemState for this modifier. The progress (may be null) is reported to the given IProgress.
  void RecalculateParticleTrails(IProgress* pProgress);

  // Is there particle animation (from the last regenerate or from the loaded scene) to snapshot?
  bool HasParticleTrails() const { return partState.numParticles() > 0; }

  // Figures about the stored particle data (iterates over all keys, so do not call it for every UI update)
  ParticleSystemState::Statistics GetParticleStatistics() const { return partState.getStatistics(); }

  // The type of the particle system the stored particle data comes from (only meaningful if there is data)
  ParticleSystemState::ParticleSystemType GetParticleSourceType() const { return partState.getSourceSystemType(); }

  // Is the assigned particle system a standard (legacy) one, i.e. neither Particle Flow nor tyFlow? Known as soon as the node is assigned.
  BOOL IsLegacyParticleSource();

  // Deletes the stored particle data
  void ClearParticleTrails();

  // Snapshot the particle trails to a spline
  void SnapToSpline();

  // Collects the particle flow event nodes of the chosen particle system (the candidates for the PFlow event list).
  void CollectPFEvents(Tab<INode*>& events);

  // Creates the material/maps for the "Effects" rollup and applies it to the node of this modifier.
  // texFilename is the texture path from the Effects rollup. Returns TRUE if an effect has been applied.
  BOOL ApplyEffects(HWND hParent, const TCHAR* texFilename);

  // Temporary table to hold particle flow events while rendering. See the
  // implementation of GhostTrails::RenderBegin() for why.
  Tab<INode*> flowEventStash;

  virtual void NotifyInputChanged(Interval changeInt, PartID partID,
                                  RefMessage message, ModContext* mc);

  // MaxScript stuff from FunPub.h
  FPInterface* GetInterface(Interface_ID id) {
    if (id == GT_FO_INTERFACE)
      return (GTInterface*)this;
    else
      return (FPInterface*)Modifier::GetInterface(id);
  }

  // Called from the MaxScript regenerate_particle_trails() method.
  virtual void RegenerateParticleTrails() {
    RecalculateParticleTrails(nullptr);
  }

  static BOOL isDebugLogging();
  static void setDebugLogging(BOOL isLogging);

 private:
  // These methods are called from ModifyObject() to do the
  // work of building the trail mesh.
  void buildMeshVertices(GTWorkingValues&);
  void buildMeshFaces(GTWorkingValues&);
  void calculateTrailTimes(GTWorkingValues&);
  void initializeWorkingValues(GTWorkingValues&);
  void buildMeshUVVertices(GTWorkingValues& wv);
  void buildMeshUVAgeVertices(GTWorkingValues& wv);

  Point3 getNextDifferentKeyPos(ITrailSource* pTrailSource, int nTrail,
                                std::vector<TimeValue>& levelTimes,
                                int currentIdx, int step);

  BOOL isSkippedTrail(int nTrail, GTWorkingValues& wv);

  Point3 getPosAtTime(TimeValue time, INode* node);

  // Holds the particle trails animation info (if any)
  ParticleSystemState partState;

  // Critical section to manage thread-safety
  CRITICAL_SECTION critSec;

  BOOL isRebuildingTrails;

  // TRUE while ModifyObject() is running. Evaluating the node from inside the evaluation (e.g. through the node notifications) would
  // call ModifyObject() again and again until the stack overflows, so a nested call is answered with a placeholder.
  BOOL inModifyObject;

  // Whether we're logging stuff to a log file.
  static BOOL debugLogging;

  // Keep track of whether we're in render mode or not.
  BOOL inRenderMode;
};

// ----------------------------------------------------------------------------

#define GHOSTTRAILS_CLASS_ID Class_ID(0x4e32e5b7, 0x668e2c09)

// ----------------------------------------------------------------------------

#endif  // __GHOSTTRAILS__H
