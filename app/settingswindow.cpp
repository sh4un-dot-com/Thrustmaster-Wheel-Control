// SPDX-License-Identifier: GPL-3.0-only

#include "settingswindow.h"
#include "appearance.h"

#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QSlider>
#include <QSpinBox>
#include <QStyle>
#include <QStyleOptionSlider>
#include <QTabWidget>
#include <QTextBrowser>
#include <QThread>
#include <QTimer>

class WheelOperation : public QThread {
public:
    WheelOperation(const WheelDevice &device, const WheelSettings *draft, QObject *parent)
        : QThread(parent), wheel(device), applying(draft != 0)
    {
        if (applying)
            settings = *draft;
    }

    WheelDevice wheel;
    bool applying;
    bool succeeded;
    WheelSettings settings;
    QString error;

protected:
    void run()
    {
        succeeded = applying ? wheel.apply(settings, error) : wheel.read(settings, error);
    }
};

namespace {
class SettingSlider : public QSlider {
public:
    explicit SettingSlider(QWidget *parent) : QSlider(Qt::Horizontal, parent) {}

protected:
    void paintEvent(QPaintEvent *)
    {
        QStyleOptionSlider option;
        initStyleOption(&option);
        const QRect handle = style()->subControlRect(QStyle::CC_Slider, &option, QStyle::SC_SliderHandle, this);
        const QRect groove = style()->subControlRect(QStyle::CC_Slider, &option, QStyle::SC_SliderGroove, this);
        const qreal left = qMin(groove.left() + handle.width() / 2, handle.center().x());
        const qreal right = qMax(groove.right() - handle.width() / 2, handle.center().x());
        const qreal y = rect().center().y() + 0.5;
        const QPointF thumb(handle.center().x(), y);
        const QColor track = palette().color(QPalette::Mid);
        const QColor accent = isEnabled() ? palette().color(QPalette::Link) : track;

        QPainter paint(this);
        paint.setRenderHint(QPainter::Antialiasing);
        paint.setPen(QPen(track, 4, Qt::SolidLine, Qt::RoundCap));
        paint.drawLine(QPointF(left, y), QPointF(right, y));
        if (isEnabled()) {
            paint.setPen(QPen(accent, 4, Qt::SolidLine, Qt::RoundCap));
            paint.drawLine(QPointF(option.upsideDown ? right : left, y), thumb);
        }
        paint.setPen(QPen(accent, 2));
        paint.setBrush(palette().color(QPalette::Base));
        paint.drawEllipse(thumb, 6, 6);
        if (hasFocus()) {
            paint.setPen(QPen(accent, 1));
            paint.setBrush(Qt::NoBrush);
            paint.drawEllipse(thumb, 9, 9);
        }
    }
};

QString html(QString text)
{
    return text.replace('&', "&amp;").replace('<', "&lt;").replace('>', "&gt;").replace('"', "&quot;");
}

QSpinBox *percentControl(QWidget *parent)
{
    QSpinBox *control = new QSpinBox(parent);
    control->setRange(0, 100);
    control->setSuffix(" %");
    return control;
}

QSlider *addControl(QFormLayout *form, const QString &title, QSpinBox *value)
{
    QSlider *slider = new SettingSlider(value->parentWidget());
    slider->setRange(value->minimum(), value->maximum());
    slider->setAccessibleName(QString(title).remove('&'));
    slider->setMinimumWidth(80);
    slider->setMinimumHeight(22);
    value->setFixedWidth(86);
    value->setAlignment(Qt::AlignRight);
    QObject::connect(slider, SIGNAL(valueChanged(int)), value, SLOT(setValue(int)));
    QObject::connect(value, SIGNAL(valueChanged(int)), slider, SLOT(setValue(int)));

    QLabel *label = new QLabel(title, value->parentWidget());
    label->setBuddy(value);
    QHBoxLayout *control = new QHBoxLayout;
    control->setSpacing(14);
    control->addWidget(slider, 1);
    control->addWidget(value);
    form->addRow(label, control);
    return slider;
}

void makeHeading(QLabel *label, int sizeIncrease)
{
    QFont font = label->font();
    font.setBold(true);
    if (font.pointSizeF() > 0)
        font.setPointSizeF(font.pointSizeF() + sizeIncrease);
    label->setFont(font);
}

void setStyleState(QWidget *widget, const char *name, bool value)
{
    if (widget->property(name).isValid() && widget->property(name).toBool() == value)
        return;
    widget->setProperty(name, value);
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

int forcePercent(int raw)
{
    return qRound(raw * 100.0 / 65535);
}

int rawForce(int percent, int baseline)
{
    // Preserve the raw driver value when a displayed percentage is unchanged.
    if (baseline >= 0 && baseline <= 65535 && percent == forcePercent(baseline))
        return baseline;
    return forceFromPercent(percent);
}
}

SettingsWindow::SettingsWindow(const QIcon &icon, const QString &driversDirectory)
    : m_driversDirectory(driversDirectory), m_operation(0), m_model(T150),
      m_edited(false), m_loading(false)
{
    setWindowTitle(tr("Thrustmaster Wheel Settings"));
    resize(1000, 690);
    setMinimumSize(740, 490);

    QWidget *panel = new QWidget(this);
    panel->setObjectName("panel");
    setCentralWidget(panel);
    QVBoxLayout *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(22, 20, 22, 22);
    layout->setSpacing(14);

    QHBoxLayout *header = new QHBoxLayout;
    header->setSpacing(12);
    QLabel *wheelIcon = new QLabel(panel);
    wheelIcon->setPixmap(icon.pixmap(44, 44));
    header->addWidget(wheelIcon);
    QVBoxLayout *headings = new QVBoxLayout;
    headings->setSpacing(1);
    QLabel *heading = new QLabel(tr("Wheel settings"), panel);
    makeHeading(heading, 10);
    QLabel *models = new QLabel(tr("Thrustmaster T150, TMX, T300RS and T248"), panel);
    models->setObjectName("secondaryText");
    headings->addWidget(heading);
    headings->addWidget(models);
    header->addLayout(headings, 1);
    QLabel *appearanceLabel = new QLabel(tr("A&ppearance"), panel);
    appearanceLabel->setObjectName("secondaryText");
    m_theme = new QComboBox(panel);
    m_theme->setObjectName("appearanceSelector");
    m_theme->addItem(tr("Light"), "light");
    m_theme->addItem(tr("Dark"), "dark");
    const QString defaultTheme = qApp->palette().color(QPalette::Window).lightness() < 128 ? "dark" : "light";
    const int storedTheme = m_theme->findData(QSettings().value("appearance", defaultTheme));
    m_theme->setCurrentIndex(storedTheme >= 0 ? storedTheme : 0);
    appearanceLabel->setBuddy(m_theme);
    header->addWidget(appearanceLabel);
    header->addWidget(m_theme);
    layout->addLayout(header);

    QFrame *device = new QFrame(panel);
    device->setObjectName("deviceCard");
    QHBoxLayout *connection = new QHBoxLayout(device);
    connection->setContentsMargins(14, 10, 14, 10);
    connection->setSpacing(12);
    QLabel *wheelLabel = new QLabel(tr("&Wheel"), device);
    makeHeading(wheelLabel, 0);
    m_devicesBox = new QComboBox(device);
    m_devicesBox->setObjectName("wheelSelector");
    wheelLabel->setBuddy(m_devicesBox);
    m_connectionBadge = new QLabel(device);
    m_connectionBadge->setObjectName("connectionBadge");
    m_read = new QPushButton(tr("&Read wheel"), device);
    connection->addWidget(wheelLabel);
    connection->addWidget(m_devicesBox, 1);
    connection->addWidget(m_connectionBadge);
    connection->addWidget(m_read);
    layout->addWidget(device);

    QHBoxLayout *body = new QHBoxLayout;
    body->setSpacing(14);
    layout->addLayout(body, 1);
    QFrame *sidebar = new QFrame(panel);
    sidebar->setObjectName("presetsCard");
    sidebar->setMinimumWidth(222);
    sidebar->setMaximumWidth(300);
    QVBoxLayout *presetsLayout = new QVBoxLayout(sidebar);
    presetsLayout->setContentsMargins(13, 13, 13, 11);
    presetsLayout->setSpacing(8);
    QLabel *presetsLabel = new QLabel(tr("Presets"), sidebar);
    makeHeading(presetsLabel, 2);
    m_search = new QLineEdit(sidebar);
    m_search->setObjectName("presetSearch");
    m_search->setPlaceholderText(tr("Search game presets"));
    m_search->setAccessibleName(tr("Search presets"));
#if QT_VERSION >= QT_VERSION_CHECK(5, 2, 0)
    m_search->setClearButtonEnabled(true);
#endif
    m_presets = new QListWidget(sidebar);
    m_presets->setAccessibleName(tr("Presets"));
    m_presets->setToolTip(tr("Double-click a preset to apply it to the selected wheel."));
    m_presets->setUniformItemSizes(true);
    presetsLayout->addWidget(presetsLabel);
    presetsLayout->addWidget(m_search);
    presetsLayout->addWidget(m_presets, 1);
    body->addWidget(sidebar, 1);

    QFrame *settings = new QFrame(panel);
    settings->setObjectName("settingsCard");
    QVBoxLayout *detail = new QVBoxLayout(settings);
    detail->setContentsMargins(18, 14, 18, 12);
    detail->setSpacing(8);
    body->addWidget(settings, 2);
    m_title = new QLabel(settings);
    m_title->setTextFormat(Qt::PlainText);
    m_title->setWordWrap(true);
    makeHeading(m_title, 6);
    detail->addWidget(m_title);

    m_tabs = new QTabWidget(settings);
    QScrollArea *controlScroll = new QScrollArea(m_tabs);
    controlScroll->setObjectName("controlScroll");
    controlScroll->setWidgetResizable(true);
    m_form = new QWidget(m_tabs);
    m_form->setObjectName("wheelForm");
    QVBoxLayout *formPage = new QVBoxLayout(m_form);
    formPage->setContentsMargins(2, 12, 2, 0);
    formPage->setSpacing(10);
    QFormLayout *form = new QFormLayout;
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(7);
    m_rotation = new QSpinBox(m_form);
    m_rotation->setRange(minimumRotation(m_model), maximumRotation(m_model));
    m_rotation->setSuffix(QString::fromUtf8("°"));
    m_gain = percentControl(m_form);
    m_center = percentControl(m_form);
    m_hardwareCenter = new QCheckBox(tr("Keep hardware centering active during gameplay"), m_form);
    m_spring = percentControl(m_form);
    m_damper = percentControl(m_form);
    m_center->setToolTip(tr("Strength of the wheel's built-in centering spring."));
    m_spring->setToolTip(tr("Scales spring effects sent by the game."));
    m_damper->setToolTip(tr("Scales damper effects sent by the game."));
    m_rotationSlider = addControl(form, tr("Steering &rotation"), m_rotation);
    m_rotationSlider->setPageStep(90);
    m_keepRotation = new QCheckBox(tr("Keep the wheel’s current rotation"), m_form);
    form->addRow(m_keepRotation);
    addControl(form, tr("Force feedback &gain"), m_gain);
    addControl(form, tr("S&pring effect"), m_spring);
    addControl(form, tr("&Damper effect"), m_damper);
    m_centerSlider = addControl(form, tr("Autocenter &strength"), m_center);
    form->addRow(m_hardwareCenter);
    formPage->addLayout(form);
    m_centerNote = new QLabel(tr("The game controls centering for this wheel."), m_form);
    m_centerNote->setObjectName("secondaryText");
    m_centerNote->setWordWrap(true);
    formPage->addWidget(m_centerNote);
    m_rangeNote = new QLabel(m_form);
    m_rangeNote->setObjectName("rangeNote");
    m_rangeNote->setWordWrap(true);
    formPage->addWidget(m_rangeNote);
    formPage->addStretch();
    controlScroll->setWidget(m_form);
    m_tabs->addTab(controlScroll, tr("Wheel settings"));

    m_guide = new QTextBrowser(m_tabs);
    m_guide->setOpenExternalLinks(true);
    m_tabs->addTab(m_guide, tr("In-game settings"));
    detail->addWidget(m_tabs, 1);

    QHBoxLayout *actions = new QHBoxLayout;
    m_save = new QPushButton(tr("Save profile…"), settings);
    m_delete = new QPushButton(tr("Delete profile"), settings);
    m_apply = new QPushButton(tr("&Apply to wheel"), settings);
    m_apply->setObjectName("applyButton");
    actions->addWidget(m_save);
    actions->addWidget(m_delete);
    actions->addStretch();
    actions->addWidget(m_apply);
    detail->addLayout(actions);
    m_status = new QLabel(settings);
    m_status->setObjectName("statusText");
    m_status->setTextFormat(Qt::PlainText);
    m_status->setWordWrap(true);
    m_status->setMinimumHeight(m_status->fontMetrics().height());
    detail->addWidget(m_status);

    connect(m_theme, SIGNAL(currentIndexChanged(int)), this, SLOT(updateAppearance()));
    connect(m_devicesBox, SIGNAL(currentIndexChanged(int)), this, SLOT(selectDevice()));
    connect(m_read, SIGNAL(clicked()), this, SLOT(readWheel()));
    connect(m_search, SIGNAL(textChanged(QString)), this, SLOT(filterPresets()));
    connect(m_search, SIGNAL(returnPressed()), this, SLOT(chooseSearchResult()));
    connect(m_presets, SIGNAL(currentRowChanged(int)), this, SLOT(selectPreset()));
    connect(m_presets, SIGNAL(itemDoubleClicked(QListWidgetItem*)), this, SLOT(applySettings()));
    connect(m_rotation, SIGNAL(valueChanged(int)), this, SLOT(editSettings()));
    connect(m_keepRotation, SIGNAL(toggled(bool)), this, SLOT(rotationModeChanged(bool)));
    connect(m_gain, SIGNAL(valueChanged(int)), this, SLOT(editSettings()));
    connect(m_center, SIGNAL(valueChanged(int)), this, SLOT(editSettings()));
    connect(m_hardwareCenter, SIGNAL(toggled(bool)), this, SLOT(editSettings()));
    connect(m_spring, SIGNAL(valueChanged(int)), this, SLOT(editSettings()));
    connect(m_damper, SIGNAL(valueChanged(int)), this, SLOT(editSettings()));
    connect(m_apply, SIGNAL(clicked()), this, SLOT(applySettings()));
    connect(m_save, SIGNAL(clicked()), this, SLOT(saveProfile()));
    connect(m_delete, SIGNAL(clicked()), this, SLOT(deleteProfile()));

    m_tray = new QSystemTrayIcon(icon, this);
    m_tray->setToolTip(windowTitle());
    QMenu *trayMenu = new QMenu(this);
    trayMenu->addAction(tr("Show wheel settings"), this, SLOT(showSettings()));
    trayMenu->addSeparator();
    trayMenu->addAction(tr("Quit"), qApp, SLOT(quit()));
    m_tray->setContextMenu(trayMenu);
    connect(m_tray, SIGNAL(activated(QSystemTrayIcon::ActivationReason)),
            this, SLOT(trayActivated(QSystemTrayIcon::ActivationReason)));
    m_tray->show();

    QString catalogError;
    m_games = loadGamePresets(m_model, catalogError);
    m_profiles = loadCustomProfiles(m_model);
    populatePresets(0);
    refreshDevices();
    updateAppearance();
    if (!catalogError.isEmpty())
        setStatus(tr("Could not load game presets. %1").arg(catalogError), true);

    QTimer *timer = new QTimer(this);
    connect(timer, SIGNAL(timeout()), this, SLOT(refreshDevices()));
    timer->start(1500);
}

SettingsWindow::~SettingsWindow()
{
    if (m_operation)
        m_operation->wait();
}

void SettingsWindow::closeEvent(QCloseEvent *event)
{
    if (m_tray->isSystemTrayAvailable()) {
        hide();
        event->ignore();
    } else {
        QMainWindow::closeEvent(event);
    }
}

void SettingsWindow::showSettings()
{
    showNormal();
    raise();
    activateWindow();
}

void SettingsWindow::updateAppearance()
{
    const QString theme = m_theme->itemData(m_theme->currentIndex()).toString();
    QSettings().setValue("appearance", theme);
    const int scroll = m_guide->verticalScrollBar()->value();
    applyAppearance(theme == "dark");
    showGuide(selectedGame());
    m_guide->verticalScrollBar()->setValue(scroll);
}

void SettingsWindow::trayActivated(QSystemTrayIcon::ActivationReason reason)
{
    if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick)
        showSettings();
}

