#pragma once
#include <QByteArray>
#include <QString>
#include <functional>

namespace ARTestDev {
struct SdkAssociation {
    QString projectFile, projectSdk, destination, diagnostic;
    QByteArray props, project;
    bool valid = false, same = false, recovery = false;
};
// Preview is read-only. The exact confirmed snapshot is rechecked under locks.
SdkAssociation inspectSdkAssociation(const QString &projectFile, const QString &executable);
QString changeProjectSdk(const SdkAssociation &confirmed, const QString &executable,
    const std::function<void(const QString &)> &progress = {});
QString projectSdkPath(const QString &root);
void requireProjectSdk(const QString &projectFile, const QString &sdk);
}
