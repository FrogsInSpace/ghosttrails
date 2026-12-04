#include "GTDialogs.h"
#include "GTQtResources.h"
#include "version.h"
#include "resource.h"

#include <algorithm>

#include <QtCore/QEvent>
#include <QtCore/QUrl>
#include <QtGui/QCursor>
#include <QtGui/QDesktopServices>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QPushButton>

#include "Generated\ui_GTAboutDialog.h"
#include "Generated\ui_GTAddEventsDialog.h"

// ------------------------------------------------------------------------------------------------

GTAboutDialog::GTAboutDialog(QWidget* parent) : QDialog(parent), ui(new Ui::GTAboutDialog())
{
	ui->setupUi(this);

	// The banner is embedded in GhostTrails.rc (RCDATA, complete .bmp file)
	ui->bannerLabel->setPixmap(GTLoadPixmap(IDR_BANNER));
	ui->versionLabel->setText(QStringLiteral(GHOSTTRAILS_TITLE_TEXT));

	// Same texts as the rollup. The maintainer name is a link (no colors are set, the link color is up to Qt/3ds Max).
	ui->maintainerLabel->setTextFormat(Qt::RichText);
	ui->maintainerLabel->setOpenExternalLinks(true);
	ui->maintainerLabel->setText(GTMaintainerHtml());

	// A click on the banner opens a web page
	ui->bannerLabel->setCursor(Qt::PointingHandCursor);
	ui->bannerLabel->setToolTip(QStringLiteral(GHOSTTRAILS_BANNER_URL));
	ui->bannerLabel->installEventFilter(this);
}

bool GTAboutDialog::eventFilter(QObject* watched, QEvent* event)
{
	if (watched == ui->bannerLabel && event->type() == QEvent::MouseButtonRelease)
	{
		QDesktopServices::openUrl(QUrl(QStringLiteral(GHOSTTRAILS_BANNER_URL)));
		return true;
	}
	return QDialog::eventFilter(watched, event);
}

GTAboutDialog::~GTAboutDialog()
{
	delete ui;
}

// ------------------------------------------------------------------------------------------------

GTAddEventsDialog::GTAddEventsDialog(const QStringList& eventNames, QWidget* parent) : QDialog(parent), ui(new Ui::GTAddEventsDialog())
{
	ui->setupUi(this);

	ui->eventList->addItems(eventNames);
	ui->addButton->setEnabled(false);
}

GTAddEventsDialog::~GTAddEventsDialog()
{
	delete ui;
}

QList<int> GTAddEventsDialog::selectedIndices() const
{
	QList<int> result;
	const QList<QListWidgetItem*> items = ui->eventList->selectedItems();
	for (QListWidgetItem* item : items)
		result.append(ui->eventList->row(item));
	std::sort(result.begin(), result.end());
	return result;
}

void GTAddEventsDialog::on_eventList_itemSelectionChanged()
{
	ui->addButton->setEnabled(!ui->eventList->selectedItems().isEmpty());
}