void SettingsWindow::populatePresets(int entry)
{
    const bool blocked = m_presets->blockSignals(true);
    m_presets->clear();
    new QListWidgetItem(tr("Manual settings"), m_presets);
    for (int i = 0; i < m_profiles.size(); ++i) {
        QListWidgetItem *item = new QListWidgetItem(m_profiles.at(i).name, m_presets);
        item->setToolTip(tr("Saved profile"));
        item->setData(Qt::UserRole, -i - 1);
    }
    for (int i = 0; i < m_games.size(); ++i) {
        QListWidgetItem *item = new QListWidgetItem(m_games.at(i).name, m_presets);
        item->setData(Qt::UserRole, i + 1);
    }
    for (int i = 0; i < m_presets->count(); ++i) {
        if (m_presets->item(i)->data(Qt::UserRole).toInt() == entry) {
            m_presets->setCurrentRow(i);
            break;
        }
    }
    m_presets->blockSignals(blocked);
    filterPresets();
    selectPreset();
}

int SettingsWindow::selectedEntry() const
{
    const QListWidgetItem *item = m_presets->currentItem();
    return item ? item->data(Qt::UserRole).toInt() : 0;
}

const GamePreset *SettingsWindow::selectedGame() const
{
    const int entry = selectedEntry();
    if (entry > 0)
        return &m_games.at(entry - 1);
    if (entry < 0) {
        const QString id = m_profiles.at(-entry - 1).gameId;
        for (const GamePreset &game : m_games) {
            if (game.id == id)
                return &game;
        }
    }
    return 0;
}

