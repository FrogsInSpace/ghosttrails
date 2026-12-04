#include "GTRollups.h"
#include "GTDialogs.h"
#include "GTQtResources.h"
#include "GhostTrails.h"
#include "GhostTrailsQtUI.h"
#include "DlgProgress.h"
#include "Logging.h"
#include "version.h"
#include "resource.h"

#include <iparamb2.h>

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

#include <QtCore/QEvent>
#include <QtCore/QFileInfo>
#include <QtCore/QLocale>
#include <QtCore/QSignalBlocker>
#include <QtCore/QRect>
#include <QtCore/QStringList>
#include <QtCore/QUrl>
#include <QtGui/QCursor>
#include <QtGui/QDesktopServices>
#include <QtGui/QIcon>
#include <QtWidgets/QButtonGroup>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>

#include "Generated\ui_GTMainRollup.h"
#include "Generated\ui_GTMeshRollup.h"
#include "Generated\ui_GTApplyRollup.h"
#include "Generated\ui_GTParticleRollup.h"

// ================================================================================================
// GTRollupBase
// ================================================================================================

GTRollupBase::GTRollupBase(ReferenceMaker& owner, IParamBlock2& paramBlock)
	: MaxSDK::QMaxParamBlockWidget(), _owner(&owner), _pblock(&paramBlock)
{
}

GTRollupBase::~GTRollupBase() = default;

void GTRollupBase::SetParamBlock(ReferenceMaker* owner, IParamBlock2* const paramBlock)
{
	_owner = owner;
	_pblock = paramBlock;

	if (_pblock != nullptr)
	{
		OnParamBlockChanged();
		RefreshState(GetCOREInterface()->GetTime());
	}
}

void GTRollupBase::UpdateUI(const TimeValue t)
{
	if (_pblock != nullptr)
		RefreshState(t);
}

void GTRollupBase::UpdateParameterUI(const TimeValue t, const ParamID paramId, const int /*tabIndex*/)
{
	if (_pblock != nullptr)
		RefreshState(t);

	// The particle node and the PFlow event list do not change the trail mesh. A particle system sends change messages all the time (they reach
	// here as changes of pb_particle_node), so a redraw for them would evaluate the particle system again, which sends more messages, and so on.
	if (paramId == GhostTrails::pb_particle_node || paramId == GhostTrails::pb_pfeventlist)
		return;

	if (!_redrawTimer.isActive())
		_redrawTimer.start();
}

GhostTrails* GTRollupBase::Modifier() const
{
	if (_owner != nullptr && _owner->ClassID() == GHOSTTRAILS_CLASS_ID)
		return static_cast<GhostTrails*>(_owner);
	return nullptr;
}

void GTRollupBase::BindName(QObject* widget, ParamID id)
{
	if (_pblock == nullptr)
		return;

	ParamBlockDesc2* desc = _pblock->GetDesc();
	if (desc != nullptr)
		widget->setObjectName(QString::fromWCharArray(desc->GetParamDef(id).int_name));
}

template <class SpinBox>
void GTRollupBase::TrackSpinner(SpinBox* spinner)
{
	// While a spinner is dragged the redraws are interactive, at the end of the drag one final redraw is done (same as the Win32 spinners)
	connect(spinner, &SpinBox::interactiveChanged, this, [this](bool interactive, bool /*userCancelled*/)
	{
		_interactive = interactive;
		if (!interactive)
		{
			_redrawTimer.stop();
			Interface* ip = GetCOREInterface();
			ip->RedrawViews(ip->GetTime(), REDRAW_END);
		}
	});
}

