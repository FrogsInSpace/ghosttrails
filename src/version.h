// The one place for the plugin version. It is used by the UI (rollup and About dialog) and by the resource file (VersionInfo.rc, VERSIONINFO).
// Everything else is derived from the four numbers, so the version text is the same everywhere (e.g. "3.8.1.0").
#pragma once

#define GT_VERSION_MAJOR 3
#define GT_VERSION_MINOR 9
#define GT_VERSION_PATCH 0
#define GT_VERSION_BUILD 0

#define GT_STR_(x) #x
#define GT_STR(x) GT_STR_(x)

// For FILEVERSION / PRODUCTVERSION in the resource file
#define GHOSTTRAILS_VERSION_COMMAS GT_VERSION_MAJOR, GT_VERSION_MINOR, GT_VERSION_PATCH, GT_VERSION_BUILD

#define GHOSTTRAILS_VERSION_TEXT \
  GT_STR(GT_VERSION_MAJOR) "." GT_STR(GT_VERSION_MINOR) "." GT_STR(GT_VERSION_PATCH) "." GT_STR(GT_VERSION_BUILD)

// Edition and maintainer texts (rollout and About dialog)
#define GHOSTTRAILS_EDITION_TEXT "Open Source Edition"
#define GHOSTTRAILS_MAINTAINER "Josef 'spacefrog' Wienerroither"
#define GHOSTTRAILS_GITHUB_URL "https://github.com/FrogsInSpace/ghosttrails"
#define GHOSTTRAILS_DONATION_URL "https://buymeacoffee.com/frogsinspace"

// Link on the maintainer name and click target of the About banner (About dialog)
#define GHOSTTRAILS_MAINTAINER_URL "https://www.frogsinspace.at/?p=3533"
#define GHOSTTRAILS_BANNER_URL "https://www.ghosttrails.net"
#define GHOSTTRAILS_FORK_TEXT "Maintained, extended and provided by\n" GHOSTTRAILS_MAINTAINER

// First line of the rollup and of the About dialog, e.g. "GhostTrails 3.9.0.0, Open Source Edition"
#define GHOSTTRAILS_TITLE_TEXT "GhostTrails " GHOSTTRAILS_VERSION_TEXT ", " GHOSTTRAILS_EDITION_TEXT
