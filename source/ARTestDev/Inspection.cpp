#include "Inspection.h"
#include "SdkLocation.h"
#include "Presentation.h"

#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QSet>
#include <QRegularExpression>
#include <QXmlStreamReader>

namespace ARTestDev {
namespace {
QJsonObject readObject(const QString &file, QStringList &errors) {
    QFile input(file);
    if (QFileInfo(file).isSymLink() || QFileInfo(file).isJunction() || !input.open(QIODevice::ReadOnly)) {
        errors << QStringLiteral("Cannot read %1. Select an existing regular file.").arg(file);
        return {};
    }
    QJsonParseError parse;
    const QJsonDocument doc = QJsonDocument::fromJson(input.read(2 * 1024 * 1024 + 1), &parse);
    if (input.size() > 2 * 1024 * 1024 || parse.error != QJsonParseError::NoError || !doc.isObject()) {
        errors << QStringLiteral("Invalid JSON in %1. Correct the configuration file.").arg(file);
        return {};
    }
    if (doc.object().isEmpty()) errors << QStringLiteral("Empty configuration in %1. Restore a valid file.").arg(file);
    return doc.object();
}

QString requiredString(const QJsonObject &value, const QString &key, QStringList &errors) {
    const QJsonValue item = value.value(key);
    if (!item.isString() || item.toString().trimmed().isEmpty()) {
        errors << QStringLiteral("Missing %1. Correct the portable configuration.").arg(key);
        return {};
    }
    return item.toString();
}

bool versionOne(const QJsonObject &value, QStringList &errors) {
    if (!value.value(QStringLiteral("schemaVersion")).isDouble() ||
        value.value(QStringLiteral("schemaVersion")).toDouble() != 1) {
        errors << QStringLiteral("schemaVersion must be 1. Use a compatible project.");
        return false;
    }
    return true;
}

QString containedPath(const QString &root, QString relative, QStringList &errors,
                      const QString &field, bool directory, bool projectPath = false) {
    // Project paths follow Windows project.py semantics; kit inventory stays strict.
    if (projectPath) relative = QDir::fromNativeSeparators(relative);
    if (relative.isEmpty() || relative.contains('\\') || relative.contains(':') || relative.contains(QStringLiteral("//")) ||
        QDir::isAbsolutePath(relative) || relative.startsWith('/')) {
        errors << QStringLiteral("%1 must be relative and remain inside the project/kit.").arg(field);
        return {};
    }
    QStringList parts;
    QString current = root;
    for (const QString &part : relative.split('/')) {
        if (part == QStringLiteral(".")) continue;
        if (part == QStringLiteral("..")) {
            if (parts.isEmpty()) {
                errors << QStringLiteral("%1 must be relative and remain inside the project/kit.").arg(field);
                return {};
            }
            parts.removeLast();
            current = QDir(root).filePath(parts.join('/'));
            continue;
        }
        parts << part;
        current = QDir(current).filePath(part);
        const QFileInfo partInfo(current);
        if (partInfo.isSymLink() || partInfo.isJunction()) {
            errors << QStringLiteral("%1 contains a reparse point: %2. Use regular files.").arg(field, relative);
            return {};
        }
    }
    if (parts.isEmpty() && !(projectPath && directory)) {
        errors << QStringLiteral("%1 must name a file or directory inside the project/kit.").arg(field);
        return {};
    }
    const QFileInfo info(current);
    const QString canonical = QDir::fromNativeSeparators(info.canonicalFilePath());
    const QString prefix = QDir::cleanPath(root) + '/';
    const bool projectRoot = projectPath && directory && canonical.compare(root, Qt::CaseInsensitive) == 0;
    if (canonical.isEmpty() || (!projectRoot && !canonical.startsWith(prefix, Qt::CaseInsensitive)) ||
        (directory ? !info.isDir() : !info.isFile())) {
        errors << QStringLiteral("%1 is missing or outside the directory: %2. Restore the original file.").arg(field, relative);
        return {};
    }
    return canonical;
}

QString containedFile(const QString &root, const QString &relative, QStringList &errors, const QString &field,
                      bool projectPath = false) {
    return containedPath(root, relative, errors, field, false, projectPath);
}

QString localPath(const QString &root, const QJsonObject &value, const QString &key, QStringList &errors) {
    const QJsonValue item = value.value(key);
    if (!item.isString() || item.toString().trimmed().isEmpty()) {
        errors << QStringLiteral("Missing %1. Correct this machine's local configuration.").arg(key);
        return {};
    }
    const QString path = item.toString();
    const QString native = QDir::fromNativeSeparators(path);
    return QDir::cleanPath(QDir::isAbsolutePath(native) ? native : QDir(root).absoluteFilePath(native));
}
}

Project inspectProject(const QString &folder) {
    Project out;
    const QFileInfo rootInfo(folder);
    out.root = QDir::fromNativeSeparators(rootInfo.canonicalFilePath());
    if (!rootInfo.isDir() || rootInfo.isSymLink() || rootInfo.isJunction() || out.root.isEmpty()) {
        out.diagnostics << QStringLiteral("Project does not exist. Select an existing project folder.");
        return out;
    }
    const QString guidedFile = QDir(out.root).filePath(QStringLiteral("artest-sdk-project.json"));
    if (!QFileInfo::exists(guidedFile)) {
        out.diagnostics << QStringLiteral("This folder is not an ARTest SDK project: artest-sdk-project.json is missing. Select the root folder of an existing project created with the kit.");
        return out;
    }
    const QJsonObject guided = readObject(guidedFile, out.diagnostics);
    if (guided.isEmpty()) return out;
    versionOne(guided, out.diagnostics);
    if (guided.value(QStringLiteral("schema")).toString() != QStringLiteral("artest.schema.sdk-authoring-project.v1"))
        out.diagnostics << QStringLiteral("Incompatible project schema. Open a project generated by the current kit.");
    out.name = requiredString(guided, QStringLiteral("name"), out.diagnostics);
    out.language = requiredString(guided, QStringLiteral("language"), out.diagnostics);
    out.variant = requiredString(guided, QStringLiteral("variant"), out.diagnostics);
    out.extensionId = requiredString(guided, QStringLiteral("extensionId"), out.diagnostics);
    if (out.language != QStringLiteral("python") && out.language != QStringLiteral("cpp"))
        out.diagnostics << QStringLiteral("Unsupported language. Select a Python or C++ project.");
    if (out.variant != QStringLiteral("driver-command") && out.variant != QStringLiteral("driver-only") &&
        out.variant != QStringLiteral("command-only"))
        out.diagnostics << QStringLiteral("Incompatible variant. Use driver-command, driver-only or command-only.");
    out.plan = containedFile(out.root, requiredString(guided, QStringLiteral("plan"), out.diagnostics),
                             out.diagnostics, QStringLiteral("plan"), true);
    if (out.language == QStringLiteral("cpp")) {
        out.projectFile = containedFile(out.root, requiredString(guided, QStringLiteral("projectFile"), out.diagnostics),
                                        out.diagnostics, QStringLiteral("projectFile"), true);
        const QString localFile = QDir(out.root).filePath(QStringLiteral("artest-sdk-project.local.json"));
        if (QFileInfo::exists(localFile)) {
            const QJsonObject local = readObject(localFile, out.prerequisites);
            versionOne(local, out.prerequisites);
            out.msbuild = localPath(out.root, local, QStringLiteral("msbuild"), out.prerequisites);
            if (!QFileInfo(out.msbuild).isExecutable())
                out.prerequisites << QStringLiteral("MSBuild does not exist at the local path. Install Visual Studio with MSBuild, C++ x64 and Windows SDK; then correct msbuild in the local configuration.");
        } else {
            out.prerequisites << QStringLiteral("Local C++ configuration is missing. Specify the MSBuild and native SDK installed on this machine.");
        }
        const QString propsPath = QDir(out.root).filePath(QStringLiteral("ARTestSDK.local.props"));
        QFile props(propsPath);
        if (QFileInfo(propsPath).isSymLink() || QFileInfo(propsPath).isJunction() || !props.open(QIODevice::ReadOnly)) {
            out.prerequisites << QStringLiteral("A regular ARTestSDK.local.props file is missing. Configure the local native SDK path.");
        } else {
            QXmlStreamReader xml(&props);
            QString sdkRoot;
            while (!xml.atEnd()) {
                xml.readNext();
                if (xml.isStartElement() && xml.name() == QStringLiteral("ARTestSDKRoot"))
                    sdkRoot = xml.readElementText();
            }
            const QString native = QDir::fromNativeSeparators(sdkRoot);
            const QString resolvedSdk = QDir::cleanPath(QDir::isAbsolutePath(native) ? native : QDir(out.root).absoluteFilePath(native));
            const auto staging = inspectStagingExecutable(QDir(resolvedSdk).filePath(QStringLiteral("../ARTestDev.exe")));
            const bool stagingSdk = staging.valid && QDir::cleanPath(resolvedSdk).compare(staging.nativeSdk, Qt::CaseInsensitive) == 0;
            if (xml.hasError() || sdkRoot.isEmpty() || (!stagingSdk && !QFileInfo(QDir(resolvedSdk).filePath(QStringLiteral("sdk-manifest.json"))).isFile()))
                out.prerequisites << QStringLiteral("Local native SDK missing or invalid props file. Correct ARTestSDKRoot in ARTestSDK.local.props.");
        }
    } else if (out.language == QStringLiteral("python")) {
        const QJsonObject portable = readObject(QDir(out.root).filePath(QStringLiteral("artest-project.json")), out.diagnostics);
        versionOne(portable, out.diagnostics);
        for (const QString &key : {QStringLiteral("dependencyLock"), QStringLiteral("plan")})
            containedFile(out.root, requiredString(portable, key, out.diagnostics), out.diagnostics, key, true);
        const QString source = requiredString(portable, QStringLiteral("sourceDirectory"), out.diagnostics);
        containedPath(out.root, source, out.diagnostics, QStringLiteral("sourceDirectory"), true, true);
        requiredString(portable, QStringLiteral("entryPoint"), out.diagnostics);
        const QString localFile = QDir(out.root).filePath(QStringLiteral("artest-project.local.json"));
        if (QFileInfo::exists(localFile)) {
            const QJsonObject local = readObject(localFile, out.prerequisites);
            versionOne(local, out.prerequisites);
            out.python = localPath(out.root, local, QStringLiteral("python"), out.prerequisites);
            for (const QString &key : {QStringLiteral("python"), QStringLiteral("sdkWheel")}) {
                const QString path = key == QStringLiteral("python") ? out.python : localPath(out.root, local, key, out.prerequisites);
                if (!QFileInfo(path).isFile()) out.prerequisites << QStringLiteral("Missing %1: %2. Install or select a compatible local file.").arg(key, path);
            }
            const QString cli = localPath(out.root, local, QStringLiteral("cliExecutable"), out.targetDiagnostics);
            if (!QFileInfo(cli).isFile())
                out.targetDiagnostics << QStringLiteral("ARTestCLI is unavailable: %1. Select a compatible local installation for operations that require it.").arg(cli);
        } else {
            out.prerequisites << QStringLiteral("artest-project.local.json is missing. Configure this machine's local Python and SDK wheel.");
        }
    }
    out.valid = out.diagnostics.isEmpty();
    if (out.valid) {
        const auto metadata = inspectPresentation(out.root);
        out.presentation = metadata.diagnostics;
        if (metadata.current) {
            out.presentation << "Published metadata verified against sources; this does not confirm integration or destination preparation.";
            for (const auto &value : metadata.components) {
                const auto component = value.toObject();
                out.presentation << component.value("kind").toString() + ": " + component.value("displayName").toString() + " [" + component.value("typeId").toString() + "]";
                const auto description = component.value("description").toString();
                if (!description.isEmpty()) out.presentation << description;
            }
            const auto messages = localNameWarnings(QFileInfo(out.root).absolutePath(), out.root, metadata.components, out.extensionId);
            for (const auto &message : messages) {
                if (message.startsWith("ERROR ")) { out.diagnostics << message; out.valid = false; }
                else out.presentation << message;
            }
        }
    }
    return out;
}

Kit inspectKit(const QString &folder) {
    Kit out;
    const QFileInfo rootInfo(folder);
    out.root = QDir::fromNativeSeparators(rootInfo.canonicalFilePath());
    if (!rootInfo.isDir() || rootInfo.isSymLink() || rootInfo.isJunction() || out.root.isEmpty()) {
        out.diagnostics << QStringLiteral("Kit does not exist. Select the extracted kit directory.");
        return out;
    }
    const QString manifestFile = QDir(out.root).filePath(QStringLiteral("sdk-manifest.json"));
    if (!QFileInfo::exists(manifestFile)) {
        out.partial = true;
        out.diagnostics << QStringLiteral("SDK format has no supported manifest; validation is incomplete. Select a supported SDK distribution.");
        return out;
    }
    const QJsonObject manifest = readObject(manifestFile, out.diagnostics);
    if (manifest.isEmpty()) return out;
    if (manifest.value(QStringLiteral("schema")).toString() != QStringLiteral("artest.schema.development-kit-package.v1")) {
        out.partial = true;
        out.diagnostics << QStringLiteral("Unsupported SDK format. Its full integrity cannot be validated. Select a supported SDK distribution.");
        return out;
    }
    if (manifest.value(QStringLiteral("platform")).toString() != QStringLiteral("windows-x64") ||
        manifest.value(QStringLiteral("kitVersion")).toString() != QStringLiteral("0.4.0") ||
        manifest.value(QStringLiteral("stability")).toString() != QStringLiteral("evaluation"))
        out.diagnostics << QStringLiteral("Incompatible kit. Use the Windows x64 development kit.");
    out.version = requiredString(manifest, QStringLiteral("kitVersion"), out.diagnostics);
    const QJsonValue entries = manifest.value(QStringLiteral("files"));
    if (!entries.isArray()) out.diagnostics << QStringLiteral("Invalid inventory. Extract another complete copy of the kit.");
    QSet<QString> expected;
    for (const QJsonValue &entry : entries.toArray()) {
        if (!entry.isObject()) { out.diagnostics << QStringLiteral("Invalid inventory entry."); continue; }
        const QJsonObject record = entry.toObject();
        const QString relative = requiredString(record, QStringLiteral("path"), out.diagnostics);
        const QString hash = requiredString(record, QStringLiteral("sha256"), out.diagnostics).toLower();
        if (!QRegularExpression(QStringLiteral("^[0-9a-f]{64}$")).match(hash).hasMatch())
            out.diagnostics << QStringLiteral("Invalid SHA-256 in inventory: %1.").arg(relative);
        const QString key = QDir::cleanPath(relative).toLower();
        if (expected.contains(key)) out.diagnostics << QStringLiteral("Duplicate inventory path: %1.").arg(relative);
        expected.insert(key);
        const QString file = containedFile(out.root, relative, out.diagnostics, QStringLiteral("inventario"));
        if (file.isEmpty()) continue;
        QFile input(file);
        QCryptographicHash digest(QCryptographicHash::Sha256);
        if (!input.open(QIODevice::ReadOnly) || !digest.addData(&input) || QString::fromLatin1(digest.result().toHex()) != hash)
            out.diagnostics << QStringLiteral("Corrupt component: %1. Extract another copy of the kit.").arg(relative);
    }
    QDirIterator it(out.root, QDir::Files | QDir::Dirs | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        const QFileInfo info = it.fileInfo();
        if (info.isSymLink() || info.isJunction()) out.diagnostics << QStringLiteral("Reparse point in kit: %1. Use a kit without links.").arg(path);
        if (info.isFile() && QDir::fromNativeSeparators(path) != QDir::fromNativeSeparators(manifestFile)) {
            const QString relative = QDir::fromNativeSeparators(QDir(out.root).relativeFilePath(path));
            if (!expected.contains(relative.toLower())) out.diagnostics << QStringLiteral("File outside the inventory: %1. Use a complete extraction.").arg(relative);
        }
    }
    const QJsonObject components = manifest.value(QStringLiteral("components")).toObject();
    // Match Assert-KitCompatibility/Get-KitPaths in the historical artest.ps1.
    const QJsonObject pythonRuntime = components.value(QStringLiteral("pythonRuntime")).toObject();
    const QJsonObject runtime = components.value(QStringLiteral("runtime")).toObject();
    const QJsonObject authoring = components.value(QStringLiteral("authoring")).toObject();
    const QJsonObject registration = components.value(QStringLiteral("registration")).toObject();
    if (!QRegularExpression(QStringLiteral("^3\\.13\\.")).match(pythonRuntime.value(QStringLiteral("version")).toString()).hasMatch() ||
        pythonRuntime.value(QStringLiteral("architecture")).toString() != QStringLiteral("x64") ||
        !pythonRuntime.value(QStringLiteral("gilEnabled")).isBool() || !pythonRuntime.value(QStringLiteral("gilEnabled")).toBool() ||
        runtime.value(QStringLiteral("configuration")).toString() != QStringLiteral("Release") ||
        authoring.value(QStringLiteral("tool")).toString() != QStringLiteral("authoring.ps1") ||
        registration.value(QStringLiteral("tool")).toString() != QStringLiteral("registration.ps1") ||
        authoring.value(QStringLiteral("languages")).toArray() != QJsonArray{"python", "cpp"} ||
        authoring.value(QStringLiteral("variants")).toArray() != QJsonArray{"driver-command", "driver-only", "command-only"})
        out.diagnostics << QStringLiteral("Incompatible historical kit declarations: Python 3.13 x64 with GIL, Release runtime and authoring/registration tools are required. Extract a complete copy.");
    const auto declaredFile = [&](const QString &component, const QString &field) {
        const QString label = component + '.' + field;
        const QString relative = requiredString(components.value(component).toObject(), field, out.diagnostics);
        const QString resolved = containedFile(out.root, relative, out.diagnostics, label);
        if (!expected.contains(QDir::cleanPath(relative).toLower()))
            out.diagnostics << QStringLiteral("%1 does not reference an inventoried file. Restore the complete historical manifest.").arg(label);
        return resolved;
    };
    declaredFile(QStringLiteral("runtime"), QStringLiteral("cli"));
    declaredFile(QStringLiteral("runtime"), QStringLiteral("engine"));
    declaredFile(QStringLiteral("pythonSdk"), QStringLiteral("wheel"));
    declaredFile(QStringLiteral("authoring"), QStringLiteral("tool"));
    declaredFile(QStringLiteral("registration"), QStringLiteral("tool"));
    const QJsonObject native = components.value(QStringLiteral("nativeSdk")).toObject();
    if (native.value(QStringLiteral("version")).toString() != QStringLiteral("0.4.0") ||
        native.value(QStringLiteral("engineApi")).toString() != QStringLiteral("0.4") ||
        native.value(QStringLiteral("nativeExtensionAbi")).toString() != QStringLiteral("0.2") ||
        components.value(QStringLiteral("pythonSdk")).toObject().value(QStringLiteral("version")).toString() != QStringLiteral("0.2.0"))
        out.diagnostics << QStringLiteral("Incompatible component versions. Use a complete 0.4.0 kit.");
    const QString nativeManifest = containedFile(out.root, native.value(QStringLiteral("root")).toString() + QStringLiteral("/sdk-manifest.json"), out.diagnostics, QStringLiteral("Native SDK"));
    if (!nativeManifest.isEmpty()) {
        QFile input(nativeManifest);
        input.open(QIODevice::ReadOnly);
        QCryptographicHash digest(QCryptographicHash::Sha256);
        digest.addData(&input);
        const QString hash = QString::fromLatin1(digest.result().toHex());
        if (hash != native.value(QStringLiteral("manifestSha256")).toString().toLower())
            out.diagnostics << QStringLiteral("Corrupt native SDK inventory. Extract another copy of the kit.");
        const QString versionFile = containedFile(out.root, native.value(QStringLiteral("versionFile")).toString(),
                                                   out.diagnostics, QStringLiteral("native SDK version"));
        const QJsonObject nativeVersion = versionFile.isEmpty() ? QJsonObject{} : readObject(versionFile, out.diagnostics);
        if (nativeVersion.value(QStringLiteral("sdkVersion")).toString() != native.value(QStringLiteral("version")).toString() ||
            nativeVersion.value(QStringLiteral("engineApi")).toString() != native.value(QStringLiteral("engineApi")).toString() ||
            nativeVersion.value(QStringLiteral("nativeExtensionAbi")).toString() != native.value(QStringLiteral("nativeExtensionAbi")).toString())
            out.diagnostics << QStringLiteral("Incompatible native SDK version. Use a complete kit of the declared version.");
    }
    out.nativeSdk = QDir(out.root).filePath(native.value(QStringLiteral("root")).toString());
    out.python = declaredFile(QStringLiteral("pythonRuntime"), QStringLiteral("executable"));
    out.projectTool = declaredFile(QStringLiteral("pythonTools"), QStringLiteral("projectTool"));
    out.valid = out.diagnostics.isEmpty();
    return out;
}
}