void GTRollupBase::InitSpinners()
{
	// A single shot timer with zero interval fires, when the event queue is drained, so all the pending mouse move events of a spinner
	// drag are processed (only setting the parameter values) before the viewports are redrawn once.
	_redrawTimer.setSingleShot(true);
	_redrawTimer.setInterval(0);
	connect(&_redrawTimer, &QTimer::timeout, this, [this]()
	{
		Interface* ip = GetCOREInterface();
		ip->RedrawViews(ip->GetTime(), _interactive ? REDRAW_INTERACTIVE : REDRAW_NORMAL);
	});

	const QList<MaxSDK::QmaxDoubleSpinBox*> doubleSpinners = findChildren<MaxSDK::QmaxDoubleSpinBox*>();
	const QList<MaxSDK::QmaxSpinBox*> intSpinners = findChildren<MaxSDK::QmaxSpinBox*>();

	QList<double> doubleSteps;
	for (MaxSDK::QmaxDoubleSpinBox* spinner : doubleSpinners)
	{
		TrackSpinner(spinner);
		doubleSteps.append(spinner->singleStep());
	}

	QList<int> intSteps;
	for (MaxSDK::QmaxSpinBox* spinner : intSpinners)
	{
		TrackSpinner(spinner);
		intSteps.append(spinner->singleStep());
	}

	// The paramblock binding sets the step of every spinner to its default scale (0.1), which overrides the single steps set in the .ui.
	// The steps from the .ui are remembered here and restored after the binding, which has been done when control returns to the event loop.
	QTimer::singleShot(0, this, [doubleSpinners, doubleSteps, intSpinners, intSteps]()
	{
		for (int i = 0; i < doubleSpinners.size(); ++i)
			doubleSpinners[i]->setSingleStep(doubleSteps[i]);
		for (int i = 0; i < intSpinners.size(); ++i)
			intSpinners[i]->setSingleStep(intSteps[i]);
	});
}

// ================================================================================================
// GTMainRollup
// ================================================================================================

GTMainRollup::GTMainRollup(ReferenceMaker& owner, IParamBlock2& paramBlock) : GTRollupBase(owner, paramBlock), ui(new Ui::GTMainRollup())
{
	ui->setupUi(this);

	ui->titleLabel->setText(QStringLiteral(GHOSTTRAILS_TITLE_TEXT));

	// The maintainer name is a link (no colors are set, the link color is up to Qt/3ds Max)
	ui->maintainerLabel->setTextFormat(Qt::RichText);
	ui->maintainerLabel->setOpenExternalLinks(true);
	ui->maintainerLabel->setText(GTMaintainerHtml());

	// The GitHub logo is embedded in GhostTrails.rc as a custom resource of type PNG
	_githubPixmap = GTLoadPixmap(IDB_PNG1, L"PNG");
	UpdateGithubIcon();
	ui->githubButton->setToolTip(QStringLiteral(GHOSTTRAILS_GITHUB_URL));

	// The donation image is colored (not tinted). It is scaled to the height of the GitHub logo, its width follows from the aspect ratio.
	const QPixmap donationPixmap = GTLoadPixmap(IDB_PNG2, L"PNG");
	if (!donationPixmap.isNull())
	{
		const int iconHeight = ui->donationButton->iconSize().height();
		ui->donationButton->setIcon(QIcon(donationPixmap));
		ui->donationButton->setIconSize(QSize(std::max(1, donationPixmap.width() * iconHeight / std::max(1, donationPixmap.height())), iconHeight));
	}
	ui->donationButton->setToolTip(QStringLiteral(GHOSTTRAILS_DONATION_URL));
	ui->loggingCheck->setChecked(GhostTrails::isDebugLogging() != FALSE);

	// The logging option is only offered in Hybrid and Debug builds (GT_SHOW_LOG_OPTION is defined for those in the project file)
#if !defined(GT_SHOW_LOG_OPTION) && !defined(_DEBUG)
	ui->loggingCheck->hide();
#endif

	// The values of the radio buttons are the values of the parameter (0 = moving, 1 = anchored)
	ui->typeGroup->setId(ui->movingRadio, 0);
	ui->typeGroup->setId(ui->anchoredRadio, 1);

	// Start and end frame are ticks in the parameter block, the spinners show frames
	const int maxFrames = 100000000 / std::max(1, GetTicksPerFrame());
	ui->startFrameSpin->setRange(0, maxFrames);
	ui->endFrameSpin->setRange(0, maxFrames);

	connect(ui->startFrameSpin, static_cast<void (QSpinBox::*)(int)>(&QSpinBox::valueChanged), this, [this](int frames)
	{
		SetFrameParam(GhostTrails::pb_startframe, frames);
	});
	connect(ui->endFrameSpin, static_cast<void (QSpinBox::*)(int)>(&QSpinBox::valueChanged), this, [this](int frames)
	{
		SetFrameParam(GhostTrails::pb_endframe, frames);
	});
	connect(ui->startFrameSpin, &MaxSDK::QmaxSpinBox::interactiveChanged, this, &GTMainRollup::FrameSpinInteractiveChanged);
	connect(ui->endFrameSpin, &MaxSDK::QmaxSpinBox::interactiveChanged, this, &GTMainRollup::FrameSpinInteractiveChanged);

	InitSpinners();

	// 3ds Max connects a widget to a parameter, if the object name of the widget is the internal name of the parameter.
	BindName(ui->typeGroup, GhostTrails::pb_type);
	BindName(ui->framesSpin, GhostTrails::pb_frames);
	BindName(ui->useRangeCheck, GhostTrails::pb_userange);

	RefreshState(GetCOREInterface()->GetTime());
}

