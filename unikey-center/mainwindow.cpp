/*
 * SPDX-FileCopyrightText: 2026 Văn Tấn Minh
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "mainwindow.h"
#include "charset.h"
#include "vnconv.h"
#include <QApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTabWidget>
#include <QUrl>
#include <QVBoxLayout>
#include <QVersionNumber>
#include <algorithm>

namespace UnikeyCenter {
namespace {

const QStringList inputMethods = {
    QStringLiteral("Telex"),        QStringLiteral("VNI"),
    QStringLiteral("VIQR"),         QStringLiteral("Microsoft Vietnamese"),
    QStringLiteral("UserIM"),       QStringLiteral("Simple Telex"),
    QStringLiteral("Simple Telex2")};

const QStringList charsets = {
    QStringLiteral("Unicode"),     QStringLiteral("TCVN3"),
    QStringLiteral("VNI Win"),     QStringLiteral("VIQR"),
    QStringLiteral("BK HCM 2"),    QStringLiteral("CString"),
    QStringLiteral("NCR Decimal"), QStringLiteral("NCR Hex")};

const QStringList inputModes = {
    QStringLiteral("Pre-edit"),
    QStringLiteral("Surrounding Text"),
    QStringLiteral("ForwardKeyEvent I (BackSpace)"),
    QStringLiteral("ForwardKeyEvent II (Shift+Left)"),
    QStringLiteral("Forward as commit"),
    QStringLiteral("XTestFakeKeyEvent"),
    QStringLiteral("Turn off Vietnamese")};

const QStringList inputModeKeys = {QStringLiteral("preedit"),
                                   QStringLiteral("surroundingtext"),
                                   QStringLiteral("forwardkeyevent1"),
                                   QStringLiteral("forwardkeyevent2"),
                                   QStringLiteral("forwardascommit"),
                                   QStringLiteral("xtest"),
                                   QStringLiteral("off")};

const QStringList preeditStyles = {QStringLiteral("None"),
                                   QStringLiteral("Underline"),
                                   QStringLiteral("Highlight")};

QString boolText(bool value) {
    return value ? QStringLiteral("True") : QStringLiteral("False");
}

bool boolValue(const QString &value, bool fallback) {
    if (value.compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0 ||
        value == QLatin1String("1")) {
        return true;
    }
    if (value.compare(QStringLiteral("false"), Qt::CaseInsensitive) == 0 ||
        value == QLatin1String("0")) {
        return false;
    }
    return fallback;
}

void setComboValue(QComboBox *box, const QString &value) {
    const int index = box->findText(value);
    box->setCurrentIndex(index >= 0 ? index : 0);
}

QString unescapeIni(QString value) {
    value.replace(QStringLiteral("\\n"), QStringLiteral("\n"));
    value.replace(QStringLiteral("\\t"), QStringLiteral("\t"));
    value.replace(QStringLiteral("\\\\"), QStringLiteral("\\"));
    return value;
}

QString escapeIni(QString value) {
    value.replace(QStringLiteral("\\"), QStringLiteral("\\\\"));
    value.replace(QStringLiteral("\n"), QStringLiteral("\\n"));
    value.replace(QStringLiteral("\t"), QStringLiteral("\\t"));
    return value;
}

} // namespace

bool IniFile::load(const QString &path) {
    root_.clear();
    sections_.clear();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }
    QString section;
    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#')) ||
            line.startsWith(QLatin1Char(';'))) {
            continue;
        }
        if (line.startsWith(QLatin1Char('[')) &&
            line.endsWith(QLatin1Char(']'))) {
            section = line.mid(1, line.size() - 2);
            continue;
        }
        const int equal = line.indexOf(QLatin1Char('='));
        if (equal <= 0) {
            continue;
        }
        const QString key = line.left(equal).trimmed();
        const QString value = unescapeIni(line.mid(equal + 1).trimmed());
        if (section.isEmpty()) {
            root_[key] = value;
        } else {
            bool numeric = false;
            const int index = key.toInt(&numeric);
            if (numeric) {
                sections_[section][index] = value;
            }
        }
    }
    return true;
}

bool IniFile::save(const QString &path) const {
    QFileInfo info(path);
    QDir().mkpath(info.absolutePath());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text |
                   QIODevice::Truncate)) {
        return false;
    }
    QStringList keys = root_.keys();
    keys.sort();
    for (const QString &key : keys) {
        file.write(key.toUtf8() + "=" + escapeIni(root_[key]).toUtf8() + "\n");
    }
    if (!root_.isEmpty() && !sections_.isEmpty()) {
        file.write("\n");
    }
    QStringList sections = sections_.keys();
    sections.sort();
    bool first = true;
    for (const QString &section : sections) {
        if (!first) {
            file.write("\n");
        }
        first = false;
        file.write("[" + section.toUtf8() + "]\n");
        const auto values = sections_[section];
        for (auto it = values.constBegin(); it != values.constEnd(); ++it) {
            file.write(QByteArray::number(it.key()) + "=" +
                       escapeIni(it.value()).toUtf8() + "\n");
        }
    }
    return true;
}

QString IniFile::value(const QString &key, const QString &fallback) const {
    return root_.value(key, fallback);
}

void IniFile::setValue(const QString &key, const QString &value) {
    root_[key] = value;
}

QStringList IniFile::list(const QString &section) const {
    QStringList result;
    const auto values = sections_.value(section);
    for (auto it = values.constBegin(); it != values.constEnd(); ++it) {
        result << it.value();
    }
    return result;
}

void IniFile::setList(const QString &section, const QStringList &values) {
    sections_.remove(section);
    for (int i = 0; i < values.size(); ++i) {
        sections_[section][i] = values[i];
    }
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    buildUi();
    loadAll();
    const bool enabled = ensureUnikeyEnabled();
    refreshStatus();
    QStringList notes;
    if (enabled) {
        reloadFcitxConfig();
        QProcess::startDetached(
            QStringLiteral("fcitx5-remote"),
            QStringList{QStringLiteral("-s"), QStringLiteral("unikey")});
        notes << QStringLiteral("Đã thêm và chuyển sang Unikey.");
    }
    const QString gnomePanelNote = enableGnomeInputMethodPanel();
    if (!gnomePanelNote.isEmpty()) {
        notes << gnomePanelNote;
    }
    if (!notes.isEmpty() && statusLabel_) {
        statusLabel_->setText(statusLabel_->text() + QStringLiteral(" ") +
                              notes.join(QStringLiteral(" ")));
    }
    setMinimumSize(760, 560);
    resize(900, 680);
}

MainWindow::~MainWindow() = default;

void MainWindow::buildUi() {
    auto *tabs = new QTabWidget(this);
    tabs->addTab(buildOverviewTab(), QStringLiteral("Tổng quan"));
    tabs->addTab(buildSettingsTab(), QStringLiteral("Cài đặt gõ"));
    tabs->addTab(buildAppModeTab(), QStringLiteral("Ứng dụng"));
    tabs->addTab(buildMacroTab(), QStringLiteral("Macro"));
    tabs->addTab(buildKeymapTab(), QStringLiteral("Keymap"));
    setCentralWidget(tabs);
    setWindowTitle(QStringLiteral("Unikey Center"));
}

QWidget *MainWindow::buildOverviewTab() {
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    auto *title =
        new QLabel(QStringLiteral("<h2>Unikey Center</h2><p>Gõ tiếng Việt "
                                  "all-in-one cho Fcitx 5 trên Fedora.</p>"),
                   page);
    title->setTextFormat(Qt::RichText);
    title->setWordWrap(true);
    layout->addWidget(title);

    statusLabel_ = new QLabel(page);
    statusLabel_->setWordWrap(true);
    layout->addWidget(statusLabel_);

    auto *buttons = new QHBoxLayout;
    auto *switchButton =
        new QPushButton(QStringLiteral("Chuyển sang Unikey"), page);
    auto *restartButton =
        new QPushButton(QStringLiteral("Khởi động lại Fcitx"), page);
    auto *checkButton =
        new QPushButton(QStringLiteral("Kiểm tra cập nhật"), page);
    releaseButton_ = new QPushButton(QStringLiteral("Mở bản phát hành"), page);
    releaseButton_->setEnabled(false);
    buttons->addWidget(switchButton);
    buttons->addWidget(restartButton);
    buttons->addWidget(checkButton);
    buttons->addWidget(releaseButton_);
    buttons->addStretch();
    layout->addLayout(buttons);

    updateLabel_ =
        new QLabel(QStringLiteral("Bản cập nhật được kiểm tra từ GitHub "
                                  "Releases của vantanminh/fcitx5-unikey."),
                   page);
    updateLabel_->setWordWrap(true);
    layout->addWidget(updateLabel_);

    auto *note = new QLabel(
        QStringLiteral("Gợi ý Fedora: chế độ mặc định mới commit trực tiếp để "
                       "không còn gạch chân, giữ gợi ý địa chỉ web, không lộ "
                       "mật khẩu trong terminal và không phá slash command."),
        page);
    note->setWordWrap(true);
    layout->addWidget(note);
    layout->addStretch();

    connect(switchButton, &QPushButton::clicked, this,
            &MainWindow::switchToUnikey);
    connect(restartButton, &QPushButton::clicked, this,
            &MainWindow::restartFcitx);
    connect(checkButton, &QPushButton::clicked, this,
            &MainWindow::checkUpdates);
    connect(releaseButton_, &QPushButton::clicked, this,
            &MainWindow::openReleasePage);
    return page;
}

QWidget *MainWindow::buildSettingsTab() {
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    auto *form = new QFormLayout;

    inputMethodBox_ = new QComboBox(page);
    inputMethodBox_->addItems(inputMethods);
    charsetBox_ = new QComboBox(page);
    charsetBox_->addItems(charsets);
    inputModeBox_ = new QComboBox(page);
    inputModeBox_->addItems(inputModes);
    preeditStyleBox_ = new QComboBox(page);
    preeditStyleBox_->addItems(preeditStyles);
    directDelaySpin_ = new QSpinBox(page);
    directDelaySpin_->setRange(0, 500);
    directDelaySpin_->setSuffix(QStringLiteral(" ms"));
    modeSwitchKeyEdit_ = new QLineEdit(page);
    restoreKeyEdit_ = new QLineEdit(page);

    form->addRow(QStringLiteral("Kiểu gõ"), inputMethodBox_);
    form->addRow(QStringLiteral("Bảng mã"), charsetBox_);
    form->addRow(QStringLiteral("Chế độ nhập"), inputModeBox_);
    form->addRow(QStringLiteral("Kiểu preedit"), preeditStyleBox_);
    form->addRow(QStringLiteral("Độ trễ backspace"), directDelaySpin_);
    form->addRow(QStringLiteral("Phím đổi chế độ"), modeSwitchKeyEdit_);
    form->addRow(QStringLiteral("Phím khôi phục phím gốc"), restoreKeyEdit_);
    layout->addLayout(form);

    smartModeCheck_ = new QCheckBox(
        QStringLiteral("Tự nhận diện ô mật khẩu, URL, email, số và terminal"),
        page);
    spellCheck_ = new QCheckBox(QStringLiteral("Kiểm tra chính tả"), page);
    macroCheck_ = new QCheckBox(QStringLiteral("Bật macro"), page);
    processWCheck_ = new QCheckBox(QStringLiteral("Xử lý W ở đầu từ"), page);
    autoRestoreCheck_ = new QCheckBox(
        QStringLiteral("Tự khôi phục phím với từ không hợp lệ"), page);
    modernStyleCheck_ =
        new QCheckBox(QStringLiteral("Dùng kiểu mới oà, uý"), page);
    freeMarkingCheck_ =
        new QCheckBox(QStringLiteral("Cho phép gõ tự do"), page);
    surroundingTextCheck_ = new QCheckBox(
        QStringLiteral("Khôi phục trạng thái từ surrounding text"), page);
    modifySurroundingCheck_ = new QCheckBox(
        QStringLiteral("Cho phép sửa chữ đã commit (thử nghiệm)"), page);
    for (auto *check :
         {smartModeCheck_, spellCheck_, macroCheck_, processWCheck_,
          autoRestoreCheck_, modernStyleCheck_, freeMarkingCheck_,
          surroundingTextCheck_, modifySurroundingCheck_}) {
        layout->addWidget(check);
    }

    auto *buttons = new QHBoxLayout;
    auto *saveButton =
        new QPushButton(QStringLiteral("Lưu và khởi động lại Fcitx"), page);
    auto *reloadButton = new QPushButton(QStringLiteral("Tải lại"), page);
    buttons->addStretch();
    buttons->addWidget(reloadButton);
    buttons->addWidget(saveButton);
    layout->addLayout(buttons);
    layout->addStretch();

    connect(saveButton, &QPushButton::clicked, this, [this]() {
        saveConfig();
        restartFcitx();
    });
    connect(reloadButton, &QPushButton::clicked, this, &MainWindow::loadConfig);
    return page;
}

QWidget *MainWindow::buildAppModeTab() {
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    auto *label = new QLabel(QStringLiteral("Quy tắc app=mode. Tên app được so "
                                            "khớp không phân biệt hoa thường."),
                             page);
    label->setWordWrap(true);
    layout->addWidget(label);

    appModeTable_ = new QTableWidget(0, 2, page);
    appModeTable_->setHorizontalHeaderLabels(
        {QStringLiteral("Ứng dụng"), QStringLiteral("Chế độ")});
    appModeTable_->horizontalHeader()->setStretchLastSection(true);
    layout->addWidget(appModeTable_);

    auto *buttons = new QHBoxLayout;
    auto *addButton = new QPushButton(QStringLiteral("Thêm"), page);
    auto *removeButton = new QPushButton(QStringLiteral("Xóa"), page);
    auto *saveButton = new QPushButton(QStringLiteral("Lưu cấu hình"), page);
    buttons->addWidget(addButton);
    buttons->addWidget(removeButton);
    buttons->addStretch();
    buttons->addWidget(saveButton);
    layout->addLayout(buttons);

    connect(addButton, &QPushButton::clicked, this,
            [this]() { addAppModeRow(); });
    connect(removeButton, &QPushButton::clicked, this, [this]() {
        const int row = appModeTable_->currentRow();
        if (row >= 0) {
            appModeTable_->removeRow(row);
        }
    });
    connect(saveButton, &QPushButton::clicked, this, [this]() {
        saveConfig();
        reloadFcitxConfig();
        QMessageBox::information(this, QStringLiteral("Unikey Center"),
                                 QStringLiteral("Đã lưu cấu hình."));
    });
    return page;
}

QWidget *MainWindow::buildMacroTab() {
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    macroTable_ = new QTableWidget(0, 2, page);
    macroTable_->setHorizontalHeaderLabels(
        {QStringLiteral("Macro"), QStringLiteral("Thay bằng")});
    macroTable_->horizontalHeader()->setStretchLastSection(true);
    layout->addWidget(macroTable_);

    auto *buttons = new QHBoxLayout;
    auto *addButton = new QPushButton(QStringLiteral("Thêm"), page);
    auto *removeButton = new QPushButton(QStringLiteral("Xóa"), page);
    auto *importButton = new QPushButton(QStringLiteral("Nhập..."), page);
    auto *exportButton = new QPushButton(QStringLiteral("Xuất..."), page);
    auto *saveButton = new QPushButton(QStringLiteral("Lưu macro"), page);
    buttons->addWidget(addButton);
    buttons->addWidget(removeButton);
    buttons->addWidget(importButton);
    buttons->addWidget(exportButton);
    buttons->addStretch();
    buttons->addWidget(saveButton);
    layout->addLayout(buttons);

    connect(addButton, &QPushButton::clicked, this,
            [this]() { addMacroRow(); });
    connect(removeButton, &QPushButton::clicked, this, [this]() {
        const int row = macroTable_->currentRow();
        if (row >= 0) {
            macroTable_->removeRow(row);
        }
    });
    connect(importButton, &QPushButton::clicked, this, [this]() {
        const QString file =
            QFileDialog::getOpenFileName(this, QStringLiteral("Nhập macro"));
        if (file.isEmpty()) {
            return;
        }
        CMacroTable table;
        table.init();
        if (table.loadFromFile(file.toUtf8().constData()) == 0) {
            macroTable_->setRowCount(0);
            for (int i = 0; i < table.getCount(); ++i) {
                addMacroRow(macroToString(table.getKey(i)),
                            macroToString(table.getText(i)));
            }
        } else {
            QMessageBox::warning(this, QStringLiteral("Unikey Center"),
                                 QStringLiteral("Không đọc được tệp macro."));
        }
    });
    connect(exportButton, &QPushButton::clicked, this, [this]() {
        const QString file = QFileDialog::getSaveFileName(
            this, QStringLiteral("Xuất macro"), QStringLiteral("macro"));
        if (!file.isEmpty() && saveMacros()) {
            QFile::copy(macroPath(), file);
        }
    });
    connect(saveButton, &QPushButton::clicked, this, [this]() {
        if (saveMacros()) {
            reloadFcitxConfig();
            QMessageBox::information(this, QStringLiteral("Unikey Center"),
                                     QStringLiteral("Đã lưu macro."));
        }
    });
    return page;
}

QWidget *MainWindow::buildKeymapTab() {
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    auto *label =
        new QLabel(QStringLiteral("Mỗi dòng có dạng phím=lệnh, ví dụ s=Tone1. "
                                  "Xem tài liệu keymap của Unikey."),
                   page);
    label->setWordWrap(true);
    layout->addWidget(label);
    keymapEdit_ = new QPlainTextEdit(page);
    keymapEdit_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    layout->addWidget(keymapEdit_);
    auto *buttons = new QHBoxLayout;
    auto *reloadButton = new QPushButton(QStringLiteral("Tải lại"), page);
    auto *saveButton = new QPushButton(QStringLiteral("Lưu keymap"), page);
    buttons->addStretch();
    buttons->addWidget(reloadButton);
    buttons->addWidget(saveButton);
    layout->addLayout(buttons);
    connect(reloadButton, &QPushButton::clicked, this, &MainWindow::loadKeymap);
    connect(saveButton, &QPushButton::clicked, this, [this]() {
        if (saveKeymap()) {
            reloadFcitxConfig();
            QMessageBox::information(this, QStringLiteral("Unikey Center"),
                                     QStringLiteral("Đã lưu keymap."));
        }
    });
    return page;
}

void MainWindow::loadAll() {
    loadConfig();
    loadMacros();
    loadKeymap();
}

void MainWindow::loadConfig() {
    ini_.load(configPath());
    setComboValue(inputMethodBox_, ini_.value(QStringLiteral("InputMethod"),
                                              QStringLiteral("Telex")));
    setComboValue(charsetBox_, ini_.value(QStringLiteral("OutputCharset"),
                                          QStringLiteral("Unicode")));
    setComboValue(inputModeBox_,
                  ini_.value(QStringLiteral("InputMode"),
                             QStringLiteral("Surrounding Text")));
    setComboValue(preeditStyleBox_, ini_.value(QStringLiteral("PreeditStyle"),
                                               QStringLiteral("Underline")));
    smartModeCheck_->setChecked(
        boolValue(ini_.value(QStringLiteral("SmartInputMode")), true));
    spellCheck_->setChecked(
        boolValue(ini_.value(QStringLiteral("SpellCheck")), true));
    macroCheck_->setChecked(
        boolValue(ini_.value(QStringLiteral("Macro")), true));
    processWCheck_->setChecked(
        boolValue(ini_.value(QStringLiteral("ProcessWAtBegin")), true));
    autoRestoreCheck_->setChecked(
        boolValue(ini_.value(QStringLiteral("AutoNonVnRestore")), true));
    modernStyleCheck_->setChecked(
        boolValue(ini_.value(QStringLiteral("ModernStyle")), false));
    freeMarkingCheck_->setChecked(
        boolValue(ini_.value(QStringLiteral("FreeMarking")), true));
    surroundingTextCheck_->setChecked(
        boolValue(ini_.value(QStringLiteral("SurroundingText")), true));
    modifySurroundingCheck_->setChecked(
        boolValue(ini_.value(QStringLiteral("ModifySurroundingText")), false));
    directDelaySpin_->setValue(
        ini_.value(QStringLiteral("DirectCommitDelay"), QStringLiteral("0"))
            .toInt());
    modeSwitchKeyEdit_->setText(
        ini_.list(QStringLiteral("InputModeSwitchKey"))
            .value(0, QStringLiteral("Control+asciitilde")));
    restoreKeyEdit_->setText(ini_.list(QStringLiteral("RestoreKey")).value(0));

    appModeTable_->setRowCount(0);
    const QStringList entries = ini_.list(QStringLiteral("AppModes"));
    for (const QString &entry : entries) {
        const int equal = entry.indexOf(QLatin1Char('='));
        if (equal > 0) {
            addAppModeRow(entry.left(equal), entry.mid(equal + 1));
        }
    }
}

void MainWindow::saveConfig() {
    ini_.setValue(QStringLiteral("InputMethod"),
                  inputMethodBox_->currentText());
    ini_.setValue(QStringLiteral("OutputCharset"), charsetBox_->currentText());
    ini_.setValue(QStringLiteral("InputMode"), inputModeBox_->currentText());
    ini_.setValue(QStringLiteral("PreeditStyle"),
                  preeditStyleBox_->currentText());
    ini_.setValue(QStringLiteral("SmartInputMode"),
                  boolText(smartModeCheck_->isChecked()));
    ini_.setValue(QStringLiteral("SpellCheck"),
                  boolText(spellCheck_->isChecked()));
    ini_.setValue(QStringLiteral("Macro"), boolText(macroCheck_->isChecked()));
    ini_.setValue(QStringLiteral("ProcessWAtBegin"),
                  boolText(processWCheck_->isChecked()));
    ini_.setValue(QStringLiteral("AutoNonVnRestore"),
                  boolText(autoRestoreCheck_->isChecked()));
    ini_.setValue(QStringLiteral("ModernStyle"),
                  boolText(modernStyleCheck_->isChecked()));
    ini_.setValue(QStringLiteral("FreeMarking"),
                  boolText(freeMarkingCheck_->isChecked()));
    ini_.setValue(QStringLiteral("SurroundingText"),
                  boolText(surroundingTextCheck_->isChecked()));
    ini_.setValue(QStringLiteral("ModifySurroundingText"),
                  boolText(modifySurroundingCheck_->isChecked()));
    ini_.setValue(QStringLiteral("DirectCommitDelay"),
                  QString::number(directDelaySpin_->value()));
    ini_.setList(QStringLiteral("InputModeSwitchKey"),
                 modeSwitchKeyEdit_->text().isEmpty()
                     ? QStringList{}
                     : QStringList{modeSwitchKeyEdit_->text()});
    ini_.setList(QStringLiteral("RestoreKey"),
                 restoreKeyEdit_->text().isEmpty()
                     ? QStringList{}
                     : QStringList{restoreKeyEdit_->text()});

    QStringList appModes;
    for (int row = 0; row < appModeTable_->rowCount(); ++row) {
        auto *appItem = appModeTable_->item(row, 0);
        auto *modeWidget =
            qobject_cast<QComboBox *>(appModeTable_->cellWidget(row, 1));
        if (!appItem || appItem->text().trimmed().isEmpty() || !modeWidget) {
            continue;
        }
        appModes << appItem->text().trimmed() + QLatin1Char('=') +
                        inputModeKeys.value(modeWidget->currentIndex());
    }
    ini_.setList(QStringLiteral("AppModes"), appModes);
    if (!ini_.save(configPath())) {
        QMessageBox::warning(
            this, QStringLiteral("Unikey Center"),
            QStringLiteral("Không ghi được cấu hình unikey.conf."));
    }
}

void MainWindow::loadMacros() {
    macroTable_->setRowCount(0);
    CMacroTable table;
    table.init();
    if (table.loadFromFile(macroPath().toUtf8().constData()) == 0) {
        for (int i = 0; i < table.getCount(); ++i) {
            addMacroRow(macroToString(table.getKey(i)),
                        macroToString(table.getText(i)));
        }
    }
}

bool MainWindow::saveMacros() {
    CMacroTable table;
    table.init();
    for (int row = 0; row < macroTable_->rowCount(); ++row) {
        auto *keyItem = macroTable_->item(row, 0);
        auto *textItem = macroTable_->item(row, 1);
        if (!keyItem || !textItem || keyItem->text().isEmpty()) {
            continue;
        }
        table.addItem(keyItem->text().toUtf8().constData(),
                      textItem->text().toUtf8().constData(),
                      CONV_CHARSET_XUTF8);
    }
    QDir().mkpath(unikeyDataDir());
    if (table.writeToFile(macroPath().toUtf8().constData()) != 0) {
        QMessageBox::warning(this, QStringLiteral("Unikey Center"),
                             QStringLiteral("Không ghi được tệp macro."));
        return false;
    }
    return true;
}

void MainWindow::loadKeymap() {
    QFile file(keymapPath());
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        keymapEdit_->setPlainText(QString::fromUtf8(file.readAll()));
    } else {
        keymapEdit_->clear();
    }
}

bool MainWindow::saveKeymap() {
    QDir().mkpath(unikeyDataDir());
    QFile file(keymapPath());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text |
                   QIODevice::Truncate)) {
        QMessageBox::warning(this, QStringLiteral("Unikey Center"),
                             QStringLiteral("Không ghi được keymap."));
        return false;
    }
    file.write(keymapEdit_->toPlainText().toUtf8());
    return true;
}

bool MainWindow::ensureUnikeyEnabled() {
    const QString profilePath = configDir() + QStringLiteral("/profile");
    QFile file(profilePath);
    QString content;
    if (file.exists()) {
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            return false;
        }
        content = QString::fromUtf8(file.readAll());
        file.close();
        if (content.contains(
                QRegularExpression(QStringLiteral("^Name\\s*=\\s*unikey\\s*$"),
                                   QRegularExpression::MultilineOption))) {
            return false;
        }
    } else {
        content = QStringLiteral("[Groups/0]\n"
                                 "Name=Default\n"
                                 "Default Layout=us\n"
                                 "DefaultIM=keyboard-us\n\n"
                                 "[Groups/0/Items/0]\n"
                                 "Name=keyboard-us\n"
                                 "Layout=\n\n"
                                 "[GroupOrder]\n"
                                 "0=Default\n");
    }

    int nextItem = 0;
    const QRegularExpression itemExpression(
        QStringLiteral("^\\[Groups/0/Items/(\\d+)\\]"),
        QRegularExpression::MultilineOption);
    auto matchIterator = itemExpression.globalMatch(content);
    while (matchIterator.hasNext()) {
        const auto match = matchIterator.next();
        nextItem = std::max(nextItem, match.captured(1).toInt() + 1);
    }
    if (!content.contains(QStringLiteral("[Groups/0/Items/0]"))) {
        content = QStringLiteral("[Groups/0]\n"
                                 "Name=Default\n"
                                 "Default Layout=us\n"
                                 "DefaultIM=keyboard-us\n\n"
                                 "[Groups/0/Items/0]\n"
                                 "Name=keyboard-us\n"
                                 "Layout=\n\n"
                                 "[GroupOrder]\n"
                                 "0=Default\n");
        nextItem = 1;
    }

    const QString block =
        QStringLiteral("[Groups/0/Items/%1]\nName=unikey\nLayout=\n\n")
            .arg(nextItem);
    const int groupOrder = content.indexOf(QStringLiteral("[GroupOrder]"));
    if (groupOrder >= 0) {
        content.insert(groupOrder, block);
    } else {
        if (!content.endsWith(QLatin1Char('\n'))) {
            content.append(QLatin1Char('\n'));
        }
        content.append(QLatin1Char('\n') + block +
                       QStringLiteral("[GroupOrder]\n0=Default\n"));
    }

    QDir().mkpath(configDir());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text |
                   QIODevice::Truncate)) {
        return false;
    }
    file.write(content.toUtf8());
    return true;
}

void MainWindow::refreshStatus() {
    QProcess process;
    process.start(QStringLiteral("fcitx5-remote"), QStringList{});
    const bool finished = process.waitForFinished(1200);
    const QString state =
        finished && process.exitCode() == 0
            ? QStringLiteral("Fcitx 5 đang chạy.")
            : QStringLiteral("Không kiểm tra được Fcitx 5. Hãy khởi động lại "
                             "Fcitx sau khi cài đặt.");
    statusLabel_->setText(state + QStringLiteral(" Cấu hình: ") + configPath());
}

void MainWindow::switchToUnikey() {
    QProcess::startDetached(
        QStringLiteral("fcitx5-remote"),
        QStringList{QStringLiteral("-s"), QStringLiteral("unikey")});
    QMessageBox::information(
        this, QStringLiteral("Unikey Center"),
        QStringLiteral("Đã yêu cầu Fcitx chuyển sang Unikey."));
}

QString MainWindow::enableGnomeInputMethodPanel() {
    const QString desktop = qEnvironmentVariable("XDG_CURRENT_DESKTOP");
    const QString sessionType = qEnvironmentVariable("XDG_SESSION_TYPE");
    if (!desktop.contains(QStringLiteral("GNOME"), Qt::CaseInsensitive) ||
        sessionType.compare(QStringLiteral("wayland"), Qt::CaseInsensitive) !=
            0) {
        return {};
    }

    const QString uuid = QStringLiteral("kimpanel@kde.org");
    if (!QFileInfo::exists(
            QStringLiteral("/usr/share/gnome-shell/extensions/") + uuid +
            QStringLiteral("/metadata.json"))) {
        return {};
    }

    QProcess list;
    list.start(
        QStringLiteral("gnome-extensions"),
        QStringList{QStringLiteral("list"), QStringLiteral("--enabled")});
    if (!list.waitForFinished(1500)) {
        list.kill();
        list.waitForFinished(500);
    } else if (list.exitCode() == 0 &&
               QString::fromUtf8(list.readAllStandardOutput())
                   .split(QLatin1Char('\n'))
                   .contains(uuid)) {
        return {};
    }

    QProcess enable;
    enable.start(QStringLiteral("gnome-extensions"),
                 QStringList{QStringLiteral("enable"), uuid});
    if (!enable.waitForFinished(2000)) {
        enable.kill();
        enable.waitForFinished(500);
    } else if (enable.exitCode() == 0) {
        return QStringLiteral(
            "Đã bật Input Method Panel để popup Fcitx hoạt động trong GNOME "
            "Wayland.");
    }

    QProcess get;
    get.start(QStringLiteral("gsettings"),
              QStringList{QStringLiteral("get"),
                          QStringLiteral("org.gnome.shell"),
                          QStringLiteral("enabled-extensions")});
    QString enabledExtensions;
    if (!get.waitForFinished(1500)) {
        get.kill();
        get.waitForFinished(500);
    } else if (get.exitCode() == 0) {
        enabledExtensions =
            QString::fromUtf8(get.readAllStandardOutput()).trimmed();
    }

    if (!enabledExtensions.isEmpty() && !enabledExtensions.contains(uuid) &&
        enabledExtensions.endsWith(QLatin1Char(']'))) {
        const QString quotedUuid =
            QStringLiteral("'") + uuid + QStringLiteral("'");
        if (enabledExtensions == QStringLiteral("[]") ||
            enabledExtensions == QStringLiteral("@as []")) {
            enabledExtensions =
                QStringLiteral("[") + quotedUuid + QStringLiteral("]");
        } else {
            enabledExtensions.insert(enabledExtensions.size() - 1,
                                     QStringLiteral(", ") + quotedUuid);
        }
        QProcess set;
        set.start(QStringLiteral("gsettings"),
                  QStringList{
                      QStringLiteral("set"), QStringLiteral("org.gnome.shell"),
                      QStringLiteral("enabled-extensions"), enabledExtensions});
        if (!set.waitForFinished(1500)) {
            set.kill();
            set.waitForFinished(500);
        } else if (set.exitCode() == 0) {
            return QStringLiteral(
                "Đã cấu hình Input Method Panel cho GNOME Wayland; hãy đăng "
                "xuất và đăng nhập lại một lần để GNOME Shell nạp extension.");
        }
    }

    return QStringLiteral(
        "Input Method Panel đã được cài kèm gói, nhưng GNOME Shell chưa nạp "
        "extension; hãy đăng xuất và đăng nhập lại một lần để hoàn tất.");
}

void MainWindow::reloadFcitxConfig() {
    QProcess::startDetached(QStringLiteral("fcitx5-remote"),
                            QStringList{QStringLiteral("-r")});
}

void MainWindow::restartFcitx() {
    QProcess process;
    process.start(QStringLiteral("systemctl"),
                  QStringList{QStringLiteral("--user"),
                              QStringLiteral("restart"),
                              QStringLiteral("fcitx5")});
    process.waitForFinished(3000);
    if (process.exitCode() != 0) {
        QProcess::startDetached(QStringLiteral("fcitx5"),
                                QStringList{QStringLiteral("-rd")});
    }
    refreshStatus();
}

void MainWindow::checkUpdates() {
    updateLabel_->setText(QStringLiteral("Đang kiểm tra cập nhật..."));
    QNetworkRequest request(
        QUrl(QStringLiteral("https://api.github.com/repos/vantanminh/"
                            "fcitx5-unikey/releases/latest")));
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("unikey-center/") +
                          QString::fromUtf8(UNIKEY_CENTER_VERSION));
    QNetworkReply *reply = network_.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            updateLabel_->setText(
                QStringLiteral("Không kiểm tra được cập nhật: ") +
                reply->errorString());
            return;
        }
        const auto document = QJsonDocument::fromJson(reply->readAll());
        const QString tag =
            document.object().value(QStringLiteral("tag_name")).toString();
        latestReleaseUrl_ = document.object()
                                .value(QStringLiteral("html_url"))
                                .toString(latestReleaseUrl_);
        const QString normalized =
            tag.startsWith(QLatin1Char('v')) ? tag.mid(1) : tag;
        const auto latest = QVersionNumber::fromString(normalized);
        const auto current = QVersionNumber::fromString(
            QString::fromUtf8(UNIKEY_CENTER_VERSION));
        if (!latest.isNull() && QVersionNumber::compare(latest, current) > 0) {
            updateLabel_->setText(
                QStringLiteral(
                    "Có bản mới %1. Mở bản phát hành để tải RPM Fedora.")
                    .arg(tag));
        } else {
            updateLabel_->setText(
                QStringLiteral("Bạn đang dùng bản mới nhất (%1).")
                    .arg(QString::fromUtf8(UNIKEY_CENTER_VERSION)));
        }
        releaseButton_->setEnabled(true);
    });
}

void MainWindow::openReleasePage() {
    QDesktopServices::openUrl(QUrl(latestReleaseUrl_));
}

void MainWindow::addMacroRow(const QString &macro, const QString &text) {
    const int row = macroTable_->rowCount();
    macroTable_->insertRow(row);
    macroTable_->setItem(row, 0, new QTableWidgetItem(macro));
    macroTable_->setItem(row, 1, new QTableWidgetItem(text));
}

void MainWindow::addAppModeRow(const QString &app, const QString &mode) {
    const int row = appModeTable_->rowCount();
    appModeTable_->insertRow(row);
    appModeTable_->setItem(row, 0, new QTableWidgetItem(app));
    auto *box = new QComboBox(appModeTable_);
    box->addItems(inputModes);
    int index = inputModeKeys.indexOf(mode);
    if (index < 0) {
        index = inputModes.indexOf(mode);
    }
    box->setCurrentIndex(index >= 0 ? index : 0);
    appModeTable_->setCellWidget(row, 1, box);
}

QString MainWindow::configDir() const {
    return QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) +
           QStringLiteral("/fcitx5");
}

QString MainWindow::configPath() const {
    return configDir() + QStringLiteral("/conf/unikey.conf");
}

QString MainWindow::unikeyDataDir() const {
    return configDir() + QStringLiteral("/unikey");
}

QString MainWindow::macroPath() const {
    return unikeyDataDir() + QStringLiteral("/macro");
}

QString MainWindow::keymapPath() const {
    return unikeyDataDir() + QStringLiteral("/keymap.txt");
}

QString MainWindow::macroToString(const StdVnChar *text) const {
    if (!text) {
        return {};
    }
    char output[MAX_MACRO_TEXT_LEN * 3] = {};
    int inLen = -1;
    int outLen = sizeof(output);
    if (VnConvert(CONV_CHARSET_VNSTANDARD, CONV_CHARSET_XUTF8,
                  reinterpret_cast<UKBYTE *>(const_cast<StdVnChar *>(text)),
                  reinterpret_cast<UKBYTE *>(output), &inLen, &outLen) != 0) {
        return {};
    }
    return QString::fromUtf8(output);
}

} // namespace UnikeyCenter
