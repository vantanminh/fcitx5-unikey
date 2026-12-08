/*
 * SPDX-FileCopyrightText: 2026 Văn Tấn Minh
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef UNIKEY_CENTER_MAINWINDOW_H
#define UNIKEY_CENTER_MAINWINDOW_H

#include "mactab.h"
#include <QCheckBox>
#include <QComboBox>
#include <QHash>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMap>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPlainTextEdit>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>

namespace UnikeyCenter {

class IniFile {
public:
    bool load(const QString &path);
    bool save(const QString &path) const;
    QString value(const QString &key, const QString &fallback = {}) const;
    void setValue(const QString &key, const QString &value);
    QStringList list(const QString &section) const;
    void setList(const QString &section, const QStringList &values);

private:
    QHash<QString, QString> root_;
    QHash<QString, QMap<int, QString>> sections_;
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void buildUi();
    QWidget *buildOverviewTab();
    QWidget *buildSettingsTab();
    QWidget *buildAppModeTab();
    QWidget *buildMacroTab();
    QWidget *buildKeymapTab();
    void loadAll();
    void loadConfig();
    void saveConfig();
    void loadMacros();
    bool saveMacros();
    void loadKeymap();
    bool saveKeymap();
    void refreshStatus();
    bool ensureUnikeyEnabled();
    QString enableGnomeInputMethodPanel();
    void switchToUnikey();
    void restartFcitx();
    void reloadFcitxConfig();
    void checkUpdates();
    void startUpdateDownload();
    void installUpdate(const QString &path);
    void openReleasePage();
    QString osReleaseValue(const QString &key) const;
    void addMacroRow(const QString &macro = {}, const QString &text = {});
    void addAppModeRow(const QString &app = {}, const QString &mode = {});
    QString configDir() const;
    QString configPath() const;
    QString unikeyDataDir() const;
    QString macroPath() const;
    QString keymapPath() const;
    QString macroToString(const StdVnChar *text) const;

    IniFile ini_;
    QNetworkAccessManager network_;
    QString latestReleaseUrl_ = QStringLiteral(
        "https://github.com/vantanminh/fcitx5-unikey/releases/latest");
    QString updateAssetUrl_;
    QString updateAssetName_;
    QString updateAssetDigest_;
    qint64 updateAssetSize_ = 0;

    QLabel *statusLabel_ = nullptr;
    QLabel *updateLabel_ = nullptr;
    QPushButton *releaseButton_ = nullptr;
    QPushButton *updateButton_ = nullptr;
    QProgressBar *updateProgress_ = nullptr;
    QNetworkReply *downloadReply_ = nullptr;
    QProcess *installProcess_ = nullptr;

    QComboBox *inputMethodBox_ = nullptr;
    QComboBox *charsetBox_ = nullptr;
    QComboBox *inputModeBox_ = nullptr;
    QComboBox *preeditStyleBox_ = nullptr;
    QCheckBox *smartModeCheck_ = nullptr;
    QCheckBox *spellCheck_ = nullptr;
    QCheckBox *macroCheck_ = nullptr;
    QCheckBox *processWCheck_ = nullptr;
    QCheckBox *autoRestoreCheck_ = nullptr;
    QCheckBox *modernStyleCheck_ = nullptr;
    QCheckBox *freeMarkingCheck_ = nullptr;
    QCheckBox *surroundingTextCheck_ = nullptr;
    QCheckBox *modifySurroundingCheck_ = nullptr;
    QSpinBox *directDelaySpin_ = nullptr;
    QLineEdit *modeSwitchKeyEdit_ = nullptr;
    QLineEdit *restoreKeyEdit_ = nullptr;

    QTableWidget *appModeTable_ = nullptr;
    QTableWidget *macroTable_ = nullptr;
    QPlainTextEdit *keymapEdit_ = nullptr;
};

} // namespace UnikeyCenter

#endif