GTMainRollup::~GTMainRollup()
{
	delete ui;
}

void GTMainRollup::SetFrameParam(ParamID id, int frames)
{
	if (_updating || _pblock == nullptr)
		return;

	// A drag of the spinner is a single undo step, a typed value or a click on an arrow is one on its own
	const bool ownHold = !_dragging;
	if (ownHold)
		theHold.Begin();

	_pblock->SetValue(id, GetCOREInterface()->GetTime(), frames * GetTicksPerFrame());

	if (ownHold)
		theHold.Accept(GetString(id == GhostTrails::pb_startframe ? IDS_STARTFRAME_SPIN : IDS_ENDFRAME_SPIN));
}

void GTMainRollup::FrameSpinInteractiveChanged(bool interactive, bool userCancelled)
{
	if (interactive)
	{
		if (!_dragging)
		{
			theHold.Begin();
			_dragging = true;
		}
	}
	else if (_dragging)
	{
		_dragging = false;
		if (userCancelled)
			theHold.Cancel();
		else
			theHold.Accept(GetString(IDS_STARTFRAME_SPIN));
	}
}

void GTMainRollup::RefreshState(TimeValue t)
{
	if (_pblock == nullptr)
		return;

	int type = 0;
	BOOL useRange = FALSE;
	_pblock->GetValue(GhostTrails::pb_type, t, type, FOREVER);
	_pblock->GetValue(GhostTrails::pb_userange, t, useRange, FOREVER);

	const bool anchored = (type != 0);
	const bool rangeEnabled = anchored && useRange;

	ui->framesLabel->setEnabled(!anchored);
	ui->framesSpin->setEnabled(!anchored);
	ui->useRangeCheck->setEnabled(anchored);
	ui->startFrameLabel->setEnabled(rangeEnabled);
	ui->startFrameSpin->setEnabled(rangeEnabled);
	ui->endFrameLabel->setEnabled(rangeEnabled);
	ui->endFrameSpin->setEnabled(rangeEnabled);

	// Show the range, even if disabled
	int startTicks = 0;
	int endTicks = 0;
	_pblock->GetValue(GhostTrails::pb_startframe, t, startTicks, FOREVER);
	_pblock->GetValue(GhostTrails::pb_endframe, t, endTicks, FOREVER);

	const int ticksPerFrame = std::max(1, GetTicksPerFrame());
	_updating = true;
	if (ui->startFrameSpin->value() != startTicks / ticksPerFrame)
		ui->startFrameSpin->setValue(startTicks / ticksPerFrame);
	if (ui->endFrameSpin->value() != endTicks / ticksPerFrame)
		ui->endFrameSpin->setValue(endTicks / ticksPerFrame);
	_updating = false;

	// A moving trail never uses the range. The parameter is reset like the Win32 rollup did. It is written later, because the parameter
	// block must not be changed while the UI is being updated for a change of it.
	if (!anchored && useRange)
	{
		QTimer::singleShot(0, this, [this]()
		{
			if (_pblock == nullptr)
				return;
			int type = 0;
			_pblock->GetValue(GhostTrails::pb_type, 0, type, FOREVER);
			if (type == 0)
				_pblock->SetValue(GhostTrails::pb_userange, 0, FALSE);
		});
	}
}

void GTMainRollup::UpdateGithubIcon()
{
	const bool darkTheme = palette().color(QPalette::Window).lightness() < 128;
	ui->githubButton->setIcon(QIcon(GTTintPixmap(_githubPixmap, darkTheme ? Qt::white : Qt::black)));
}

