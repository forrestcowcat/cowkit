/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * YOURS (cowkit_winapi), requested by Forrest Cowcat. Source-level Win32 subset.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 * and associated documentation files, to deal in the software without restriction, subject to
 * the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
 */
// programs_qt.cpp: the system's own file windows and programs through Qt (CowKit 0.39.21, requested by Forrest Cowcat): YOURS on MINE where
// there is neither zenity nor xdg-open: Android's picker; on Linux with the phone's desktop, to try it, Qt's.  In place of
// xcb/programs.cpp.  Android gives an address, content://...; Win32 programs open files by path: soAndroidRealPath_qt() finds it.
#include "../../core/backend.h"
#ifdef __ANDROID__
#include <cowkit_originals/android/androidStartup_qt.h>
#endif
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QUrl>
namespace yours::platform {
Answer chooseFile(FileAsk &a, std::wstring &path) {
    auto text = [](const std::wstring &s) { return QString::fromStdWString(s); };
    QStringList list;
    for (auto &f : a.filters) {
        auto name = text(f.first), what = text(f.second);
        if (auto k = name.indexOf(QLatin1Char('(')); k > 0) // Qt puts the patterns there itself
            name.truncate(k);
        list += name.trimmed() + QStringLiteral(" (") + (what == QLatin1String("*.*") ? QStringLiteral("*") : what.replace(QLatin1Char(';'), QLatin1Char(' '))) +
                QLatin1Char(')');
    }
    QString from = text(a.folder), chosen, filter = list.value(a.filter);
    if (!a.name.empty())
        from = QFileInfo(QDir(from), text(a.name)).filePath();
    if (a.directory)
        chosen = QFileDialog::getExistingDirectory(nullptr, text(a.title), from, QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    else if (a.save)
        chosen = QFileDialog::getSaveFileName(nullptr, text(a.title), from, list.join(QStringLiteral(";;")), &filter,
                                              a.overwrite ? QFileDialog::Options() : QFileDialog::DontConfirmOverwrite);
    else
        chosen = QFileDialog::getOpenFileName(nullptr, text(a.title), from, list.join(QStringLiteral(";;")), &filter);
    if (chosen.isEmpty())
        return Answer::Cancelled;
#ifdef __ANDROID__
    if (a.directory) {
        chosen = cowkit::originals::soAndroidPickedFolder_qt(nullptr, chosen);
        if (chosen.isEmpty())
            return Answer::Cancelled; // (it has said why)
    } else {
        const QString real = cowkit::originals::soAndroidRealPath_qt(chosen);
        if (real.isEmpty() || (!a.save && !QFileInfo(real).isFile())) {
            QMessageBox::warning(nullptr, text(a.title), QStringLiteral("This place cannot be used as an ordinary file:\n%1\n\nPick it through the phone's "
                                                                        "storage (Internal storage / SD card), not Recent or Downloads.").arg(chosen));
            return Answer::Cancelled;
        }
        chosen = real;
    }
#endif
    a.filter = std::max(0, int(list.indexOf(filter)));
    path = chosen.toStdWString();
    return Answer::Chosen;
}
bool openWith(const std::wstring &what) {
    return QDesktopServices::openUrl(QUrl::fromUserInput(QString::fromStdWString(what), QDir::currentPath(), QUrl::AssumeLocalFile));
}
} // namespace yours::platform
