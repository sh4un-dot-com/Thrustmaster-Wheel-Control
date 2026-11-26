// SPDX-License-Identifier: GPL-3.0-only

#ifndef T150_CONTROL_SETTINGSWINDOW_H
#define T150_CONTROL_SETTINGSWINDOW_H

#include "presets.h"

#include <QMainWindow>
#include <QSystemTrayIcon>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSlider;
class QSpinBox;
class QTabWidget;
class QTextBrowser;
class WheelOperation;

class SettingsWindow : public QMainWindow {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.t150driver.WheelSettings")

public:
    SettingsWindow(const QIcon &icon, const QString &driversDirectory);
    ~SettingsWindow();

public slots:
    Q_SCRIPTABLE void showSettings();

protected:
    void closeEvent(QCloseEvent *event);

private slots:
    void refreshDevices();
    void selectDevice();
    void selectPreset();
    void filterPresets();
    void chooseSearchResult();
    void editSettings();
    void rotationModeChanged(bool keepCurrent);
    void readWheel();
    void applySettings();
    void finishOperation();
    void saveProfile();
    void deleteProfile();
    void updateAppearance();
    void trayActivated(QSystemTrayIcon::ActivationReason reason);

private:
    void populatePresets(int entry);
    int selectedEntry() const;
    const GamePreset *selectedGame() const;
    const WheelDevice *selectedDevice() const;
    void setForm(const WheelSettings &settings);
    WheelSettings formSettings() const;
    void showGuide(const GamePreset *game);
    void updateActions();
    void setStatus(const QString &message, bool error = false);

    QString m_driversDirectory;
    QList<WheelDevice> m_devices;
    QList<GamePreset> m_games;
    QList<CustomProfile> m_profiles;
    WheelOperation *m_operation;
    WheelModel m_model;
    bool m_edited;
    bool m_loading;
    WheelSettings m_formBaseline;

    QComboBox *m_devicesBox;
    QComboBox *m_theme;
    QLabel *m_connectionBadge;
    QPushButton *m_read;
    QLineEdit *m_search;
    QListWidget *m_presets;
    QLabel *m_title;
    QLabel *m_rangeNote;
    QLabel *m_status;
    QTabWidget *m_tabs;
    QWidget *m_form;
    QSpinBox *m_rotation;
    QSlider *m_rotationSlider;
    QCheckBox *m_keepRotation;
    QSpinBox *m_gain;
    QSpinBox *m_center;
    QSlider *m_centerSlider;
    QLabel *m_centerNote;
    QCheckBox *m_hardwareCenter;
    QSpinBox *m_spring;
    QSpinBox *m_damper;
    QTextBrowser *m_guide;
    QPushButton *m_apply;
    QPushButton *m_save;
    QPushButton *m_delete;
    QSystemTrayIcon *m_tray;
};

#endif