void GTMainRollup::changeEvent(QEvent* event)
{
	GTRollupBase::changeEvent(event);

	if (event->type() == QEvent::PaletteChange)
		UpdateGithubIcon();
}

void GTMainRollup::on_githubButton_clicked()
{
	QDesktopServices::openUrl(QUrl(QStringLiteral(GHOSTTRAILS_GITHUB_URL)));
}

void GTMainRollup::on_donationButton_clicked()
{
	QDesktopServices::openUrl(QUrl(QStringLiteral(GHOSTTRAILS_DONATION_URL)));
}

void GTMainRollup::on_aboutButton_clicked()
{
	GTAboutDialog dialog(window());
	dialog.exec();
}

void GTMainRollup::on_loggingCheck_clicked(bool checked)
{
	if (checked)
	{
		QMessageBox::information(this, QStringLiteral("Logging Enabled!"), QStringLiteral("Logging to \"My Documents\\GT.log\""));
		GhostTrails::setDebugLogging(TRUE);
	}
	else
	{
		CloseLogFile();
		GhostTrails::setDebugLogging(FALSE);
	}
}

// ================================================================================================
// GTMeshRollup
// ================================================================================================

GTMeshRollup::GTMeshRollup(ReferenceMaker& owner, IParamBlock2& paramBlock) : GTRollupBase(owner, paramBlock), ui(new Ui::GTMeshRollup())
{
	ui->setupUi(this);

	// The values of the radio buttons are the values of the parameter (GhostTrails::eString, GhostTrails::eStretch)
	ui->mapTypeGroup->setId(ui->stringRadio, GhostTrails::eString);
	ui->mapTypeGroup->setId(ui->stretchRadio, GhostTrails::eStretch);

	InitSpinners();

	BindName(ui->segsPerFrameSpin, GhostTrails::pb_segsperframe);
	BindName(ui->segsRenderCheck, GhostTrails::pb_segsperframe_render_on);
	BindName(ui->segsRenderSpin, GhostTrails::pb_segsperframe_render);
	BindName(ui->splineStepsSpin, GhostTrails::pb_splinesteps);
	BindName(ui->stepsRenderCheck, GhostTrails::pb_splinesteps_render_on);
	BindName(ui->stepsRenderSpin, GhostTrails::pb_splinesteps_render);
	BindName(ui->flipNormalsCheck, GhostTrails::pb_flipnormals);
	BindName(ui->smoothCheck, GhostTrails::pb_smooth);
	BindName(ui->generateMapCheck, GhostTrails::pb_generate_map);
	BindName(ui->generateAgeMapCheck, GhostTrails::pb_generate_age_map);
	BindName(ui->mapTypeGroup, GhostTrails::pb_maptype);
	BindName(ui->uRepeatSpin, GhostTrails::pb_urepeat);
	BindName(ui->numMtlsSpin, GhostTrails::pb_nummtls);

	RefreshState(GetCOREInterface()->GetTime());
}

GTMeshRollup::~GTMeshRollup()
{
	delete ui;
}

void GTMeshRollup::RefreshState(TimeValue t)
{
	if (_pblock == nullptr)
		return;

	// The render values are only used, if their checkbox is on
	BOOL segsRender = FALSE;
	BOOL stepsRender = FALSE;
	_pblock->GetValue(GhostTrails::pb_segsperframe_render_on, t, segsRender, FOREVER);
	_pblock->GetValue(GhostTrails::pb_splinesteps_render_on, t, stepsRender, FOREVER);

	ui->segsRenderSpin->setEnabled(segsRender != FALSE);
	ui->stepsRenderSpin->setEnabled(stepsRender != FALSE);

	// The mapping type only applies to the mapping coordinates of channel 1. U Repeat is also used by the age map (channel 2), which is
	// generated independently of the mapping coordinates, so it stays enabled as long as one of the two is on.
	BOOL generateMap = TRUE;
	BOOL generateAgeMap = FALSE;
	_pblock->GetValue(GhostTrails::pb_generate_map, t, generateMap, FOREVER);
	_pblock->GetValue(GhostTrails::pb_generate_age_map, t, generateAgeMap, FOREVER);

	ui->stringRadio->setEnabled(generateMap != FALSE);
	ui->stretchRadio->setEnabled(generateMap != FALSE);
	ui->uRepeatLabel->setEnabled(generateMap != FALSE || generateAgeMap != FALSE);
	ui->uRepeatSpin->setEnabled(generateMap != FALSE || generateAgeMap != FALSE);
}

