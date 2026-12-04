// Entry point of the Qt UI of the GhostTrails modifier.
// Intentionally free of Qt includes, so that GhostTrails.h does not need to see any Qt header.
#pragma once

class IParamBlock2;
class ReferenceMaker;

namespace MaxSDK
{
	class QMaxParamBlockWidget;
}

// Creates the rollup widget for the parameter map with the given ID (GTParams::GTRollupType). Ownership is passed to 3ds Max.
// Returns nullptr for an unknown map ID.
MaxSDK::QMaxParamBlockWidget* CreateGhostTrailsRollupWidget(ReferenceMaker& owner, IParamBlock2& paramBlock, int paramMapId);
