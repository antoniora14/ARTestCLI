#include "SdkAssociation.h"
#include "SdkLocation.h"
#include "RegistrationStore.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QXmlStreamReader>
#include <vector>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace ARTestDev {
namespace {
namespace R = Registration;
QString propsPath(const QString &root) { return root + "/ARTestSDK.local.props"; }
QString journalPath(const QString &root) { return root + "/.artest/sdk-association.json"; }
bool samePath(const QString &a, const QString &b) { return R::absolute(a).compare(R::absolute(b), Qt::CaseInsensitive) == 0; }
struct Property { QString path; qsizetype begin = 0, length = 0; };
Property property(const QByteArray &bytes, const QString &root) {
    const QString text = QString::fromUtf8(bytes);
    R::require(bytes.size() <= 1024 * 1024 && text.toUtf8() == bytes, "Ambiguous SDK association: only lossless UTF-8 props are supported; original preserved.");
    QXmlStreamReader xml(bytes); QStringList stack; QString value; int count = 0;
    bool groupConditional = false;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartDocument()) R::require(xml.documentEncoding().isEmpty() || xml.documentEncoding().toString().compare("utf-8", Qt::CaseInsensitive) == 0,
            "Unsupported local props encoding; original preserved.");
        R::require(!xml.isDTD() && !xml.isEntityReference(), "Ambiguous SDK association: DTD/entities are unsupported.");
        if (xml.isStartElement()) {
            const auto name = xml.name().toString();
            R::require(xml.namespaceUri().isEmpty() || xml.namespaceUri() == u"http://schemas.microsoft.com/developer/msbuild/2003", "Unsupported local props namespace");
            R::require(name.compare("ARTestSDKRoot", Qt::CaseInsensitive) != 0 || name == "ARTestSDKRoot", "Ambiguous SDK property casing; original preserved.");
            if (stack.isEmpty()) R::require(name == "Project" && !xml.attributes().hasAttribute("Condition"), "Ambiguous local props root");
            if (stack == QStringList{"Project"}) R::require(name == "PropertyGroup", "Unsupported local props group; original preserved.");
            R::require(name != "Import" && name != "ImportGroup" && name != "Choose" && name != "Target", "Ambiguous SDK association: imports or executable/conditional groups in local props.");
            if (name == "PropertyGroup") groupConditional = xml.attributes().hasAttribute("Condition");
            if (name == "ARTestSDKRoot") {
                R::require(stack == QStringList{"Project", "PropertyGroup"} && !groupConditional && xml.attributes().isEmpty() && ++count == 1,
                    "Ambiguous SDK association: expected exactly one unconditional ARTestSDKRoot property.");
                value = xml.readElementText(QXmlStreamReader::ErrorOnUnexpectedElement);
            } else stack << name;
        } else if (xml.isEndElement()) {
            R::require(!stack.isEmpty(), "Invalid local props structure"); stack.removeLast();
        }
    }
    R::require(!xml.hasError() && count == 1 && !value.trimmed().isEmpty() && value == value.trimmed() &&
        !value.contains(QRegularExpression("[$%;*?<>|\\x00-\\x1f]")), "Ambiguous or invalid SDK association; original preserved.");
    // Deliberately narrow text replacement preserves every unrelated byte, including comments.
    const QRegularExpression pattern("<ARTestSDKRoot>([^<]*)</ARTestSDKRoot>");
    auto matches = pattern.globalMatch(text);
    R::require(matches.hasNext(), "Unsupported SDK property spelling; original preserved.");
    const auto match = matches.next();
    R::require(!matches.hasNext(), "Ambiguous SDK property text; original preserved.");
    const auto path = QDir::fromNativeSeparators(value);
    return {R::absolute(QDir::isAbsolutePath(path) ? path : root + '/' + path),
        text.left(match.capturedStart(1)).toUtf8().size(), match.captured(1).toUtf8().size()};
}
QByteArray replacement(const QByteArray &before, const QString &root, const QString &sdk) {
    const auto p = property(before, root);
    R::require(QDir::isAbsolutePath(sdk) && !sdk.contains(QRegularExpression("[$%;*?<>|\\x00-\\x1f]")), "Unsupported destination SDK path");
    auto escaped = sdk; escaped.replace('&', "&amp;"); escaped.replace('"', "&quot;"); escaped.replace('\'', "&apos;");
    auto after = before; after.replace(p.begin, p.length, escaped.toUtf8());
    R::require(samePath(property(after, root).path, sdk), "SDK association round trip failed"); return after;
}
void projectShape(const QByteArray &bytes) {
    const QStringList paths{"ARTestSDK.local.props", "$(VCTargetsPath)\\Microsoft.Cpp.Default.props",
        "$(VCTargetsPath)\\Microsoft.Cpp.props", "$(ARTestSDKPropsPath)",
        "$(VCTargetsPath)\\Microsoft.Cpp.targets", "$(ARTestSDKRoot)\\build\\native\\ARTestDevNative.targets"};
    const QStringList conditions{"Exists('ARTestSDK.local.props')", "", "",
        "Exists('$(ARTestSDKPropsPath)')", "", "'$(ARTestDevInner)'!='true'"};
    QXmlStreamReader xml(bytes); QStringList stack; int imports = 0, properties = 0;
    bool globals = false;
    const QString error = "Unsupported project SDK selection layout; association unchanged. Review customizations manually.";
    // Recognize the generated selection chain without evaluating MSBuild expressions.
    while (!xml.atEnd()) {
        xml.readNext();
        R::require(!xml.isDTD() && !xml.isEntityReference(), error);
        if (xml.isEndElement()) { R::require(!stack.isEmpty(), error); stack.removeLast(); continue; }
        if (!xml.isStartElement()) continue;
        R::require(xml.namespaceUri().isEmpty() || xml.namespaceUri() == u"http://schemas.microsoft.com/developer/msbuild/2003", "Unsupported project namespace");
        const auto name = xml.name().toString(); const auto attrs = xml.attributes();
        if (stack.isEmpty()) R::require(name == "Project" && attrs.size() == 1 && attrs.value("DefaultTargets") == u"Build", error);
        R::require(name != "Choose" && name != "ImportGroup", error);
        for (const auto &reserved : {"ARTestSDKRoot", "ARTestSDKPropsPath", "ARTestDevInner"})
            R::require(name.compare(reserved, Qt::CaseInsensitive) != 0 || (name == reserved && name != "ARTestDevInner"), error);
        if (name == "PropertyGroup") globals = stack == QStringList{"Project"} && attrs.size() == 1 && attrs.value("Label") == u"Globals";
        if (name == "ARTestSDKRoot" || name == "ARTestSDKPropsPath") {
            R::require(stack == QStringList{"Project", "PropertyGroup"} && globals && imports == 1, error);
            if (name == "ARTestSDKRoot") {
                R::require(properties++ == 0 && attrs.size() == 1 && attrs.value("Condition") == u"'$(ARTestSDKRoot)'==''", error);
                R::require(xml.readElementText() == "$(MSBuildThisFileDirectory)..\\..\\", error);
            } else {
                R::require(properties++ == 1 && attrs.isEmpty(), error);
                R::require(xml.readElementText() == "$([System.IO.Path]::Combine('$(ARTestSDKRoot)', 'build\\native\\ARTestSDK.props'))", error);
            }
            continue;
        }
        if (xml.name() == u"Import") {
            R::require(stack == QStringList{"Project"} && imports < paths.size() && attrs.value("Project") == paths[imports] &&
                attrs.size() == (conditions[imports].isEmpty() ? 1 : 2) && attrs.value("Condition") == conditions[imports] &&
                (imports == 0 || properties == 2), error);
            ++imports;
        }
        stack << name;
    }
    R::require(!xml.hasError() && imports == paths.size() && properties == 2, error);
}
class FileGuard {
public:
    HANDLE handle;
    explicit FileGuard(const QString &path, bool rename = false) {
        R::ordinary(path);
        handle = CreateFileW(reinterpret_cast<LPCWSTR>(QDir::toNativeSeparators(path).utf16()), GENERIC_READ | (rename ? DELETE : 0), FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        R::require(handle != INVALID_HANDLE_VALUE, "File locked or inaccessible; association unchanged: " + path);
    }
    ~FileGuard() { CloseHandle(handle); }
    QByteArray read(qint64 maximum = 1024 * 1024) const {
        LARGE_INTEGER size{}, start{};
        R::require(GetFileSizeEx(handle, &size) && size.QuadPart <= maximum && SetFilePointerEx(handle, start, nullptr, FILE_BEGIN), "Cannot read locked SDK association input");
        QByteArray bytes(qsizetype(size.QuadPart), Qt::Uninitialized); DWORD count = 0;
        R::require(ReadFile(handle, bytes.data(), DWORD(bytes.size()), &count, nullptr) && count == DWORD(bytes.size()), "Incomplete locked SDK association read");
        return bytes;
    }
    void moveTo(const QString &path) {
        R::ordinary(path); const auto native = QDir::toNativeSeparators(path);
        std::vector<char> storage(sizeof(FILE_RENAME_INFO) + size_t(native.size()) * sizeof(wchar_t));
        auto *info = reinterpret_cast<FILE_RENAME_INFO *>(storage.data());
        info->ReplaceIfExists = FALSE; info->RootDirectory = nullptr;
        info->FileNameLength = DWORD(native.size() * sizeof(wchar_t));
        memcpy(info->FileName, native.utf16(), info->FileNameLength);
        R::require(SetFileInformationByHandle(handle, FileRenameInfo, info, DWORD(storage.size())), "Cannot move association to recovery backup; original preserved.");
    }
    void remove() const {
        FILE_DISPOSITION_INFO disposition{TRUE};
        R::require(SetFileInformationByHandle(handle, FileDispositionInfo, &disposition, sizeof(disposition)), "SDK recovery cleanup pending");
    }
};
void removeOwned(const QString &path, const QByteArray &expected) {
    if (!QFileInfo::exists(path)) return;
    FileGuard locked(path, true);
    R::require(locked.read() == expected, "Unknown recovery file preserved: " + path);
    locked.remove();
}
void recover(const QString &root) {
    const auto journal = journalPath(root), props = propsPath(root);
    const auto backup = root + "/.artest/sdk-association.previous", candidate = root + "/.artest/sdk-association.next";
    if (!QFileInfo::exists(journal)) {
        R::require(!QFileInfo::exists(backup) && !QFileInfo::exists(candidate), "Unowned SDK recovery files preserved"); return;
    }
    FileGuard journalGuard(journal, true);
    const auto j = R::object(journalGuard.read(4 * 1024 * 1024));
    const auto before = QByteArray::fromBase64(j.value("before").toString().toLatin1());
    const auto after = QByteArray::fromBase64(j.value("after").toString().toLatin1());
    R::require(j.value("format") == "ARTestDev.SdkAssociation.1" && j.value("root") == root &&
        after == replacement(before, root, property(after, root).path) && before != after,
        "Ambiguous SDK recovery journal; preserve files for inspection.");
    if (QFileInfo::exists(backup)) R::require(R::read(backup) == before, "Unknown SDK backup preserved");
    if (QFileInfo::exists(candidate)) R::require(R::read(candidate) == after, "Unknown SDK candidate preserved");
    if (!QFileInfo::exists(props)) {
        R::require(QFileInfo::exists(backup), "SDK association missing without its backup; recovery blocked");
        FileGuard old(backup, true);
        R::require(old.read() == before, "SDK backup changed; preserved"); old.moveTo(props);
    }
    FileGuard currentGuard(props);
    const auto current = currentGuard.read();
    R::require(current == before || current == after, "Concurrent SDK association edit preserved; recovery requires inspection.");
    removeOwned(candidate, after); removeOwned(backup, before);
    journalGuard.remove();
}
}
QString projectSdkPath(const QString &root) { return property(Registration::read(propsPath(root)), root).path; }
void requireProjectSdk(const QString &projectFile, const QString &sdk) {
    const auto root = QFileInfo(projectFile).absolutePath();
    Registration::require(!QFileInfo::exists(journalPath(root)), "SDK association recovery required: use Change project SDK… in ARTestDev before building or integrating.");
    const auto path = projectSdkPath(root);
    Registration::require(samePath(path, sdk), QString("Stale SDK association.\nProject SDK: %1\nARTestDev SDK: %2\nUse Change project SDK… in ARTestDev, confirm, then reload the project in Visual Studio and build. Rebuilding alone does not change the association.").arg(path, sdk));
}
SdkAssociation inspectSdkAssociation(const QString &projectFile, const QString &executable) {
    SdkAssociation out; out.projectFile = projectFile;
    try {
        const auto root = QFileInfo(projectFile).absolutePath();
        out.destination = QFileInfo(executable).absolutePath() + "/native-sdk";
        out.recovery = QFileInfo::exists(journalPath(root));
        if (out.recovery) {
            const auto j = Registration::load(journalPath(root));
            const auto before = QByteArray::fromBase64(j.value("before").toString().toLatin1());
            const auto after = QByteArray::fromBase64(j.value("after").toString().toLatin1());
            out.projectSdk = property(before, root).path;
            const auto intended = property(after, root).path;
            Registration::require(j.value("format") == "ARTestDev.SdkAssociation.1" && j.value("root") == root &&
                before != after && after == replacement(before, root, intended), "Ambiguous SDK recovery journal; original files preserved.");
            out.valid = true;
            out.diagnostic = QString("SDK association recovery is pending.\nRecorded previous SDK: %1\nIntended SDK: %2\nARTestDev SDK: %3\nConfirm recovery first; inspect again before changing SDK.").arg(out.projectSdk, intended, out.destination);
            return out;
        }
        out.props = Registration::read(propsPath(root)); out.projectSdk = property(out.props, root).path;
        out.project = Registration::read(projectFile); projectShape(out.project);
        const auto kit = inspectStagingExecutable(executable);
        Registration::require(kit.valid, kit.diagnostics.join('\n'));
        out.destination = kit.nativeSdk;
        out.same = samePath(out.projectSdk, out.destination); out.valid = true;
        out.diagnostic = out.same ? "Project SDK association matches this ARTestDev." : "SDK association differs. Use Change project SDK…; rebuilding alone will not change it.";
    } catch (const std::exception &e) { out.diagnostic = QString::fromUtf8(e.what()); }
    out.diagnostic += QString("\nProject SDK: %1\nARTestDev SDK: %2").arg(out.projectSdk.isEmpty() ? "Unavailable / ambiguous" : out.projectSdk, out.destination);
    return out;
}
QString changeProjectSdk(const SdkAssociation &confirmed, const QString &executable,
    const std::function<void(const QString &)> &progress) {
    try {
        Registration::require(confirmed.valid, "No valid confirmed SDK association");
        const auto root = QFileInfo(confirmed.projectFile).absolutePath();
        if (confirmed.same && !confirmed.recovery) {
            const auto fresh = inspectSdkAssociation(confirmed.projectFile, executable);
            Registration::require(fresh.valid && fresh.same && fresh.props == confirmed.props && fresh.project == confirmed.project, "Project changed; inspect and confirm again");
            return "Project already uses this SDK; no files changed.";
        }
        Registration::Lock association(root + "/.artest/sdk-association.lock");
        Registration::Lock debug(root + "/.artest/native/Debug/operation.lock");
        Registration::Lock release(root + "/.artest/native/Release/operation.lock");
        FileGuard project(confirmed.projectFile);
        if (confirmed.recovery) { recover(root); return "SDK association recovered. Inspect the SDK paths again. Reload the project in Visual Studio and build before Integrate."; }
        Registration::require(!QFileInfo::exists(journalPath(root)), "SDK recovery appeared; inspect and confirm recovery");
        {
        FileGuard props(propsPath(root), true);
        const auto kit = inspectStagingExecutable(executable);
        Registration::require(kit.valid, kit.diagnostics.join('\n'));
        Registration::require(project.read() == confirmed.project && props.read() == confirmed.props && kit.nativeSdk == confirmed.destination,
            "Project or SDK changed after confirmation; no association changed. Inspect and confirm again.");
        const auto after = replacement(confirmed.props, root, confirmed.destination);
        const auto candidate = root + "/.artest/sdk-association.next", backup = root + "/.artest/sdk-association.previous";
        Registration::require(!QFileInfo::exists(candidate) && !QFileInfo::exists(backup), "Unowned SDK recovery files preserved");
        Registration::save(journalPath(root), {{"format", "ARTestDev.SdkAssociation.1"}, {"root", root},
            {"before", QString::fromLatin1(confirmed.props.toBase64())}, {"after", QString::fromLatin1(after.toBase64())}});
        if (progress) progress("journal");
        Registration::write(candidate, after);
        if (progress) progress("candidate");
        props.moveTo(backup);
        if (progress) progress("backup");
        {
            FileGuard next(candidate, true);
            Registration::require(next.read() == after, "SDK candidate changed concurrently; recovery required, files preserved.");
            next.moveTo(propsPath(root));
        }
        if (progress) progress("promoted");
        }
        recover(root);
    } catch (const std::exception &e) { return QString::fromUtf8(e.what()) + "\nIf recovery is pending, use Change project SDK… again. No build or integration was started."; }
    return "Project SDK changed. Previous SDK outputs are stale. Reload the project in Visual Studio and build the selected configuration, then Integrate explicitly. The previous SDK and integrated catalog were preserved.";
}
}