// ================================================================================================
// GTApplyRollup
// ================================================================================================

GTApplyRollup::GTApplyRollup(ReferenceMaker& owner, IParamBlock2& paramBlock) : GTRollupBase(owner, paramBlock), ui(new Ui::GTApplyRollup())
{
	ui->setupUi(this);

	InitSpinners();

	BindName(ui->applyTexCheck, GhostTrails::pb_apply_tex_b);
	BindName(ui->vRepeatSpin, GhostTrails::pb_apply_tex_vrepeat);
	BindName(ui->applyFadeCheck, GhostTrails::pb_apply_fade_b);
	BindName(ui->fadeMidpointSpin, GhostTrails::pb_apply_fade_mp);

	LoadTexturePath();
	RefreshState(GetCOREInterface()->GetTime());
}

GTApplyRollup::~GTApplyRollup()
{
	delete ui;
}

void GTApplyRollup::LoadTexturePath()
{
	GhostTrails* modifier = Modifier();

	const QSignalBlocker blocker(ui->texEdit);
	ui->texEdit->setText(modifier != nullptr ? QString::fromWCharArray(modifier->_pchApplyTexFilename) : QString());

	const QString fileName = QFileInfo(ui->texEdit->text()).fileName();
	ui->texNameLabel->setText(fileName.isEmpty() ? QStringLiteral("Not selected") : fileName);
}

void GTApplyRollup::OnParamBlockChanged()
{
	LoadTexturePath();
}

void GTApplyRollup::RefreshState(TimeValue t)
{
	if (_pblock == nullptr)
		return;

	BOOL tex = FALSE;
	BOOL fade = FALSE;
	_pblock->GetValue(GhostTrails::pb_apply_tex_b, t, tex, FOREVER);
	_pblock->GetValue(GhostTrails::pb_apply_fade_b, t, fade, FOREVER);

	ui->texNameLabel->setEnabled(tex != FALSE);
	ui->texEdit->setEnabled(tex != FALSE);
	ui->texBrowseButton->setEnabled(tex != FALSE);
	ui->vRepeatLabel->setEnabled(tex != FALSE);
	ui->vRepeatSpin->setEnabled(tex != FALSE);
	ui->fadeMidpointLabel->setEnabled(fade != FALSE);
	ui->fadeMidpointSpin->setEnabled(fade != FALSE);
	ui->applyButton->setEnabled(tex != FALSE || fade != FALSE);
}

void GTApplyRollup::on_texEdit_textChanged(const QString& text)
{
	// The path is not a parameter, it is kept in the modifier (as before)
	GhostTrails* modifier = Modifier();
	if (modifier != nullptr)
		_tcsncpy_s(modifier->_pchApplyTexFilename, MAX_PATH, text.toStdWString().c_str(), _TRUNCATE);

	const QString fileName = QFileInfo(text).fileName();
	ui->texNameLabel->setText(fileName.isEmpty() ? QStringLiteral("Not selected") : fileName);
}

void GTApplyRollup::on_texBrowseButton_clicked()
{
	BitmapInfo bi;
	if (TheManager->SelectFileInput(&bi, GetCOREInterface()->GetMAXHWnd(), _T("GhostTrails")) == FALSE)
		return;

	ui->texEdit->setText(QString::fromWCharArray(bi.Name()));
}

void GTApplyRollup::on_applyButton_clicked()
{
	// Create a material for generating a specific effect, and apply it to this modifier node
	GhostTrails* modifier = Modifier();
	if (modifier == nullptr)
		return;

	const std::wstring path = ui->texEdit->text().toStdWString();
	modifier->ApplyEffects(GetCOREInterface()->GetMAXHWnd(), path.c_str());
}

// ================================================================================================
// GTParticleRollup
// ================================================================================================

