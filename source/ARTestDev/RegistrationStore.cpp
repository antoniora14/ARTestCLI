#include "RegistrationStore.h"
#include "../ThirdParty/nlohmann/json.hpp"
#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonArray>
#include <QSaveFile>
#include <QSet>
#include <QUuid>
#include <QDateTime>
#include <QStandardPaths>
#include <QRegularExpression>
#include <stdexcept>
#include <set>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace ARTestDev::Registration {
void require(bool ok, const QString &message) { if (!ok) throw std::runtime_error(message.toUtf8().constData()); }
QString absolute(const QString &p) { return QDir::cleanPath(QDir::fromNativeSeparators(QFileInfo(p).absoluteFilePath())); }
void ordinary(const QString &path) {
    require(QDir::isAbsolutePath(path) && !path.startsWith("//"), "Select an absolute local path: " + path);
    for (QString p = absolute(path);;) {
        const auto a = GetFileAttributesW(reinterpret_cast<LPCWSTR>(QDir::toNativeSeparators(p).utf16()));
        require(a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_REPARSE_POINT), "Reparse point: preserve and inspect " + p);
        const auto parent = QFileInfo(p).absolutePath(); if (parent == p) break; p = parent;
    }
}
QByteArray read(const QString &p) {
    ordinary(p); QFile f(p); require(f.open(QIODevice::ReadOnly) && f.size() <= 8 * 1024 * 1024, "Cannot read (8 MiB limit): " + p); const auto bytes = f.read(8 * 1024 * 1024 + 1); require(bytes.size() <= 8 * 1024 * 1024 && f.atEnd(), "JSON changed/exceeds limit: " + p); return bytes;
}
QJsonObject object(const QByteArray &b) {
    require(b.size() <= 8 * 1024 * 1024, "JSON exceeds 8 MiB");
    std::vector<std::set<std::string>> keys;
    auto callback = [&keys](int depth, nlohmann::json::parse_event_t event, nlohmann::json &value) {
        require(depth < 64, "JSON nesting too deep");
        if (event == nlohmann::json::parse_event_t::object_start) keys.emplace_back();
        if (event == nlohmann::json::parse_event_t::key) require(keys.back().insert(value.get<std::string>()).second, "Ambiguous JSON: duplicate key");
        if (event == nlohmann::json::parse_event_t::object_end) keys.pop_back();
        return true;
    };
    const auto checked = nlohmann::json::parse(b.constData(), b.constData() + b.size(), callback);
    require(checked.is_object(), "A JSON object is required");
    QJsonParseError error; const auto d = QJsonDocument::fromJson(b, &error);
    require(error.error == QJsonParseError::NoError && d.isObject(), "Invalid JSON"); return d.object();
}
QJsonObject load(const QString &p) { return object(read(p)); }
void write(const QString &p, const QByteArray &b) {
    ordinary(p); require(QDir().mkpath(QFileInfo(p).absolutePath()), "Folder is not writable: " + p);
    QSaveFile f(p); f.setDirectWriteFallback(false);
    require(f.open(QIODevice::WriteOnly) && f.write(b) == b.size() && f.commit(), "Cannot publish; check permissions: " + p);
}
void save(const QString &p, const QJsonObject &v) { write(p, QJsonDocument(v).toJson(QJsonDocument::Compact)); }
QString hash(const QByteArray &b) { return QString::fromLatin1(QCryptographicHash::hash(b, QCryptographicHash::Sha256).toHex()); }
QString digest(const QString &p) {
    ordinary(p); QFile f(p); QCryptographicHash h(QCryptographicHash::Sha256);
    require(f.open(QIODevice::ReadOnly) && f.size() <= 512LL * 1024 * 1024, "Cannot verify (512 MiB limit): " + p);
    const auto expected = f.size(); qint64 remaining = expected;
    while (remaining > 0) { const auto chunk = f.read(qMin<qint64>(remaining, 1024 * 1024)); require(!chunk.isEmpty(), "Incomplete read: " + p); h.addData(chunk); remaining -= chunk.size(); }
    require(f.atEnd() && f.size() == expected, "File changed during hashing: " + p);
    return QString::fromLatin1(h.result().toHex());
}
QJsonObject inventory(const QString &path) {
    ordinary(path); require(QFileInfo(path).isDir(), "Directory missing: " + path);
    QJsonObject result; QDirIterator it(path, QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System, QDirIterator::Subdirectories);
    int count = 0; qint64 bytes = 0;
    while (it.hasNext()) {
        const auto p = it.next(); ordinary(p); const QFileInfo f(p);
        require(++count <= 8192 && (bytes += f.isFile() ? f.size() : 0) <= 2LL * 1024 * 1024 * 1024, "Inventory exceeds 8192 entries/2 GiB; preserve destination");
        if (f.isFile()) result[QDir(path).relativeFilePath(p)] = digest(p);
        else require(f.isDir(), "Non-regular file: " + p);
    }
    return result;
}
void copy(const QString &from, const QString &to) {
    const auto before = inventory(from); ordinary(to); require(!QFileInfo::exists(to), "Destination occupied: " + to);
    require(QDir().mkpath(to), "Cannot create: " + to);
    QDirIterator it(from, QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System, QDirIterator::Subdirectories);
    int count = 0;
    while (it.hasNext()) {
        const auto p = it.next(); ordinary(p); require(++count <= 8192, "Source changed during copy");
        const auto dest = to + '/' + QDir(from).relativeFilePath(p); ordinary(dest);
        if (QFileInfo(p).isDir()) require(QDir().mkpath(dest), "Cannot create: " + dest);
        else { require(QDir().mkpath(QFileInfo(dest).absolutePath()), "Cannot create folder"); QFile source(p), output(dest);
            require(source.open(QIODevice::ReadOnly) && source.size() <= 512LL * 1024 * 1024 && output.open(QIODevice::WriteOnly | QIODevice::NewOnly), "Cannot copy: " + p);
            const auto expected = source.size(); qint64 remaining = expected;
            while (remaining > 0) { const auto chunk = source.read(qMin<qint64>(remaining, 1024 * 1024)); require(!chunk.isEmpty() && output.write(chunk) == chunk.size(), "Incomplete copy: " + p); remaining -= chunk.size(); }
            require(source.atEnd() && source.size() == expected && output.flush(), "Source changed during copy: " + p); }
    }
    require(inventory(from) == before && inventory(to) == before, "Source changed during copy; candidate preserved: " + to);
}
void move(const QString &from, const QString &to, const QString &phase) {
    ordinary(from); ordinary(to);
    const auto source = QDir::toNativeSeparators(absolute(from));
    const auto destination = QDir::toNativeSeparators(absolute(to));
    const auto nativeSource = QStringLiteral("\\\\?\\") + source;
    const auto nativeDestination = QStringLiteral("\\\\?\\") + destination;
    // No replacement or cross-volume copy fallback. Capture before any Qt/Win32 call.
    if (MoveFileExW(reinterpret_cast<LPCWSTR>(nativeSource.utf16()), reinterpret_cast<LPCWSTR>(nativeDestination.utf16()), 0)) return;
    const DWORD error = GetLastError();
    wchar_t message[2048]{};
    const auto length = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, error, 0, message, 2048, nullptr);
    const auto nativeMessage = length ? QString::fromWCharArray(message, static_cast<int>(length)).trimmed() : QString("unknown (system message unavailable)");
    QString category = "unknown", guidance = "Preserve the journal and paths for inspection; the native error does not establish a cause.";
    if (error == ERROR_SHARING_VIOLATION || error == ERROR_LOCK_VIOLATION) {
        category = "blocking"; guidance = "Finish use of these resources in the owning application, then explicitly try integration again after recovery. No process was closed.";
    } else if (error == ERROR_ACCESS_DENIED || error == ERROR_PRIVILEGE_NOT_HELD) {
        category = "access denied"; guidance = "Check permissions and security policy on the source and destination parent. Access denied alone does not prove an ACL problem or identify a process; no elevation was attempted.";
    } else if (error == ERROR_ALREADY_EXISTS || error == ERROR_FILE_EXISTS) {
        category = "destination occupied"; guidance = "Inspect the existing destination and journal ownership; do not remove or overwrite unknown content.";
    }
    QString resource = "unknown";
    // One non-mutating sharing probe, no enumeration, waits or process termination.
    // This is a later observation, not a replacement for the original error.
    const auto probe = CreateFileW(reinterpret_cast<LPCWSTR>(nativeSource.utf16()), DELETE,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    const DWORD probeError = probe == INVALID_HANDLE_VALUE ? GetLastError() : ERROR_SUCCESS;
    if (probe != INVALID_HANDLE_VALUE) CloseHandle(probe);
    if (probeError == ERROR_SHARING_VIOLATION) resource = source + " (subsequent DELETE-access probe: Windows error 32)";
    require(false, QString("Cannot rename; preserve journal.\nOperation: MoveFileExW (no overwrite)\nPhase: %1\nSource: %2\nDestination: %3\nWindows error: %4\nNative message: %5\nCategory: %6\nBlocking resource: %7\nBlocking process: unknown\nGuidance: %8")
        .arg(phase, source, destination).arg(error).arg(nativeMessage, category, resource, guidance));
}
QString configurationRoot() {
    const auto override = qEnvironmentVariable("ARTEST_SDK_CONFIG_ROOT");
    return absolute(override.isEmpty() ? qEnvironmentVariable("LOCALAPPDATA") + "/ARTest/sdk-authoring" : override);
}
QJsonObject registry(const QString &root) {
    ordinary(root); const auto path = root + "/installations.json";
    if (!QFileInfo::exists(path)) return {{"schema", "artest.schema.sdk-installations.v1"}, {"schemaVersion", 1}, {"profiles", QJsonObject{}}};
    const auto r = load(path);
    require(r.value("schema") == "artest.schema.sdk-installations.v1" && r.value("schemaVersion") == 1 && r.value("profiles").isObject(), "Incompatible local profile; preserve " + path);
    require(r.value("profiles").toObject().size() <= 64, "More than 64 profiles; manual selection required"); return r;
}
QJsonObject manualProfile(const QString &path, const QString &root) {
    const auto cli = absolute(QFileInfo(path).isDir() ? path + "/ARTestCLI.exe" : path);
    const auto profiles = registry(root).value("profiles").toObject(); QJsonObject matched;
    for (auto it = profiles.begin(); it != profiles.end(); ++it) {
        if (absolute(it.value().toObject().value("cli").toString()).compare(cli, Qt::CaseInsensitive) == 0) {
            require(matched.isEmpty(), "Multiple profiles exist for this CLI; select one from the list.");
            matched = it.value().toObject(); matched["name"] = it.key();
        }
    }
    if (!matched.isEmpty()) return matched;
    const auto name = "cli-" + hash(cli.toCaseFolded().toUtf8()).left(16);
    return {{"name", name}, {"cli", cli}, {"engine", QFileInfo(cli).absolutePath() + "/ARTestEngine.dll"},
        {"catalog", root + "/i/" + name + "/extensions"}, {"configuration", root + "/i/" + name + "/configuration"}};
}
QList<QJsonObject> candidates(const QString &root) {
    const auto r = registry(root); const auto profiles = r.value("profiles").toObject(); QList<QJsonObject> result;
    const QString selected = r.value("selected").toString();
    for (auto it = profiles.begin(); it != profiles.end(); ++it) {
        auto p = it.value().toObject(); p["name"] = it.key(); if (it.key() == selected) result.prepend(p); else result.append(p);
    }
    auto paths = qEnvironmentVariable("PATH").split(';', Qt::SkipEmptyParts).mid(0, 32);
    paths << qEnvironmentVariable("ProgramFiles") + "/ARTest" << qEnvironmentVariable("LOCALAPPDATA") + "/Programs/ARTest";
    for (const auto &path : paths) {
        if (!QDir::isAbsolutePath(path) || !QFileInfo::exists(path + "/ARTestCLI.exe")) continue;
        bool known = false; for (const auto &existing : result) if (absolute(existing.value("cli").toString()).compare(absolute(path + "/ARTestCLI.exe"), Qt::CaseInsensitive) == 0) known = true;
        if (known) continue;
        const auto p = manualProfile(path, root); bool found = false;
        for (const auto &existing : result) if (existing.value("name") == p.value("name")) found = true;
        if (!found) result.append(p);
    }
    return result;
}
static bool nested(const QString &a, const QString &b) { return a.compare(b, Qt::CaseInsensitive) == 0 || a.startsWith(b + '/', Qt::CaseInsensitive); }
void checkProfile(const QJsonObject &p) {
    require(QRegularExpression("^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$").match(p.value("name").toString()).hasMatch(), "Invalid profile name");
    for (const auto &key : {"cli", "engine", "catalog", "configuration"}) { require(!p.value(key).toString().isEmpty(), "Incomplete profile"); ordinary(p.value(key).toString()); }
    const auto cli = absolute(p.value("cli").toString()), engine = absolute(p.value("engine").toString());
    require(QFileInfo(cli).fileName().compare("ARTestCLI.exe", Qt::CaseInsensitive) == 0 && QFileInfo(cli).isFile() && QFileInfo(engine).isFile() &&
        engine.compare(QFileInfo(cli).absolutePath() + "/ARTestEngine.dll", Qt::CaseInsensitive) == 0, "Select a separate installation with adjacent ARTestCLI.exe and ARTestEngine.dll");
    const auto catalog = absolute(p.value("catalog").toString()), config = absolute(p.value("configuration").toString());
    require(!nested(catalog, config) && !nested(config, catalog) && QFileInfo(catalog).absolutePath() != catalog && QFileInfo(config).absolutePath() != config,
        "Catalog and configuration must be separate folders, not nested");
    require(!nested(cli, catalog) && !nested(engine, catalog) && !nested(cli, config) && !nested(engine, config), "The runtime must be outside registration outputs");
}
Lock::Lock(const QString &path) {
    ordinary(path); require(QDir().mkpath(QFileInfo(path).absolutePath()), "Cannot create lock folder");
    handle_ = CreateFileW(reinterpret_cast<LPCWSTR>(QDir::toNativeSeparators(path).utf16()), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    require(handle_ != INVALID_HANDLE_VALUE, "Destination occupied or inaccessible; no elevation attempted: " + path);
}
Lock::~Lock() { CloseHandle(handle_); }
static QJsonObject record(const QString &path, const QJsonObject &value) {
    const bool had = QFileInfo::exists(path); const auto old = had ? read(path) : QByteArray{};
    const auto next = QJsonDocument(value).toJson(QJsonDocument::Compact);
    return {{"path", path}, {"hadPrevious", had}, {"previousBase64", QString::fromLatin1(old.toBase64())}, {"previousSha256", had ? hash(old) : QString()},
        {"newBase64", QString::fromLatin1(next.toBase64())}, {"newSha256", hash(next)}};
}
static void checkRecord(const QJsonObject &r, const QString &path) {
    QStringList expected{"path", "hadPrevious", "previousBase64", "previousSha256", "newBase64", "newSha256"}; expected.sort();
    require(r.keys() == expected, "Snapshot has unknown or missing fields; preserved");
    for (const auto &key : {"path", "previousBase64", "previousSha256", "newBase64", "newSha256"}) require(r.value(key).isString(), "Invalid type in snapshot");
    require(r.size() == 6 && r.value("path").isString() && absolute(r.value("path").toString()) == absolute(path) && r.value("hadPrevious").isBool(), "Foreign or incomplete snapshot");
    ordinary(path);
    for (const auto &prefix : {QString("previous"), QString("new")}) {
        const auto encoded = r.value(prefix + "Base64").toString().toLatin1(); const auto bytes = QByteArray::fromBase64(encoded);
        require(bytes.toBase64() == encoded && (prefix == "previous" && !r.value("hadPrevious").toBool() ? bytes.isEmpty() && r.value(prefix + "Sha256") == "" : hash(bytes) == r.value(prefix + "Sha256")), "Corrupt snapshot; preserve journal");
    }
    if (QFileInfo::exists(path)) { const auto h = hash(read(path)); require(h == r.value("newSha256") || (r.value("hadPrevious").toBool() && h == r.value("previousSha256")), "File changed by another writer: " + path); }
    else require(!r.value("hadPrevious").toBool(), "Previous file missing: " + path);
}
static void putRecord(const QJsonObject &r, bool previous) {
    const auto path = r.value("path").toString(); checkRecord(r, path);
    if (previous && !r.value("hadPrevious").toBool()) {
        if (QFileInfo::exists(path)) require(QFile::remove(path), "Could not restore absence: " + path);
    } else write(path, QByteArray::fromBase64(r.value(previous ? "previousBase64" : "newBase64").toString().toLatin1()));
}
Transaction::Transaction(QJsonObject p, QString root) : profile_(std::move(p)), root_(absolute(root)) {
    checkProfile(profile_); ordinary(root_);
    for (const auto &k : {"cli", "engine", "catalog", "configuration"}) profile_[k] = absolute(profile_.value(k).toString());
    selectionLock_ = std::make_unique<Lock>(root_ + "/.artest-installations.lock");
    const auto config = profile_.value("configuration").toString();
    require(!nested(root_ + "/installations.json", profile_.value("catalog").toString()), "Local profile is inside catalog");
    targetLock_ = std::make_unique<Lock>(QFileInfo(config).absolutePath() + "/." + QFileInfo(config).fileName() + ".artest-register.lock");
    require(QDir().mkpath(config) && QDir().mkpath(QFileInfo(profile_.value("catalog").toString()).absolutePath()), "Destination is not writable");
    journalPath_ = config + "/.artest-register-transaction.json";
}
void Transaction::phase(const QString &v) { journal_["phase"] = v; save(journalPath_, journal_); }
QString Transaction::candidate() const { return journal_.value("candidate").toString(); }
QString Transaction::mapping() const { return profile_.value("configuration").toString() + "/.artest-register-scratch." + journal_.value("token").toString() + "/python-environments.json"; }
void Transaction::validateJournal(const QJsonObject &j, bool recovering) const {
    require(j.size() == 13 && j.value("schema") == "artest.schema.sdk-registration-transaction.v1" && j.value("schemaVersion") == 1 && j.value("installation") == profile_.value("name") && j.value("hadCatalog").isBool(), "Incompatible or foreign journal; preserved");
    const auto token = j.value("token").toString(), phaseValue = j.value("phase").toString();
    require(QRegularExpression("^[0-9a-f]{32}$").match(token).hasMatch() && QStringList{"prepared", "backingUp", "promoting", "writingState", "writingProfile", "committed"}.contains(phaseValue), "Invalid phase/token");
    const auto p = j.value("profile").toObject(); require(p.size() == 5 && absolute(p.value("registry").toString()) == root_ + "/installations.json", "Journal belongs to another profile");
    for (const auto &k : {"cli", "engine", "catalog", "configuration"}) require(absolute(p.value(k).toString()) == profile_.value(k), "Journal belongs to another destination");
    const auto catalog = profile_.value("catalog").toString(), config = profile_.value("configuration").toString();
    const auto prefix = QFileInfo(catalog).absolutePath() + "/." + QFileInfo(catalog).fileName();
    require(absolute(j.value("catalog").toString()) == catalog && absolute(j.value("candidate").toString()) == prefix + ".artest-candidate." + token && absolute(j.value("backup").toString()) == prefix + ".artest-backup." + token, "Foreign paths in journal");
    for (const auto &k : {"catalog", "candidate", "backup"}) ordinary(j.value(k).toString());
    for (const auto &k : {"previousCatalogInventory", "candidateCatalogInventory"}) {
        require(j.value(k).isObject(), "Inventory missing"); const auto inv = j.value(k).toObject(); require(inv.size() <= 8192, "Inventory too large");
        for (auto it = inv.begin(); it != inv.end(); ++it) require(!it.key().isEmpty() && !QDir::isAbsolutePath(it.key()) && !it.key().contains('\\') && !it.key().split('/').contains("..") && QRegularExpression("^[0-9a-f]{64}$").match(it.value().toString()).hasMatch(), "Invalid inventory");
    }
    require(j.value("hadCatalog").toBool() || j.value("previousCatalogInventory").toObject().isEmpty(), "Previous inventory has no ownership");
    const auto files = j.value("files").toObject(); require(files.size() == 3, "Incomplete snapshots");
    checkRecord(files.value("state").toObject(), config + "/registrations.json"); checkRecord(files.value("mapping").toObject(), config + "/python-environments.json"); checkRecord(files.value("profile").toObject(), root_ + "/installations.json");
    const auto c = j.value("candidate").toString(), b = j.value("backup").toString();
    const bool C = QFileInfo::exists(c), B = QFileInfo::exists(b), A = QFileInfo::exists(catalog), had = j.value("hadCatalog").toBool();
    if (C) require(inventory(c) == j.value("candidateCatalogInventory").toObject(), "Candidate changed; preserved");
    if (B) require(had && inventory(b) == j.value("previousCatalogInventory").toObject(), "Backup changed; preserved");
    if (recovering) return;
    const bool old = A && had && inventory(catalog) == j.value("previousCatalogInventory").toObject();
    const bool next = A && inventory(catalog) == j.value("candidateCatalogInventory").toObject();
    bool valid = false;
    if (phaseValue == "prepared") valid = C && !B && (had ? old : !A);
    if (phaseValue == "backingUp") valid = C && (had ? ((old && !B) || (!A && B)) : (!A && !B));
    if (phaseValue == "promoting") valid = (C != next) && (had == B) && (!A || next);
    if (phaseValue == "writingState" || phaseValue == "writingProfile") valid = !C && next && (had == B);
    if (phaseValue == "committed") valid = !C && next && (!B || had);
    require(valid, "Ambiguous topology; preserve journal, catalog and backups");
    if (phaseValue == "committed") for (const auto &key : {"state", "mapping", "profile"}) { const auto r = files.value(key).toObject(); require(hash(read(r.value("path").toString())) == r.value("newSha256"), "Committed selection changed"); }
}
void Transaction::recover() {
    const auto cursorPath = journalPath_ + ".recovery";
    if (!QFileInfo::exists(journalPath_)) {
        if (QFileInfo::exists(cursorPath)) {
            const auto cursor = load(cursorPath);
            require(cursor.size() == 4 && cursor.value("format") == "ARTestDev.RegistrationRecovery.1" && cursor.value("step") == "done" && QRegularExpression("^[0-9a-f]{32}$").match(cursor.value("token").toString()).hasMatch(), "Orphaned cursor; preserve evidence for inspection");
            const auto archived = journalPath_ + ".rolled-back." + cursor.value("token").toString();
            require(hash(read(archived)) == cursor.value("journalSha256"), "Recovery file changed");
            move(cursorPath, cursorPath + ".done." + cursor.value("token").toString(), "recovery/archive-cursor");
        }
        return;
    }
    journal_ = load(journalPath_); const auto bytes = read(journalPath_); QJsonObject cursor;
    const auto catalog = journal_.value("catalog").toString(), c = candidate(), backup = journal_.value("backup").toString();
    const auto token = journal_.value("token").toString();
    if (QFileInfo::exists(cursorPath)) {
        cursor = load(cursorPath); require(cursor.size() == 4 && cursor.value("format") == "ARTestDev.RegistrationRecovery.1" && cursor.value("journalSha256") == hash(bytes) && cursor.value("token") == token, "Corrupt recovery cursor; preserved");
        validateJournal(journal_, true);
    } else {
        validateJournal(journal_, false);
        if (journal_.value("phase") == "committed") { move(journalPath_, journalPath_ + ".committed." + token, "committed/archive-journal"); journal_ = {}; return; }
        const auto ph = journal_.value("phase").toString();
        const bool promoted = ph == "writingState" || ph == "writingProfile" || (ph == "promoting" && QFileInfo::exists(catalog) && !QFileInfo::exists(c));
        cursor = {{"format", "ARTestDev.RegistrationRecovery.1"}, {"journalSha256", hash(bytes)}, {"step", promoted ? "unpromote" : "restore"}, {"token", token}}; save(cursorPath, cursor);
    }
    auto advance = [&](const QString &step) { cursor["step"] = step; save(cursorPath, cursor); };
    const auto previous = journal_.value("previousCatalogInventory").toObject(), next = journal_.value("candidateCatalogInventory").toObject();
    if (cursor.value("step") == "unpromote") {
        if (QFileInfo::exists(catalog)) { require(!QFileInfo::exists(c) && inventory(catalog) == next, "Ambiguous rollback"); move(catalog, c, "recovery/unpromote"); }
        else require(QFileInfo::exists(c) && inventory(c) == next, "Candidate missing during rollback");
        advance("restore");
    }
    if (cursor.value("step") == "restore") {
        if (journal_.value("hadCatalog").toBool()) {
            if (QFileInfo::exists(backup)) { require(!QFileInfo::exists(catalog) && inventory(backup) == previous, "Ambiguous restoration"); move(backup, catalog, "recovery/restore"); }
            else require(QFileInfo::exists(catalog) && inventory(catalog) == previous, "Cannot verify previous catalog");
        } else require(!QFileInfo::exists(catalog), "Foreign catalog during rollback");
        advance("files");
    }
    if (cursor.value("step") == "files" || cursor.value("step") == "done") {
        require(!QFileInfo::exists(backup) && (journal_.value("hadCatalog").toBool() ? QFileInfo::exists(catalog) && inventory(catalog) == previous : !QFileInfo::exists(catalog)), "Recovery topology changed; preserve evidence");
    }
    if (cursor.value("step") == "files") {
        const auto files = journal_.value("files").toObject(); for (const auto &k : {"state", "mapping", "profile"}) putRecord(files.value(k).toObject(), true);
        advance("done");
    }
    require(cursor.value("step") == "done", "Unknown recovery phase");
    for (const auto &key : {"state", "mapping", "profile"}) {
        const auto record = journal_.value("files").toObject().value(key).toObject();
        const auto path = record.value("path").toString();
        require(record.value("hadPrevious").toBool() ? QFileInfo::exists(path) && hash(read(path)) == record.value("previousSha256") : !QFileInfo::exists(path), "Selection restoration unconfirmed; preserve journal");
    }
    move(journalPath_, journalPath_ + ".rolled-back." + token, "recovery/archive-journal");
    move(cursorPath, cursorPath + ".done." + token, "recovery/archive-cursor");
    journal_ = {};
}
QString Transaction::recoverAfterFailure(const QString &original) {
    try {
        recover();
        return original + "\nRecovery finished; previous selection preserved unless a transaction was already committed. Evidence files are retained.";
    } catch (const std::exception &e) {
        return original + "\nRECOVERY REQUIRED: " + QString::fromUtf8(e.what())
            + "\nPreserve the journal and files; do not delete locks/receipts or retry while another writer is active.";
    }
}
void Transaction::stage(const QString &package, const QString &receipt, const QString &revision, const QString &extension, const QString &language) {
    require(!QFileInfo::exists(journalPath_), "Recovery pending");
    const auto catalog = profile_.value("catalog").toString(), config = profile_.value("configuration").toString();
    const auto statePath = config + "/registrations.json", mappingPath = config + "/python-environments.json";
    auto state = QFileInfo::exists(statePath) ? load(statePath) : QJsonObject{{"schema", "artest.schema.sdk-registration-state.v1"}, {"schemaVersion", 1}, {"registrations", QJsonObject{}}};
    require(state.value("schema") == "artest.schema.sdk-registration-state.v1" && state.value("schemaVersion") == 1 && state.value("registrations").isObject(), "Incompatible registration state");
    auto registrations = state.value("registrations").toObject(); const auto prior = registrations.value(extension).toObject();
    auto associations = QFileInfo::exists(mappingPath) ? load(mappingPath) : QJsonObject{};
    const auto packageName = "registered-" + hash(extension.toUtf8()).left(16), token = QUuid::createUuid().toString(QUuid::Id128);
    const auto prefix = QFileInfo(catalog).absolutePath() + "/." + QFileInfo(catalog).fileName();
    const auto c = prefix + ".artest-candidate." + token, backup = prefix + ".artest-backup." + token;
    const bool had = QFileInfo::exists(catalog); const auto previous = had ? inventory(catalog) : QJsonObject{};
    if (had) copy(catalog, c); else require(QDir().mkpath(c), "Cannot create candidate");
    QSet<QString> ids; QString active;
    for (const auto &dir : QDir(c).entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden)) {
        const auto path = c + '/' + dir + "/artest-extension.json"; if (!QFileInfo::exists(path)) continue;
        const auto id = load(path).value("extensionId").toString(); require(!id.isEmpty() && !ids.contains(id), "Duplicate IDs in catalog; not published"); ids.insert(id); if (id == extension) active = dir;
    }
    if (!active.isEmpty()) {
        require(!prior.isEmpty() && active == packageName && prior.value("packageName") == active && inventory(c + '/' + active) == prior.value("inventory").toObject(), "Identity collision or changed ownership; package is not replaced");
        move(c + '/' + active, prefix + ".artest-retired-package." + token, "staging/retire-package");
    } else require(prior.isEmpty(), "State has no active package; inspection required");
    require(!QFileInfo::exists(c + '/' + packageName), "Folder name occupied by foreign files"); copy(package, c + '/' + packageName);
    const auto manifest = load(package + "/artest-extension.json"); require(manifest.value("extensionId") == extension, "Package identity differs from project");
    if (language == "python") associations[extension] = receipt; else associations.remove(extension);
    if (prior.value("revisionId") != revision || prior.value("inventory").toObject() != inventory(package)) registrations[extension] = QJsonObject{{"language", language}, {"packageName", packageName}, {"revisionId", revision}, {"version", manifest.value("version")}, {"package", package}, {"receipt", receipt.isEmpty() ? QJsonValue(QJsonValue::Null) : QJsonValue(receipt)}, {"inventory", inventory(package)}, {"registeredAtUtc", QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)}};
    state["registrations"] = registrations;
    auto selection = registry(root_); auto profiles = selection.value("profiles").toObject(); auto profile = profile_; const auto name = profile.take("name"); profiles[name.toString()] = profile; selection["profiles"] = profiles; selection["selected"] = name;
    profile["registry"] = root_ + "/installations.json";
    journal_ = {{"schema", "artest.schema.sdk-registration-transaction.v1"}, {"schemaVersion", 1}, {"installation", name}, {"profile", profile}, {"token", token}, {"phase", "prepared"}, {"catalog", catalog}, {"candidate", c}, {"backup", backup}, {"hadCatalog", had}, {"previousCatalogInventory", previous}, {"candidateCatalogInventory", inventory(c)},
        {"files", QJsonObject{{"state", record(statePath, state)}, {"mapping", record(mappingPath, associations)}, {"profile", record(root_ + "/installations.json", selection)}}}};
    // Journal has the same 13 fields as registration.ps1; public data is unchanged.
    save(journalPath_, journal_); save(mapping(), associations);
}
void Transaction::promote() {
    validateJournal(journal_, false);
    phase("backingUp"); if (journal_.value("hadCatalog").toBool()) move(journal_.value("catalog").toString(), journal_.value("backup").toString(), "backingUp");
    phase("promoting"); move(candidate(), journal_.value("catalog").toString(), "promoting");
    phase("writingState"); const auto files = journal_.value("files").toObject(); putRecord(files.value("state").toObject(), false); putRecord(files.value("mapping").toObject(), false);
}
QString Transaction::commit() {
    validateJournal(journal_, false); phase("writingProfile"); putRecord(journal_.value("files").toObject().value("profile").toObject(), false);
    phase("committed");
    try { recover(); }
    catch (const std::exception &e) { return "Publication committed; evidence archive pending: " + QString::fromUtf8(e.what()); }
    return {};
}
}
