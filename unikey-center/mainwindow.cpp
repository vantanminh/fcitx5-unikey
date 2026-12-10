/*
 * SPDX-FileCopyrightText: 2026 Văn Tấn Minh
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "mainwindow.h"
#include "charset.h"
#include "vnconv.h"
#include <QApplication>
#include <QCryptographicHash>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QListWidget>
#include <QMessageBox>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTimer>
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

QFrame *settingsCard(const QString &title, const QString &description,
                     QWidget *parent, QVBoxLayout **body) {
    auto *card = new QFrame(parent);
    card->setObjectName(QStringLiteral("settingsCard"));
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(12);

    auto *titleLabel = new QLabel(title, card);
    titleLabel->setObjectName(QStringLiteral("settingsCardTitle"));
    layout->addWidget(titleLabel);

    if (!description.isEmpty()) {
        auto *descriptionLabel = new QLabel(description, card);
        descriptionLabel->setObjectName(QStringLiteral("settingsCardHint"));
        descriptionLabel->setWordWrap(true);
        layout->addWidget(descriptionLabel);
    }
    *body = layout;
    return card;
}

QWidget *settingsField(const QString &label, QWidget *editor,
                       const QString &hint) {
    auto *wrap = new QWidget;
    wrap->setObjectName(QStringLiteral("settingsField"));
    auto *layout = new QVBoxLayout(wrap);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(5);

    auto *labelWidget = new QLabel(label, wrap);
    labelWidget->setObjectName(QStringLiteral("settingsFieldLabel"));
    layout->addWidget(labelWidget);
    layout->addWidget(editor);

    if (!hint.isEmpty()) {
        auto *hintWidget = new QLabel(hint, wrap);
        hintWidget->setObjectName(QStringLiteral("settingsFieldHint"));
        hintWidget->setWordWrap(true);
        layout->addWidget(hintWidget);
    }
    return wrap;
}

QWidget *settingsCheckRow(QCheckBox *check, const QString &hint) {
    auto *row = new QWidget;
    row->setObjectName(QStringLiteral("settingsCheckRow"));
    auto *layout = new QVBoxLayout(row);
    layout->setContentsMargins(10, 6, 10, 6);
    layout->setSpacing(2);
    check->setObjectName(QStringLiteral("settingsCheck"));
    layout->addWidget(check);

    auto *hintLabel = new QLabel(hint, row);
    hintLabel->setObjectName(QStringLiteral("settingsCheckHint"));
    hintLabel->setWordWrap(true);
    hintLabel->setContentsMargins(27, 0, 0, 0);
    layout->addWidget(hintLabel);
    return row;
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
    setMinimumSize(900, 620);
    resize(1040, 720);
    QTimer::singleShot(600, this, &MainWindow::checkUpdates);
}

MainWindow::~MainWindow() = default;

void MainWindow::buildUi() {
    auto *central = new QWidget(this);
    auto *layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *sidebar = new QListWidget(central);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(188);
    sidebar->setSpacing(4);
    sidebar->setFocusPolicy(Qt::NoFocus);
    sidebar->addItems({QStringLiteral("Tổng quan"),
                       QStringLiteral("Cài đặt gõ"), QStringLiteral("Ứng dụng"),
                       QStringLiteral("Macro"), QStringLiteral("Keymap")});

    auto *stack = new QStackedWidget(central);
    stack->setObjectName(QStringLiteral("contentStack"));
    for (QWidget *page :
         {buildOverviewTab(), buildSettingsTab(), buildAppModeTab(),
          buildMacroTab(), buildKeymapTab()}) {
        page->setObjectName(QStringLiteral("page"));
        stack->addWidget(page);
    }

    layout->addWidget(sidebar);
    layout->addWidget(stack, 1);
    setCentralWidget(central);
    setWindowTitle(QStringLiteral("Unikey Center"));

    connect(sidebar, &QListWidget::currentRowChanged, stack,
            &QStackedWidget::setCurrentIndex);
    sidebar->setCurrentRow(0);

    qApp->setStyleSheet(QStringLiteral(R"(
QMainWindow, QWidget#contentStack, QWidget#page {
    background: #f5f7fb;
    color: #172033;
    font-family: "Inter", "Noto Sans", "Segoe UI", sans-serif;
    font-size: 10pt;
}
QListWidget#sidebar {
    background: #101828;
    border: none;
    outline: none;
    padding: 14px 10px;
}
QListWidget#sidebar::item {
    color: #cbd5e1;
    border-radius: 10px;
    margin: 2px 4px;
    padding: 12px 14px;
    font-weight: 600;
}
QListWidget#sidebar::item:hover { background: #1d2939; color: white; }
QListWidget#sidebar::item:selected { background: #2563eb; color: white; }
QWidget#page { padding: 22px; }
QLabel { background: transparent; }
QGroupBox {
    background: white;
    border: 1px solid #e4e7ec;
    border-radius: 14px;
    margin-top: 14px;
    padding: 16px 14px 12px 14px;
    font-weight: 700;
}
QGroupBox::title {
    subcontrol-origin: margin;
    subcontrol-position: top left;
    left: 14px;
    padding: 0 6px;
    color: #344054;
}
QPushButton {
    background: #eef2f6;
    border: 1px solid #d0d5dd;
    border-radius: 9px;
    color: #1d2939;
    padding: 8px 13px;
    font-weight: 600;
}
QPushButton:hover { background: #e4e7ec; }
QPushButton:pressed { background: #d0d5dd; }
QPushButton:disabled { color: #98a2b3; background: #f2f4f7; }
QPushButton#primaryButton {
    background: #2563eb;
    border-color: #2563eb;
    color: white;
}
QPushButton#primaryButton:hover { background: #1d4ed8; }
QPushButton#primaryButton:pressed { background: #1e40af; }
QLineEdit, QComboBox, QSpinBox, QPlainTextEdit, QTableWidget {
    background: white;
    border: 1px solid #d0d5dd;
    border-radius: 8px;
    padding: 5px 8px;
    selection-background-color: #bfdbfe;
}
QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QPlainTextEdit:focus,
QTableWidget:focus { border-color: #2563eb; }
QTableWidget { gridline-color: #eaecf0; alternate-background-color: #f9fafb; }
QHeaderView::section {
    background: #f2f4f7;
    border: none;
    border-bottom: 1px solid #d0d5dd;
    padding: 7px;
    font-weight: 700;
}
QCheckBox { spacing: 8px; padding: 3px; }
QProgressBar {
    background: #e4e7ec;
    border: none;
    border-radius: 6px;
    height: 12px;
    text-align: center;
    color: transparent;
}
QProgressBar::chunk { background: #2563eb; border-radius: 6px; }
QScrollArea#settingsScroll {
    background: transparent;
    border: none;
}
QWidget#settingsContent { background: transparent; }
QFrame#settingsHero {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
        stop:0 #eff6ff, stop:0.62 #eef2ff, stop:1 #f0fdf4);
    border: 1px solid #bfdbfe;
    border-radius: 16px;
}
QLabel#settingsBadge {
    background: #dbeafe;
    border: 1px solid #93c5fd;
    border-radius: 12px;
    color: #1d4ed8;
    font-size: 8pt;
    font-weight: 700;
    padding: 5px 10px;
}
QFrame#settingsCard {
    background: white;
    border: 1px solid #e4e7ec;
    border-radius: 16px;
}
QLabel#settingsCardTitle {
    color: #101828;
    font-size: 11pt;
    font-weight: 700;
}
QLabel#settingsCardHint {
    color: #667085;
    font-size: 9pt;
    margin-bottom: 2px;
}
QWidget#settingsField {
    background: #f8fafc;
    border: 1px solid #edf0f5;
    border-radius: 10px;
}
QLabel#settingsFieldLabel {
    color: #344054;
    font-size: 9pt;
    font-weight: 700;
}
QLabel#settingsFieldHint {
    color: #667085;
    font-size: 8pt;
}
QWidget#settingsCheckRow {
    background: transparent;
    border-radius: 9px;
}
QWidget#settingsCheckRow:hover { background: #f8fafc; }
QCheckBox#settingsCheck {
    color: #1d2939;
    font-weight: 600;
    spacing: 8px;
}
QLabel#settingsCheckHint {
    color: #667085;
    font-size: 8pt;
}
QScrollBar:vertical {
    background: transparent;
    border: none;
    width: 10px;
    margin: 2px;
}
QScrollBar::handle:vertical {
    background: #cbd5e1;
    border-radius: 5px;
    min-height: 32px;
}
QScrollBar::handle:vertical:hover { background: #94a3b8; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
QTabWidget::pane { border: none; }
)"));
}

QWidget *MainWindow::buildOverviewTab() {
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(14);

    auto *title = new QLabel(
        QStringLiteral("<h1 style='margin:0;color:#101828'>Unikey Center</h1>"
                       "<p style='color:#667085'>Bộ gõ tiếng Việt all-in-one "
                       "cho Fcitx 5 trên Fedora.</p>"),
        page);
    title->setTextFormat(Qt::RichText);
    title->setWordWrap(true);
    layout->addWidget(title);

    auto *statusCard = new QGroupBox(QStringLiteral("Trạng thái"), page);
    auto *statusLayout = new QVBoxLayout(statusCard);
    statusLabel_ = new QLabel(statusCard);
    statusLabel_->setWordWrap(true);
    statusLayout->addWidget(statusLabel_);

    auto *buttons = new QHBoxLayout;
    auto *switchButton =
        new QPushButton(QStringLiteral("Chuyển sang Unikey"), statusCard);
    switchButton->setObjectName(QStringLiteral("primaryButton"));
    auto *restartButton =
        new QPushButton(QStringLiteral("Khởi động lại Fcitx"), statusCard);
    buttons->addWidget(switchButton);
    buttons->addWidget(restartButton);
    buttons->addStretch();
    statusLayout->addLayout(buttons);
    layout->addWidget(statusCard);

    auto *updateCard = new QGroupBox(QStringLiteral("Cập nhật"), page);
    auto *updateLayout = new QVBoxLayout(updateCard);
    updateLabel_ = new QLabel(
        QStringLiteral("Đang chuẩn bị kiểm tra bản cập nhật..."), updateCard);
    updateLabel_->setWordWrap(true);
    updateLayout->addWidget(updateLabel_);

    updateProgress_ = new QProgressBar(updateCard);
    updateProgress_->setRange(0, 100);
    updateProgress_->setValue(0);
    updateProgress_->hide();
    updateLayout->addWidget(updateProgress_);

    auto *updateButtons = new QHBoxLayout;
    auto *checkButton =
        new QPushButton(QStringLiteral("Kiểm tra cập nhật"), updateCard);
    updateButton_ =
        new QPushButton(QStringLiteral("Cập nhật ngay"), updateCard);
    updateButton_->setObjectName(QStringLiteral("primaryButton"));
    updateButton_->hide();
    releaseButton_ =
        new QPushButton(QStringLiteral("Mở bản phát hành"), updateCard);
    releaseButton_->setEnabled(false);
    updateButtons->addWidget(checkButton);
    updateButtons->addWidget(updateButton_);
    updateButtons->addWidget(releaseButton_);
    updateButtons->addStretch();
    updateLayout->addLayout(updateButtons);
    layout->addWidget(updateCard);

    auto *note = new QLabel(
        QStringLiteral("Chế độ mặc định commit trực tiếp để không còn gạch "
                       "chân, giữ gợi ý địa chỉ web, không lộ mật khẩu trong "
                       "terminal và không phá slash command."),
        page);
    note->setStyleSheet(QStringLiteral("color:#667085"));
    note->setWordWrap(true);
    layout->addWidget(note);
    layout->addStretch();

    connect(switchButton, &QPushButton::clicked, this,
            &MainWindow::switchToUnikey);
    connect(restartButton, &QPushButton::clicked, this,
            &MainWindow::restartFcitx);
    connect(checkButton, &QPushButton::clicked, this,
            &MainWindow::checkUpdates);
    connect(updateButton_, &QPushButton::clicked, this,
            &MainWindow::startUpdateDownload);
    connect(releaseButton_, &QPushButton::clicked, this,
            &MainWindow::openReleasePage);
    return page;
}

QWidget *MainWindow::buildSettingsTab() {
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 24, 24, 20);
    layout->setSpacing(12);

    auto *header = new QHBoxLayout;
    auto *title = new QLabel(
        QStringLiteral("<h1 style='margin:0;color:#101828'>Cài đặt gõ</h1>"
                       "<p style='color:#667085;margin-top:4px'>Điều chỉnh "
                       "trải nghiệm gõ tiếng Việt theo cách trực quan và an "
                       "toàn cho từng ứng dụng.</p>"),
        page);
    title->setTextFormat(Qt::RichText);
    header->addWidget(title, 1);

    auto *reloadButton = new QPushButton(QStringLiteral("Tải lại"), page);
    auto *saveButton =
        new QPushButton(QStringLiteral("Lưu và khởi động lại Fcitx"), page);
    saveButton->setObjectName(QStringLiteral("primaryButton"));
    header->addWidget(reloadButton, 0, Qt::AlignTop);
    header->addWidget(saveButton, 0, Qt::AlignTop);
    layout->addLayout(header);

    auto *scroll = new QScrollArea(page);
    scroll->setObjectName(QStringLiteral("settingsScroll"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    layout->addWidget(scroll, 1);

    auto *content = new QWidget;
    content->setObjectName(QStringLiteral("settingsContent"));
    scroll->setWidget(content);
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(2, 2, 2, 10);
    contentLayout->setSpacing(14);

    auto *hero = new QFrame(content);
    hero->setObjectName(QStringLiteral("settingsHero"));
    auto *heroLayout = new QHBoxLayout(hero);
    heroLayout->setContentsMargins(18, 16, 18, 16);
    heroLayout->setSpacing(16);
    auto *heroText = new QLabel(
        QStringLiteral(
            "<div style='font-size:12pt;font-weight:700;color:#1e3a8a'>"
            "Thiết lập khuyến nghị cho Fedora</div>"
            "<div style='color:#475467;margin-top:4px'>Ưu tiên "
            "Surrounding Text, commit trực tiếp và chế độ thích "
            "ứng để giảm gạch chân, giữ autocomplete và bảo vệ ô "
            "mật khẩu.</div>"),
        hero);
    heroText->setTextFormat(Qt::RichText);
    heroText->setWordWrap(true);
    heroLayout->addWidget(heroText, 1);
    auto *badge = new QLabel(QStringLiteral("Khuyến nghị"), hero);
    badge->setObjectName(QStringLiteral("settingsBadge"));
    badge->setAlignment(Qt::AlignCenter);
    heroLayout->addWidget(badge, 0, Qt::AlignTop);
    contentLayout->addWidget(hero);

    inputMethodBox_ = new QComboBox;
    inputMethodBox_->addItems(inputMethods);
    charsetBox_ = new QComboBox;
    charsetBox_->addItems(charsets);
    inputModeBox_ = new QComboBox;
    inputModeBox_->addItems(inputModes);
    preeditStyleBox_ = new QComboBox;
    preeditStyleBox_->addItems(preeditStyles);
    directDelaySpin_ = new QSpinBox;
    directDelaySpin_->setRange(0, 500);
    directDelaySpin_->setSuffix(QStringLiteral(" ms"));
    modeSwitchKeyEdit_ = new QLineEdit;
    restoreKeyEdit_ = new QLineEdit;

    QVBoxLayout *basicBody = nullptr;
    auto *basicCard = settingsCard(
        QStringLiteral("Thiết lập nền tảng"),
        QStringLiteral("Các lựa chọn quyết định cách Unikey xử lý ký tự và "
                       "tương tác với ứng dụng."),
        content, &basicBody);
    auto *basicGrid = new QGridLayout;
    basicGrid->setHorizontalSpacing(12);
    basicGrid->setVerticalSpacing(12);
    basicGrid->setColumnStretch(0, 1);
    basicGrid->setColumnStretch(1, 1);
    basicGrid->addWidget(
        settingsField(QStringLiteral("Kiểu gõ"), inputMethodBox_,
                      QStringLiteral("Telex là lựa chọn phổ biến và dễ dùng "
                                     "nhất cho đa số người dùng.")),
        0, 0);
    basicGrid->addWidget(
        settingsField(QStringLiteral("Bảng mã"), charsetBox_,
                      QStringLiteral("Unicode phù hợp với hầu hết ứng dụng "
                                     "hiện đại trên Linux.")),
        0, 1);
    basicGrid->addWidget(
        settingsField(QStringLiteral("Chế độ nhập"), inputModeBox_,
                      QStringLiteral("Chọn cách Unikey chỉnh sửa chữ đã nhập "
                                     "trong từng môi trường.")),
        1, 0);
    basicGrid->addWidget(
        settingsField(QStringLiteral("Kiểu preedit"), preeditStyleBox_,
                      QStringLiteral("Chỉ ảnh hưởng khi chế độ Pre-edit đang "
                                     "được sử dụng.")),
        1, 1);
    basicGrid->addWidget(
        settingsField(QStringLiteral("Độ trễ backspace"), directDelaySpin_,
                      QStringLiteral("Tăng nhẹ nếu ứng dụng xử lý BackSpace "
                                     "chậm hoặc bỏ sót ký tự.")),
        2, 0);
    basicBody->addLayout(basicGrid);
    contentLayout->addWidget(basicCard);

    smartModeCheck_ = new QCheckBox(
        QStringLiteral("Tự nhận diện ô mật khẩu, URL, email, số và terminal"));
    macroCheck_ = new QCheckBox(QStringLiteral("Bật macro"));
    surroundingTextCheck_ = new QCheckBox(
        QStringLiteral("Khôi phục trạng thái từ surrounding text"));
    modifySurroundingCheck_ =
        new QCheckBox(QStringLiteral("Cho phép sửa chữ đã commit"));
    spellCheck_ = new QCheckBox(QStringLiteral("Kiểm tra chính tả"));
    processWCheck_ = new QCheckBox(QStringLiteral("Xử lý W ở đầu từ"));
    autoRestoreCheck_ =
        new QCheckBox(QStringLiteral("Tự khôi phục phím với từ không hợp lệ"));
    modernStyleCheck_ = new QCheckBox(QStringLiteral("Dùng kiểu mới oà, uý"));
    freeMarkingCheck_ = new QCheckBox(QStringLiteral("Cho phép gõ tự do"));

    auto *columns = new QHBoxLayout;
    columns->setSpacing(14);

    QVBoxLayout *typingBody = nullptr;
    auto *typingCard = settingsCard(
        QStringLiteral("Hành vi tiếng Việt"),
        QStringLiteral("Điều chỉnh quy tắc dấu, chính tả và khôi phục khi gõ."),
        content, &typingBody);
    typingBody->addWidget(settingsCheckRow(
        spellCheck_,
        QStringLiteral("Ngăn các tổ hợp phụ âm và dấu không hợp lệ trong "
                       "tiếng Việt.")));
    typingBody->addWidget(settingsCheckRow(
        processWCheck_,
        QStringLiteral("Cho phép Telex biến W thành Ư/Ơ khi đứng ở đầu từ.")));
    typingBody->addWidget(settingsCheckRow(
        autoRestoreCheck_,
        QStringLiteral("Giữ nguyên chữ gốc nếu chuỗi không tạo thành từ tiếng "
                       "Việt hợp lệ.")));
    typingBody->addWidget(settingsCheckRow(
        modernStyleCheck_,
        QStringLiteral("Đặt dấu theo kiểu mới trong các từ như oà và uý.")));
    typingBody->addWidget(settingsCheckRow(
        freeMarkingCheck_,
        QStringLiteral("Cho phép thêm dấu ở vị trí linh hoạt khi gõ nhanh.")));
    typingBody->addStretch();
    columns->addWidget(typingCard, 1);

    QVBoxLayout *compatBody = nullptr;
    auto *compatCard = settingsCard(
        QStringLiteral("Tương thích ứng dụng"),
        QStringLiteral("Tự thích ứng với trình duyệt, terminal và các ô nhập "
                       "liệu nhạy cảm."),
        content, &compatBody);
    compatBody->addWidget(settingsCheckRow(
        smartModeCheck_,
        QStringLiteral("Tự chuyển sang chế độ an toàn trong terminal, ô URL, "
                       "email, số và mật khẩu.")));
    compatBody->addWidget(settingsCheckRow(
        macroCheck_,
        QStringLiteral("Thay cụm từ viết tắt bằng nội dung đã đặt trong "
                       "trang Macro.")));
    compatBody->addWidget(settingsCheckRow(
        surroundingTextCheck_,
        QStringLiteral("Đọc chữ xung quanh con trỏ để tiếp tục sửa từ đã "
                       "nhập khi ứng dụng hỗ trợ.")));
    compatBody->addWidget(settingsCheckRow(
        modifySurroundingCheck_,
        QStringLiteral("Cho phép engine sửa lại chữ đã commit; hữu ích trong "
                       "Chrome nhưng vẫn là tùy chọn thử nghiệm.")));
    compatBody->addStretch();
    columns->addWidget(compatCard, 1);
    contentLayout->addLayout(columns);

    QVBoxLayout *shortcutBody = nullptr;
    auto *shortcutCard = settingsCard(
        QStringLiteral("Phím tắt"),
        QStringLiteral("Dùng tên phím theo cú pháp cấu hình Unikey/Fcitx."),
        content, &shortcutBody);
    auto *shortcutGrid = new QGridLayout;
    shortcutGrid->setHorizontalSpacing(12);
    shortcutGrid->setVerticalSpacing(12);
    shortcutGrid->setColumnStretch(0, 1);
    shortcutGrid->setColumnStretch(1, 1);
    shortcutGrid->addWidget(
        settingsField(QStringLiteral("Phím đổi chế độ"), modeSwitchKeyEdit_,
                      QStringLiteral("Ví dụ Control+asciitilde để bật/tắt "
                                     "tiếng Việt nhanh.")),
        0, 0);
    shortcutGrid->addWidget(
        settingsField(QStringLiteral("Phím khôi phục phím gốc"),
                      restoreKeyEdit_,
                      QStringLiteral("Khôi phục tổ hợp vừa nhập về đúng chữ "
                                     "thô ban đầu.")),
        0, 1);
    shortcutBody->addLayout(shortcutGrid);
    contentLayout->addWidget(shortcutCard);
    contentLayout->addStretch();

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
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(12);
    layout->addWidget(new QLabel(
        QStringLiteral("<h1 style='margin:0;color:#101828'>Ứng dụng</h1>"
                       "<p style='color:#667085'>Ghi đè chế độ gõ cho từng "
                       "ứng dụng.</p>"),
        page));
    auto *label = new QLabel(QStringLiteral("Quy tắc app=mode. Tên app được so "
                                            "khớp không phân biệt hoa thường."),
                             page);
    label->setWordWrap(true);
    layout->addWidget(label);

    appModeTable_ = new QTableWidget(0, 2, page);
    appModeTable_->setHorizontalHeaderLabels(
        {QStringLiteral("Ứng dụng"), QStringLiteral("Chế độ")});
    appModeTable_->horizontalHeader()->setStretchLastSection(true);
    appModeTable_->setAlternatingRowColors(true);
    layout->addWidget(appModeTable_);

    auto *buttons = new QHBoxLayout;
    auto *addButton = new QPushButton(QStringLiteral("Thêm"), page);
    auto *removeButton = new QPushButton(QStringLiteral("Xóa"), page);
    auto *saveButton = new QPushButton(QStringLiteral("Lưu cấu hình"), page);
    saveButton->setObjectName(QStringLiteral("primaryButton"));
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
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(12);
    layout->addWidget(new QLabel(
        QStringLiteral("<h1 style='margin:0;color:#101828'>Macro</h1>"
                       "<p style='color:#667085'>Tạo và quản lý cụm từ thay "
                       "thế nhanh.</p>"),
        page));
    macroTable_ = new QTableWidget(0, 2, page);
    macroTable_->setHorizontalHeaderLabels(
        {QStringLiteral("Macro"), QStringLiteral("Thay bằng")});
    macroTable_->horizontalHeader()->setStretchLastSection(true);
    macroTable_->setAlternatingRowColors(true);
    layout->addWidget(macroTable_);

    auto *buttons = new QHBoxLayout;
    auto *addButton = new QPushButton(QStringLiteral("Thêm"), page);
    auto *removeButton = new QPushButton(QStringLiteral("Xóa"), page);
    auto *importButton = new QPushButton(QStringLiteral("Nhập..."), page);
    auto *exportButton = new QPushButton(QStringLiteral("Xuất..."), page);
    auto *saveButton = new QPushButton(QStringLiteral("Lưu macro"), page);
    saveButton->setObjectName(QStringLiteral("primaryButton"));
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
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(12);
    layout->addWidget(new QLabel(
        QStringLiteral("<h1 style='margin:0;color:#101828'>Keymap</h1>"
                       "<p style='color:#667085'>Tùy chỉnh phím tắt xử lý "
                       "tiếng Việt.</p>"),
        page));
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
    saveButton->setObjectName(QStringLiteral("primaryButton"));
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

QString MainWindow::osReleaseValue(const QString &key) const {
    QFile file(QStringLiteral("/etc/os-release"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }
    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        if (!line.startsWith(key + QLatin1Char('='))) {
            continue;
        }
        QString value = line.mid(key.size() + 1).trimmed();
        if (value.startsWith(QLatin1Char('"')) &&
            value.endsWith(QLatin1Char('"')) && value.size() >= 2) {
            value = value.mid(1, value.size() - 2);
        }
        return value;
    }
    return {};
}

void MainWindow::checkUpdates() {
    updateLabel_->setText(QStringLiteral("Đang kiểm tra cập nhật..."));
    updateButton_->hide();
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
        const auto release = document.object();
        const QString tag =
            release.value(QStringLiteral("tag_name")).toString();
        latestReleaseUrl_ = release.value(QStringLiteral("html_url"))
                                .toString(latestReleaseUrl_);
        updateAssetUrl_.clear();
        updateAssetName_.clear();
        updateAssetDigest_.clear();
        updateAssetSize_ = 0;

        const QString fedoraVersion =
            osReleaseValue(QStringLiteral("VERSION_ID"));
        const QString arch = QSysInfo::currentCpuArchitecture();
        const QString preferredSuffix = QStringLiteral(".fc") + fedoraVersion +
                                        QStringLiteral(".") + arch +
                                        QStringLiteral(".rpm");
        QJsonObject selectedAsset;
        QJsonObject fallbackAsset;
        const auto assets = release.value(QStringLiteral("assets")).toArray();
        for (const auto &assetValue : assets) {
            const auto asset = assetValue.toObject();
            const QString name = asset.value(QStringLiteral("name")).toString();
            if (!name.endsWith(QStringLiteral(".rpm"))) {
                continue;
            }
            if (name.endsWith(preferredSuffix)) {
                selectedAsset = asset;
                break;
            }
            if (fallbackAsset.isEmpty() && name.contains(arch)) {
                fallbackAsset = asset;
            }
        }
        if (selectedAsset.isEmpty()) {
            selectedAsset = fallbackAsset;
        }
        if (!selectedAsset.isEmpty()) {
            updateAssetUrl_ =
                selectedAsset.value(QStringLiteral("browser_download_url"))
                    .toString();
            updateAssetName_ =
                selectedAsset.value(QStringLiteral("name")).toString();
            updateAssetDigest_ =
                selectedAsset.value(QStringLiteral("digest")).toString();
            updateAssetSize_ = static_cast<qint64>(
                selectedAsset.value(QStringLiteral("size")).toDouble());
        }

        const QString normalized =
            tag.startsWith(QLatin1Char('v')) ? tag.mid(1) : tag;
        const auto latest = QVersionNumber::fromString(normalized);
        const auto current = QVersionNumber::fromString(
            QString::fromUtf8(UNIKEY_CENTER_VERSION));
        if (!latest.isNull() && QVersionNumber::compare(latest, current) > 0) {
            if (!updateAssetUrl_.isEmpty()) {
                updateLabel_->setText(
                    QStringLiteral("Có bản mới %1. Có thể tải và cài trực tiếp "
                                   "RPM Fedora phù hợp với máy này.")
                        .arg(tag));
                updateButton_->show();
                updateButton_->setEnabled(true);
            } else {
                updateLabel_->setText(
                    QStringLiteral("Có bản mới %1, nhưng không tìm thấy RPM "
                                   "phù hợp. Mở bản phát hành để tải thủ công.")
                        .arg(tag));
            }
        } else {
            updateLabel_->setText(
                QStringLiteral("Bạn đang dùng bản mới nhất (%1).")
                    .arg(QString::fromUtf8(UNIKEY_CENTER_VERSION)));
        }
        releaseButton_->setEnabled(true);
    });
}

void MainWindow::startUpdateDownload() {
    if (updateAssetUrl_.isEmpty() || updateAssetName_.isEmpty() ||
        downloadReply_) {
        return;
    }
    updateButton_->setEnabled(false);
    updateProgress_->setValue(0);
    updateProgress_->show();
    updateLabel_->setText(
        QStringLiteral("Đang tải %1...").arg(updateAssetName_));

    QNetworkRequest request{QUrl(updateAssetUrl_)};
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("unikey-center/") +
                          QString::fromUtf8(UNIKEY_CENTER_VERSION));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    downloadReply_ = network_.get(request);
    connect(downloadReply_, &QNetworkReply::downloadProgress, this,
            [this](qint64 received, qint64 total) {
                if (total > 0) {
                    updateProgress_->setValue(
                        static_cast<int>((received * 100) / total));
                }
            });
    connect(downloadReply_, &QNetworkReply::finished, this, [this]() {
        auto *reply = downloadReply_;
        downloadReply_ = nullptr;
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            updateProgress_->hide();
            updateButton_->setEnabled(true);
            updateLabel_->setText(
                QStringLiteral("Không tải được bản cập nhật: ") +
                reply->errorString());
            return;
        }

        const QByteArray data = reply->readAll();
        if (updateAssetSize_ > 0 && data.size() != updateAssetSize_) {
            updateProgress_->hide();
            updateButton_->setEnabled(true);
            updateLabel_->setText(
                QStringLiteral("Tệp tải về không đủ kích thước, hãy thử lại."));
            return;
        }
        if (updateAssetDigest_.startsWith(QStringLiteral("sha256:"))) {
            const QString expected = updateAssetDigest_.mid(7).toLower();
            const QString actual =
                QCryptographicHash::hash(data, QCryptographicHash::Sha256)
                    .toHex()
                    .toLower();
            if (actual != expected) {
                updateProgress_->hide();
                updateButton_->setEnabled(true);
                updateLabel_->setText(QStringLiteral(
                    "Checksum của RPM không khớp, đã hủy cập nhật."));
                return;
            }
        }

        const QString dirPath =
            QStandardPaths::writableLocation(QStandardPaths::CacheLocation) +
            QStringLiteral("/updates");
        QDir().mkpath(dirPath);
        const QString path = dirPath + QLatin1Char('/') + updateAssetName_;
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate) ||
            file.write(data) != data.size()) {
            updateProgress_->hide();
            updateButton_->setEnabled(true);
            updateLabel_->setText(
                QStringLiteral("Không lưu được RPM đã tải về."));
            return;
        }
        updateProgress_->setValue(100);
        installUpdate(path);
    });
}

void MainWindow::installUpdate(const QString &path) {
    const QString pkexec =
        QStandardPaths::findExecutable(QStringLiteral("pkexec"));
    const QString dnf = QStandardPaths::findExecutable(QStringLiteral("dnf"));
    if (pkexec.isEmpty() || dnf.isEmpty()) {
        updateButton_->setEnabled(true);
        updateLabel_->setText(
            QStringLiteral("Không tìm thấy pkexec/dnf để cài đặt. Mở bản phát "
                           "hành và cài RPM thủ công."));
        return;
    }

    updateLabel_->setText(
        QStringLiteral("Đang cài bản cập nhật. Hãy xác nhận mật khẩu quản trị "
                       "nếu được hỏi..."));
    installProcess_ = new QProcess(this);
    connect(installProcess_, &QProcess::errorOccurred, this,
            [this](QProcess::ProcessError) {
                if (!installProcess_) {
                    return;
                }
                installProcess_->deleteLater();
                installProcess_ = nullptr;
                updateProgress_->hide();
                updateButton_->setEnabled(true);
                updateLabel_->setText(
                    QStringLiteral("Không chạy được trình cài đặt cập nhật."));
            });
    connect(installProcess_,
            qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            [this](int exitCode, QProcess::ExitStatus) {
                if (!installProcess_) {
                    return;
                }
                const QString output =
                    QString::fromUtf8(installProcess_->readAllStandardOutput() +
                                      installProcess_->readAllStandardError());
                installProcess_->deleteLater();
                installProcess_ = nullptr;
                updateProgress_->hide();
                if (exitCode != 0) {
                    updateButton_->setEnabled(true);
                    updateLabel_->setText(
                        QStringLiteral("Cài cập nhật không thành công. ") +
                        output.left(300));
                    return;
                }
                updateLabel_->setText(
                    QStringLiteral("Đã cài bản cập nhật. Fcitx sẽ được khởi "
                                   "động lại; hãy đóng và mở lại Unikey Center "
                                   "để dùng giao diện mới."));
                restartFcitx();
                QMessageBox::information(
                    this, QStringLiteral("Unikey Center"),
                    QStringLiteral("Cập nhật thành công. Hãy đóng và mở lại "
                                   "Unikey Center."));
            });
    installProcess_->start(pkexec, QStringList{dnf, QStringLiteral("install"),
                                               QStringLiteral("-y"), path});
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