GTParticleRollup::GTParticleRollup(ReferenceMaker& owner, IParamBlock2& paramBlock)
	: GTRollupBase(owner, paramBlock), ui(new Ui::GTParticleRollup())
{
	ui->setupUi(this);

	InitSpinners();

	BindName(ui->particleTrailsCheck, GhostTrails::pb_particle_trails_b);
	BindName(ui->particleNodeButton, GhostTrails::pb_particle_node);
	BindName(ui->useAllEventsCheck, GhostTrails::pb_useallpf);
	BindName(ui->startPartSpin, GhostTrails::pb_startpart);
	BindName(ui->skipPartSpin, GhostTrails::pb_skippart);
	BindName(ui->usePFlowMtlIdsCheck, GhostTrails::pb_use_pflow_mtlids);
	BindName(ui->followPathCheck, GhostTrails::pb_follow_path);

	RefreshState(GetCOREInterface()->GetTime());
	UpdateStatistics();
}

GTParticleRollup::~GTParticleRollup()
{
	delete ui;
}

void GTParticleRollup::RefreshState(TimeValue t)
{
	if (_pblock == nullptr)
		return;

	BOOL particles = FALSE;
	BOOL useAll = TRUE;
	_pblock->GetValue(GhostTrails::pb_particle_trails_b, t, particles, FOREVER);
	_pblock->GetValue(GhostTrails::pb_useallpf, t, useAll, FOREVER);

	ui->particleNodeButton->setEnabled(particles != FALSE);
	ui->regenerateButton->setEnabled(particles != FALSE);
	_particlesOn = (particles != FALSE);
	UpdateDataButtons();
	ui->eventsGroup->setEnabled(particles != FALSE);
	ui->particleGroup->setEnabled(particles != FALSE);
	ui->useAllEventsCheck->setEnabled(particles != FALSE);

	_eventsEnabled = (particles != FALSE && useAll == FALSE);
	ui->eventList->setEnabled(_eventsEnabled);
	ui->addEventsButton->setEnabled(_eventsEnabled);

	RefreshEventList();
	UpdateEventButtons();
}

void GTParticleRollup::RefreshEventList()
{
	QStringList names;
	const int count = _pblock->Count(GhostTrails::pb_pfeventlist);
	for (int i = 0; i < count; ++i)
	{
		INode* node = nullptr;
		_pblock->GetValue(GhostTrails::pb_pfeventlist, 0, node, FOREVER, i);
		names.append(node != nullptr ? QString::fromWCharArray(node->GetName()) : QStringLiteral("<deleted>"));
	}

	// The list mirrors the parameter (row = index), it is only rebuilt when something changed, to keep the selection
	bool same = (ui->eventList->count() == names.size());
	for (int i = 0; same && i < names.size(); ++i)
		same = (ui->eventList->item(i)->text() == names[i]);

	if (!same)
	{
		ui->eventList->clear();
		ui->eventList->addItems(names);
	}
}

void GTParticleRollup::OnParamBlockChanged()
{
	UpdateStatistics();
}

void GTParticleRollup::UpdateDataButtons()
{
	GhostTrails* modifier = Modifier();
	const bool hasData = (modifier != nullptr && modifier->HasParticleTrails());

	// The group is only enabled, if something in it is usable: Regenerate (particle trails on) or Clear and the statistics (stored data)
	ui->trailsGroup->setEnabled(_particlesOn || hasData);

	ui->snapshotButton->setEnabled(_particlesOn && hasData);

	// The stored data can be deleted, even if the particle trails are switched off (it is saved with the scene anyway)
	ui->clearButton->setEnabled(hasData);

	// The orientation option only matters for sources with a particle orientation (Particle Flow, tyFlow). The shapes of standard (legacy)
	// particle systems always follow the path. A legacy system is known as soon as it is assigned: the option is disabled then (the stored
	// value is not touched). Otherwise it needs stored data of a source with a particle orientation.
	const bool legacySource = (modifier != nullptr && modifier->IsLegacyParticleSource());
	ui->followPathCheck->setEnabled(!legacySource && hasData && modifier->GetParticleSourceType() == ParticleSystemState::PS_PARTICLEFLOW);

	// Only the enabled state is changed. The stored parameter value is left alone, so assigning a legacy source never modifies the scene data.
}