const WheelDevice *SettingsWindow::selectedDevice() const
{
    const int index = m_devicesBox->currentIndex();
    return index >= 0 && index < m_devices.size() ? &m_devices.at(index) : 0;
}

void SettingsWindow::refreshDevices()
{
    if (m_operation)
        return;

    const QList<WheelDevice> found = WheelDevice::discover(m_driversDirectory);
    bool same = m_devicesBox->count() && found.size() == m_devices.size();
    for (int i = 0; same && i < found.size(); ++i)
        same = found.at(i).path == m_devices.at(i).path && found.at(i).maxRotation == m_devices.at(i).maxRotation;
    if (same)
        return;

    const WheelDevice *old = selectedDevice();
    const QString previousId = old ? old->id() : QString();
    m_devices = found;
    const bool blocked = m_devicesBox->blockSignals(true);
    m_devicesBox->clear();
    int selected = -1;
    int matchingModel = -1;
    for (int i = 0; i < m_devices.size(); ++i) {
        const WheelDevice &wheel = m_devices.at(i);
        m_devicesBox->addItem(tr("Thrustmaster %1 (%2)").arg(wheelModelName(wheel.model), wheel.id().section('.', -1)));
        if (wheel.id() == previousId)
            selected = i;
        if (wheel.model == m_model && matchingModel < 0)
            matchingModel = i;
    }
    if (m_devices.isEmpty()) {
        for (int i = 0; i < WheelModelCount; ++i)
            m_devicesBox->addItem(tr("%1 (offline preview)").arg(wheelModelName(static_cast<WheelModel>(i))));
        selected = m_model;
    } else if (selected < 0) {
        selected = qMax(0, matchingModel);
    }
    m_devicesBox->setCurrentIndex(selected);
    m_devicesBox->blockSignals(blocked);

    const WheelDevice *wheel = selectedDevice();
    if (previousId.isEmpty() || !wheel || wheel->id() != previousId
        || wheel->maxRotation != m_rotation->maximum()) {
        if (m_edited && (!wheel || wheel->model == m_model)) {
            const WheelSettings draft = formSettings();
            setForm(draft);
            updateActions();
            setStatus(wheel ? tr("Wheel connected. Apply to send the displayed settings.")
                            : tr("Connect a supported wheel to apply settings."));
        } else {
            selectDevice();
        }
    }
}

