# GhostTrails

## Changes
This fork of the original GhostTrails repo uses a modified visualstudio project structure and includes the following changes
- the user interface is built with Qt (`.ui` files, `P_AUTO_UI_QT`) instead of Win32 dialogs; 3ds Max 2018 is the minimum supported version
- The Particle Trails rollout now features a "Clear" button and a stats display for stored particle data
- A new "Orient to Direction of Travel" option for Particle Flow and tyFlow particles
- Support for tyFlow particles has been added
- There is a donate button now available to support future development

## Previous Changes
- compatibility fixes for 3ds Max 2025-2027 SDKs
- usage of Visual Studio propertysheets
- 3ds Max SDK locations need to be defined using environment variables ( eg. ADSK_3DSMAX_SDK_2027 )

Those changes should make future adaptions and SDK updates easier

## Building The Plugin
- The Qt SDK version depends on the 3ds Max SDK version (`maxsdk\Qt\<version>`). The version per 3ds Max release is set in `propertysheets\QtSetup.props`.
- `moc` and `uic` are run from that Qt folder (`propertysheets\QtBuildSteps.props`), the generated files are written to `src\Generated`.
- The `ADSK_3DSMAX_SDK_20XX` environment variables must point to the `maxsdk` folder of the respective SDK. 


## Original text

This repository contains the source code for the venerable GhostTrails 3dsmax plugin that can be found on https://www.ghosttrails.net.
<br>This plugin was a closed-source, paid piece of software from ~2000 up until Feb 2024, at which point it became free and Open Source.