static QString FormatBytes(unsigned long long bytes)
{
	const double kb = 1024.0;
	const double mb = kb * 1024.0;
	const double gb = mb * 1024.0;
	const double value = static_cast<double>(bytes);

	if (value >= gb)
		return QString::number(value / gb, 'f', 1) + QStringLiteral(" GB");
	if (value >= mb)
		return QString::number(value / mb, 'f', 1) + QStringLiteral(" MB");
	if (value >= kb)
		return QString::number(value / kb, 'f', 1) + QStringLiteral(" KB");
	return QString::number(bytes) + QStringLiteral(" bytes");
}

void GTParticleRollup::UpdateStatistics()
{
	UpdateDataButtons();

	GhostTrails* modifier = Modifier();
	if (modifier == nullptr || !modifier->HasParticleTrails())
	{
		ui->statsLabel->setText(QStringLiteral("No particle data"));
		ui->statsLabel->setToolTip(QString());
		return;
	}

	const ParticleSystemState::Statistics stats = modifier->GetParticleStatistics();
	const QLocale locale;
	const int ticksPerFrame = std::max(1, GetTicksPerFrame());

	QString text = locale.toString(stats.numPaths) + QStringLiteral(" paths (") + locale.toString(stats.numTrailPaths)
		+ QStringLiteral(" with trail), ") + locale.toString(stats.numKeys) + QStringLiteral(" keys");
	if (stats.numKeys > 0)
	{
		text += QStringLiteral("\nFrames ") + locale.toString(stats.firstBirth / ticksPerFrame) + QStringLiteral(" - ")
			+ locale.toString(stats.lastDeath / ticksPerFrame) + QStringLiteral(", longest life ")
			+ locale.toString(stats.maxLifeTime / ticksPerFrame) + QStringLiteral(" frames");
	}
	text += QStringLiteral("\n~") + FormatBytes(stats.sceneBytes) + QStringLiteral(" in the scene file");
	ui->statsLabel->setText(text);

	const double averageKeys = (stats.numPaths > 0) ? static_cast<double>(stats.numKeys) / stats.numPaths : 0.0;
	ui->statsLabel->setToolTip(
		QStringLiteral("Source: ")
		+ (stats.sourceType == ParticleSystemState::PS_PARTICLEFLOW ? QStringLiteral("Particle Flow") : QStringLiteral("standard particle system"))
		+ QStringLiteral("\nKeys per path: ") + QString::number(averageKeys, 'f', 1) + QStringLiteral(" on average, ")
		+ locale.toString(stats.maxKeysPerPath) + QStringLiteral(" at most")
		+ QStringLiteral("\nMemory: ~") + FormatBytes(stats.memoryBytes)
		+ QStringLiteral("\nThe data is saved with the scene. Paths without a trail have fewer than two keys."));
}

void GTParticleRollup::UpdateEventButtons()
{
	ui->removeEventsButton->setEnabled(_eventsEnabled && !ui->eventList->selectedItems().isEmpty());
}

void GTParticleRollup::on_eventList_itemSelectionChanged()
{
	UpdateEventButtons();
}

void GTParticleRollup::on_regenerateButton_clicked()
{
	// Ignore the click that cancelled the previous generation (queued while the UI thread was blocked, delivered after it ended)
	if (_regenerateFinished.isValid() && _regenerateFinished.elapsed() < 400)
		return;

	GhostTrails* modifier = Modifier();
	if (modifier == nullptr || !modifier->IsParticleTrails())
		return;

	// The progress is shown in the text of the button. The generation blocks the UI thread (no events are processed, so nothing can re-enter
	// while the particle system is evaluated), so the cancel request is polled: Esc, or a click on the button.
	QPushButton* button = ui->regenerateButton;
	const QString text = button->text();

	ButtonProgress progress(
		[button](int percent)
		{
			button->setText(QStringLiteral("Cancel (%1%)").arg(percent));
			button->repaint();
		},
		[button, text]()
		{
			button->setText(text);
			button->repaint();
		},
		[button]()
		{
			// Esc, if 3ds Max is the active application
			if ((GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0)
			{
				DWORD processId = 0;
				GetWindowThreadProcessId(GetForegroundWindow(), &processId);
				if (processId == GetCurrentProcessId())
					return true;
			}

			// A new click on the button (the click that started the generation has been released already)
			if ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0)
			{
				const QRect buttonRect(button->mapToGlobal(QPoint(0, 0)), button->size());
				if (buttonRect.contains(QCursor::pos()))
					return true;
			}
			return false;
		});

	modifier->RecalculateParticleTrails(&progress);

	button->setText(text);
	_regenerateFinished.start();

	// New data, or none after a cancel
	UpdateStatistics();
}