void SettingsWindow::selectDevice()
{
    if (m_devicesBox->currentIndex() < 0)
        return;
    const WheelDevice *wheel = selectedDevice();
    const WheelModel model = wheel ? wheel->model : static_cast<WheelModel>(m_devicesBox->currentIndex());
    if (model == m_model) {
        selectPreset();
        return;
    }

    const GamePreset *current = selectedGame();
    const QString gameId = current ? current->id : QString();
    const int oldEntry = selectedEntry();
    QString profileName;
    if (oldEntry < 0 && hasHardwareCentering(m_model) && hasHardwareCentering(model))
        profileName = m_profiles.at(-oldEntry - 1).name;
    m_model = model;
    m_profiles = loadCustomProfiles(model);
    QString catalogError;
    m_games = loadGamePresets(model, catalogError);
    int entry = 0;
    for (int i = 0; !profileName.isEmpty() && i < m_profiles.size(); ++i) {
        if (m_profiles.at(i).name == profileName) {
            entry = -i - 1;
            break;
        }
    }
    for (int i = 0; entry == 0 && i < m_games.size(); ++i) {
        if (m_games.at(i).id == gameId)
            entry = i + 1;
    }
    populatePresets(entry);
    if (!catalogError.isEmpty())
        setStatus(tr("Could not load game presets. %1").arg(catalogError), true);
}

