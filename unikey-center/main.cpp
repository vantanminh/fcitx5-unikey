/*
 * SPDX-FileCopyrightText: 2026 Văn Tấn Minh
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "mainwindow.h"
#include <QApplication>
#include <QLocale>
#include <QTranslator>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("unikey-center"));
    QApplication::setApplicationDisplayName(QStringLiteral("Unikey Center"));
    QApplication::setOrganizationName(QStringLiteral("fcitx5-unikey"));

    UnikeyCenter::MainWindow window;
    window.show();
    return QApplication::exec();
}