void GTParticleRollup::on_snapshotButton_clicked()
{
	GhostTrails* modifier = Modifier();
	if (modifier != nullptr && modifier->IsParticleTrails())
		modifier->SnapToSpline();
}

void GTParticleRollup::on_clearButton_clicked()
{
	GhostTrails* modifier = Modifier();
	if (modifier == nullptr || !modifier->HasParticleTrails())
		return;

	const QMessageBox::StandardButton answer = QMessageBox::question(this, QStringLiteral("GhostTrails"),
		QStringLiteral("Delete the stored particle data?\nThe trails need a new Regenerate to be built again."));
	if (answer != QMessageBox::Yes)
		return;

	modifier->ClearParticleTrails();
	UpdateStatistics();
}

void GTParticleRollup::on_addEventsButton_clicked()
{
	GhostTrails* modifier = Modifier();
	if (modifier == nullptr || _pblock == nullptr)
		return;

	// The events of the particle system, that are not in the list yet
	Tab<INode*> events;
	modifier->CollectPFEvents(events);

	std::vector<INode*> available;
	QStringList names;
	const int count = _pblock->Count(GhostTrails::pb_pfeventlist);
	for (int i = 0; i < events.Count(); ++i)
	{
		bool inList = false;
		for (int j = 0; j < count && !inList; ++j)
		{
			INode* listed = nullptr;
			_pblock->GetValue(GhostTrails::pb_pfeventlist, 0, listed, FOREVER, j);
			inList = (listed == events[i]);
		}
		if (!inList && events[i] != nullptr)
		{
			available.push_back(events[i]);
			names.append(QString::fromWCharArray(events[i]->GetName()));
		}
	}

	if (available.empty())
	{
		QMessageBox::information(this, QStringLiteral("GhostTrails"), QStringLiteral("There are no more particle flow events to add."));
		return;
	}

	GTAddEventsDialog dialog(names, window());
	if (dialog.exec() != QDialog::Accepted)
		return;

	const QList<int> selected = dialog.selectedIndices();
	if (selected.isEmpty())
		return;

	theHold.Begin();
	for (int index : selected)
	{
		INode* node = available[static_cast<size_t>(index)];
		_pblock->Append(GhostTrails::pb_pfeventlist, 1, &node);
	}
	theHold.Accept(GetString(IDS_ADDEVENTS));

	RefreshEventList();
	UpdateEventButtons();
}

void GTParticleRollup::on_removeEventsButton_clicked()
{
	if (_pblock == nullptr)
		return;

	QList<int> rows;
	const QList<QListWidgetItem*> items = ui->eventList->selectedItems();
	for (QListWidgetItem* item : items)
		rows.append(ui->eventList->row(item));
	if (rows.isEmpty())
		return;

	// Highest index first, so the remaining indices stay valid
	std::sort(rows.begin(), rows.end(), std::greater<int>());

	theHold.Begin();
	for (int row : rows)
		_pblock->Delete(GhostTrails::pb_pfeventlist, row, 1);
	theHold.Accept(GetString(IDS_REMOVEEVENTS));

	RefreshEventList();
	UpdateEventButtons();
}

// ================================================================================================

MaxSDK::QMaxParamBlockWidget* CreateGhostTrailsRollupWidget(ReferenceMaker& owner, IParamBlock2& paramBlock, int paramMapId)
{
	switch (paramMapId)
	{
	case GTParamIds::ghosttrails_map_main:
		return new GTMainRollup(owner, paramBlock);
	case GTParamIds::ghosttrails_map_meshparams:
		return new GTMeshRollup(owner, paramBlock);
	case GTParamIds::ghosttrails_map_apply:
		return new GTApplyRollup(owner, paramBlock);
	case GTParamIds::ghosttrails_particle:
		return new GTParticleRollup(owner, paramBlock);
	default:
		return nullptr;
	}
}