void SettingsWindow::selectPreset()
{
    const int entry = selectedEntry();
    const GamePreset *game = selectedGame();
    WheelSettings settings = defaultWheelSettings(m_model);
    if (entry < 0)
        settings = m_profiles.at(-entry - 1).wheel;
    if (entry > 0)
        settings = game->wheel;

    m_title->setText(m_presets->currentItem() ? m_presets->currentItem()->text() : tr("Manual settings"));
    setForm(settings);
    m_edited = false;
    showGuide(game);
    updateActions();
    setStatus(selectedDevice() ? QString() : tr("Connect a supported wheel to apply settings."));
    if (entry == 0 && selectedDevice())
        readWheel();
}

void SettingsWindow::filterPresets()
{
    const QString query = m_search->text().trimmed();
    for (int i = 0; i < m_presets->count(); ++i) {
        QListWidgetItem *item = m_presets->item(i);
        item->setHidden(!item->text().contains(query, Qt::CaseInsensitive));
    }
}

void SettingsWindow::chooseSearchResult()
{
    for (int i = 0; i < m_presets->count(); ++i) {
        if (!m_presets->item(i)->isHidden()) {
            m_presets->setCurrentRow(i);
            m_presets->setFocus();
            break;
        }
    }
}

void SettingsWindow::setForm(const WheelSettings &settings)
{
    m_loading = true;
    m_formBaseline = settings;
    const WheelDevice *wheel = selectedDevice();
    const int minimum = minimumRotation(m_model);
    const int maximum = wheel ? wheel->maxRotation : maximumRotation(m_model);
    m_rotation->setRange(minimum, maximum);
    m_rotationSlider->setRange(minimum, maximum);
    const GamePreset *game = selectedGame();
    const bool hardwareCentering = hasHardwareCentering(m_model);
    const bool keepCurrent = !hardwareCentering && settings[Rotation] == 0;
    m_keepRotation->setVisible(keepCurrent || (game && game->wheel[Rotation] == 0));
    m_keepRotation->setChecked(keepCurrent);
    m_rotation->setValue(keepCurrent ? minimum : settings[Rotation]);
    if (!keepCurrent && settings[Rotation] != m_rotation->value())
        m_rangeNote->setText(tr("The requested %1° is outside the driver’s range. The wheel will use %2°.")
                                  .arg(settings[Rotation]).arg(m_rotation->value()));
    else
        m_rangeNote->clear();
    m_rangeNote->setVisible(!m_rangeNote->text().isEmpty());
    m_gain->setValue(forcePercent(settings[Gain]));
    m_center->setValue(forcePercent(settings[AutoCenter]));
    m_hardwareCenter->setChecked(settings[HardwareCenter]);
    m_center->setEnabled(hardwareCentering);
    m_centerSlider->setEnabled(hardwareCentering);
    m_hardwareCenter->setEnabled(hardwareCentering);
    m_centerNote->setVisible(!hardwareCentering);
    m_spring->setValue(settings[Spring]);
    m_damper->setValue(settings[Damper]);
    m_loading = false;
}

