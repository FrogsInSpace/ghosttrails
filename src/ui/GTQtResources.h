// Helper to load the images embedded in GhostTrails.rc into Qt pixmaps.
// The resource type is either RT_RCDATA (default) or a custom type. The image format is detected from the data (.bmp, .png, ...).
#pragma once

#include <windows.h>
#include <QtCore/QString>
#include <QtGui/QColor>
#include <QtGui/QPainter>
#include <QtGui/QPixmap>

#include "version.h"

extern HINSTANCE hInstance;

// Rich text (for a QLabel with Qt::RichText) of the maintainer note, built from the macros in version.h: the text up to the maintainer name,
// then the maintainer name as a link on a new line, e.g. "Maintained and provided by<br/><a href=...>Name</a>"
inline QString GTMaintainerHtml()
{
	const QString maintainer = QString::fromUtf8(GHOSTTRAILS_MAINTAINER).toHtmlEscaped();
	QString html = QString::fromUtf8(GHOSTTRAILS_FORK_TEXT).toHtmlEscaped();
	html.replace(maintainer, QStringLiteral("<br/><a href=\"" GHOSTTRAILS_MAINTAINER_URL "\">") + maintainer + QStringLiteral("</a>"));
	return html;
}

inline QPixmap GTLoadPixmap(int resourceId, LPCWSTR resourceType = RT_RCDATA)
{
	QPixmap pixmap;

	HRSRC res = FindResourceW(hInstance, MAKEINTRESOURCEW(resourceId), resourceType);
	if (res == nullptr)
		return pixmap;

	HGLOBAL handle = LoadResource(hInstance, res);
	const void* data = (handle != nullptr) ? LockResource(handle) : nullptr;
	const DWORD size = SizeofResource(hInstance, res);

	if (data != nullptr && size > 0)
		pixmap.loadFromData(static_cast<const uchar*>(data), static_cast<uint>(size));

	return pixmap;
}

// Returns a copy of the pixmap with all visible pixels set to the given color. The alpha channel is kept, so edges stay antialiased.
inline QPixmap GTTintPixmap(const QPixmap& source, const QColor& color)
{
	QPixmap tinted(source);
	if (tinted.isNull())
		return tinted;

	QPainter painter(&tinted);
	painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
	painter.fillRect(tinted.rect(), color);
	painter.end();

	return tinted;
}