WheelSettings SettingsWindow::formSettings() const
{
    const WheelSettings settings = {{m_keepRotation->isChecked() ? 0 : m_rotation->value(),
                                     rawForce(m_gain->value(), m_formBaseline[Gain]),
                                     rawForce(m_center->value(), m_formBaseline[AutoCenter]), m_hardwareCenter->isChecked(),
                                     m_spring->value(), m_damper->value()}};
    return settings;
}

void SettingsWindow::rotationModeChanged(bool keepCurrent)
{
    m_rotation->setSpecialValueText(keepCurrent ? tr("Current") : QString());
    m_rotation->setValue(keepCurrent ? m_rotation->minimum() : m_rotation->maximum());
    m_rotation->setEnabled(!keepCurrent);
    m_rotationSlider->setEnabled(!keepCurrent);
    if (keepCurrent)
        m_rangeNote->hide();
    editSettings();
}

void SettingsWindow::editSettings()
{
    if (m_loading)
        return;
    m_edited = true;
    if (sender() == m_rotation)
        m_rangeNote->hide();
    setStatus(selectedDevice() ? tr("Apply to send the displayed settings to the wheel.")
                               : tr("Connect a supported wheel to apply settings."));
}

void SettingsWindow::showGuide(const GamePreset *game)
{
    m_tabs->setTabEnabled(1, game != 0);
    if (!game) {
        m_guide->clear();
        return;
    }

    const QPalette colors = qApp->palette();
    const QString surface = colors.color(QPalette::AlternateBase).name();
    const QString guideIntro = m_model == T248
        ? tr("Use these values in the game and in the T248’s on-wheel menu.")
        : tr("Use these values when configuring the game.");
    QString guide = "<body style=\"color:" + colors.color(QPalette::Text).name() + "\"><p>"
                  + html(guideIntro) + "</p>";
    for (const QString &note : game->notes)
        guide += "<p>" + html(note) + "</p>";
    for (const GuideSection &section : game->guide) {
        guide += "<h4>" + html(section.name) + "</h4><table width=\"100%\" cellspacing=\"2\" cellpadding=\"6\">";
        for (const QPair<QString, QString> &row : section.settings)
            guide += "<tr><td width=\"55%\" bgcolor=\"" + surface + "\">" + html(row.first)
                  + "</td><td bgcolor=\"" + surface + "\"><b>" + html(row.second) + "</b></td></tr>";
        guide += "</table>";
    }
    guide += "<p><a style=\"color:" + colors.color(QPalette::Link).name()
          + "\" href=\"" + html(game->source.toString()) + "\">"
          + html(tr("Read Brian Koponen’s full guide")) + "</a></p></body>";
    m_guide->setHtml(guide);
}

void SettingsWindow::updateActions()
{
    const bool idle = !m_operation;
    const bool connected = selectedDevice() != 0;
    m_connectionBadge->setText(connected ? tr("Connected") : tr("Offline"));
    setStyleState(m_connectionBadge, "connected", connected);
    m_devicesBox->setEnabled(idle);
    m_search->setEnabled(idle);
    m_presets->setEnabled(idle);
    m_form->setEnabled(idle);
    m_read->setEnabled(idle && connected);
    m_apply->setEnabled(idle && connected);
    m_save->setEnabled(idle);
    m_delete->setVisible(selectedEntry() < 0);
    m_delete->setEnabled(idle);
}

void SettingsWindow::setStatus(const QString &message, bool error)
{
    m_status->setText(message);
    setStyleState(m_status, "error", error);
}

void SettingsWindow::readWheel()
{
    const WheelDevice *wheel = selectedDevice();
    if (!wheel || m_operation)
        return;
    m_operation = new WheelOperation(*wheel, 0, this);
    connect(m_operation, SIGNAL(finished()), this, SLOT(finishOperation()));
    setStatus(tr("Reading wheel settings…"));
    updateActions();
    m_operation->start();
}

void SettingsWindow::applySettings()
{
    const WheelDevice *wheel = selectedDevice();
    if (!wheel || m_operation)
        return;
    const WheelSettings draft = formSettings();
    m_operation = new WheelOperation(*wheel, &draft, this);
    connect(m_operation, SIGNAL(finished()), this, SLOT(finishOperation()));
    setStatus(tr("Applying wheel settings…"));
    updateActions();
    m_operation->start();
}

void SettingsWindow::finishOperation()
{
    WheelOperation *operation = m_operation;
    operation->wait();
    m_operation = 0;
    if (!operation->succeeded) {
        setStatus(operation->error, true);
    } else if (operation->applying) {
        setStatus(tr("Settings applied to Thrustmaster %1.").arg(wheelModelName(operation->wheel.model)));
    } else {
        // The Manual entry shows live values. The selected game remains available for reloading.
        const bool blocked = m_presets->blockSignals(true);
        m_search->clear();
        m_presets->setCurrentRow(0);
        m_presets->blockSignals(blocked);
        m_title->setText(tr("Manual settings"));
        showGuide(0);
        setForm(operation->settings);
        m_edited = false;
        setStatus(tr("Read current settings from Thrustmaster %1.").arg(wheelModelName(operation->wheel.model)));
    }
    operation->deleteLater();
    updateActions();
}

void SettingsWindow::saveProfile()
{
    const int entry = selectedEntry();
    const GamePreset *game = selectedGame();
    const QString gameId = game ? game->id : QString();
    const WheelModel model = m_model;
    const WheelSettings draft = formSettings();
    const QString current = entry < 0 ? m_profiles.at(-entry - 1).name : QString();
    bool accepted = false;
    const QString name = QInputDialog::getText(this, tr("Save wheel profile"), tr("Profile name"),
                                               QLineEdit::Normal, current, &accepted).trimmed();
    if (!accepted || name.isEmpty())
        return;

    // Reload first so profiles written by another instance are visible here.
    const QList<CustomProfile> profiles = loadCustomProfiles(model);
    for (const CustomProfile &profile : profiles) {
        if (profile.name.toCaseFolded() == name.toCaseFolded() &&
            QMessageBox::question(this, tr("Replace profile"), tr("Replace the existing profile “%1”?").arg(profile.name),
                                  QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
            return;
    }

    const CustomProfile profile = {name, gameId, draft};
    if (!saveCustomProfile(model, profile)) {
        setStatus(tr("Could not save the profile to your desktop settings."), true);
        return;
    }
    if (model == m_model || (hasHardwareCentering(model) && hasHardwareCentering(m_model))) {
        m_profiles = loadCustomProfiles(model);
        m_search->clear();
        for (int i = 0; i < m_profiles.size(); ++i) {
            if (m_profiles.at(i).name == name) {
                populatePresets(-i - 1);
                break;
            }
        }
    }
    setStatus(tr("Saved profile “%1”.").arg(name));
}

void SettingsWindow::deleteProfile()
{
    const int entry = selectedEntry();
    if (entry >= 0)
        return;
    const QString name = m_profiles.at(-entry - 1).name;
    const WheelModel model = m_model;
    if (QMessageBox::question(this, tr("Delete profile"), tr("Delete the profile “%1”?").arg(name),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        return;
    if (!removeCustomProfile(model, name)) {
        setStatus(tr("Could not delete the saved profile."), true);
        return;
    }
    if (model == m_model || (hasHardwareCentering(model) && hasHardwareCentering(m_model))) {
        m_profiles = loadCustomProfiles(model);
        m_search->clear();
        populatePresets(0);
    }
}
