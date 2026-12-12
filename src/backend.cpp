#include "backend.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTimer>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {

bool isWindowsStoreStub(const QString &path) {
    return path.contains(QStringLiteral("Microsoft/WindowsApps"), Qt::CaseInsensitive)
        || path.contains(QStringLiteral("Microsoft\\WindowsApps"), Qt::CaseInsensitive);
}

QString findPythonExecutable() {
    for (const char *name : {"python3", "python", "py"}) {
        const QString found = QStandardPaths::findExecutable(QLatin1String(name));
        if (!found.isEmpty() && !isWindowsStoreStub(found))
            return found;
    }
    return {};
}

QString findManagerBinary() {
    const QString appDir = QCoreApplication::applicationDirPath();
#ifdef Q_OS_WIN
    const QStringList names = {"manager.exe"};
#else
    const QStringList names = {"manager"};
#endif
    for (const QString &name : names) {
        const QString candidate = appDir + "/" + name;
        if (QFileInfo::exists(candidate))
            return QFileInfo(candidate).absoluteFilePath();
    }
    return {};
}

void hideConsoleOnWindows(QProcess *proc) {
#ifdef Q_OS_WIN
    proc->setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments *args) {
        args->flags |= CREATE_NO_WINDOW;
    });
#else
    Q_UNUSED(proc);
#endif
}

QString localAgyPath() {
    return QDir::homePath() + "/.local/bin/agy.real";
}

QVariantMap makeTarget(const QString &id, const QString &cliKey, const QString &name,
                       const QString &path = {}, const QString &status = "not found",
                       bool explicitPath = false) {
    QVariantMap map;
    map["id"] = id;
    map["cliKey"] = cliKey;
    map["name"] = name;
    map["path"] = path;
    map["status"] = status;
    map["explicitPath"] = explicitPath;
    map["needsRoot"] = !path.isEmpty() && Backend::needsElevation(path);
    return map;
}

} // namespace

Backend::Backend(bool autoRefresh, QObject *parent) : QObject(parent) {
    m_managerScript = findManagerScript();
    initTargets();

    if (m_managerScript.isEmpty() && findManagerBinary().isEmpty()) {
        m_statusText = tr("manager.py not found");
        appendLog(tr("Error: could not locate manager.py beside the app or in the project directory."));
    } else if (autoRefresh) {
        QTimer::singleShot(0, this, &Backend::refresh);
    }
}

Backend::~Backend() {
    if (m_process) {
        m_process->disconnect(this);
        if (m_process->state() != QProcess::NotRunning) {
            m_process->kill();
            m_process->waitForFinished(500);
        }
        delete m_process;
        m_process = nullptr;
    }
}

QString Backend::findManagerScript() {
    if (const QString env = qEnvironmentVariable("AGYPATCH_MANAGER_PY"); !env.isEmpty() && QFileInfo::exists(env))
        return QFileInfo(env).absoluteFilePath();

    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList candidates = {
        appDir + "/manager.py",
        appDir + "/../manager.py",
        appDir + "/../share/agypatch/manager.py",
        QDir::currentPath() + "/manager.py",
        QDir::homePath() + "/Work/agypatch/manager.py",
        QDir::homePath() + "/Work/eligibility-antigravity-patcher/manager.py",
    };
    for (const QString &path : candidates) {
        if (QFileInfo::exists(path))
            return QFileInfo(path).absoluteFilePath();
    }
    return {};
}

bool Backend::needsElevation(const QString &path) {
    if (path.isEmpty())
        return false;
    const QFileInfo info(path);
    if (!info.exists())
        return false;
    return !info.isWritable();
}

void Backend::initTargets() {
    m_targets.clear();
    m_targets.append(makeTarget("cli-system", "cli", tr("Antigravity CLI (system)")));
    if (QFileInfo::exists(localAgyPath()))
        m_targets.append(makeTarget("cli-local", "cli", tr("Antigravity CLI (local)"), localAgyPath(), "checking", true));
    m_targets.append(makeTarget("manager", "manager", tr("Antigravity Manager")));
    m_targets.append(makeTarget("ide", "ide", tr("Antigravity IDE")));
    m_targets.append(makeTarget("extension", "extension", tr("Antigravity Extension")));
    m_selectedIndex = 0;
    emit targetsChanged();
    emit selectedIndexChanged();
}

void Backend::setSelectedIndex(int index) {
    if (index < 0 || index >= m_targets.size() || index == m_selectedIndex)
        return;
    m_selectedIndex = index;
    emit selectedIndexChanged();
}

int Backend::patchedCount() const {
    int count = 0;
    for (const QVariant &v : m_targets)
        if (v.toMap().value("status").toString() == "patched")
            ++count;
    return count;
}

int Backend::unpatchedCount() const {
    int count = 0;
    for (const QVariant &v : m_targets)
        if (v.toMap().value("status").toString() == "unpatched")
            ++count;
    return count;
}

int Backend::foundCount() const {
    int count = 0;
    for (const QVariant &v : m_targets)
        if (!v.toMap().value("path").toString().isEmpty())
            ++count;
    return count;
}

QList<Backend::ParsedTarget> Backend::parseStatusOutput(const QString &output) {
    QList<ParsedTarget> results;
    static const QRegularExpression headerRe(R"(^===\s+.*\((cli|manager|ide|extension)\)\s+===$)");
    static const QRegularExpression targetRe(R"(^\s*target:\s+(.+?)\s*$)");
    static const QRegularExpression statusRe(R"(^\s*\[[^\]]+\]\s*status:\s+(.+?)\s*$)");
    static const QRegularExpression notFoundRe(R"(^\s*\[[^\]]+\]\s*not found)");

    ParsedTarget current;
    bool inSection = false;
    auto flush = [&] {
        if (inSection && !current.key.isEmpty()) {
            if (current.status.isEmpty())
                current.status = "not found";
            results.append(current);
        }
        current = {};
        inSection = false;
    };

    const QStringList lines = output.split('\n');
    for (const QString &rawLine : lines) {
        const QString line = rawLine.trimmed();
        if (const auto m = headerRe.match(line); m.hasMatch()) {
            flush();
            inSection = true;
            current.key = m.captured(1);
            continue;
        }
        if (!inSection)
            continue;
        if (const auto m = targetRe.match(rawLine); m.hasMatch()) {
            current.path = m.captured(1).trimmed();
        } else if (const auto m = statusRe.match(rawLine); m.hasMatch()) {
            current.status = m.captured(1).trimmed();
        } else if (notFoundRe.match(rawLine).hasMatch()) {
            current.status = "not found";
        }
    }
    flush();
    return results;
}

void Backend::applyParsedStatuses(const QList<ParsedTarget> &parsed, const QString &onlyTargetId) {
    for (const ParsedTarget &entry : parsed) {
        for (int i = 0; i < m_targets.size(); ++i) {
            QVariantMap map = m_targets[i].toMap();
            const QString id = map.value("id").toString();
            const QString key = map.value("cliKey").toString();
            const bool matches = !onlyTargetId.isEmpty()
                ? (id == onlyTargetId)
                : (key == entry.key && !map.value("explicitPath").toBool());
            if (!matches)
                continue;
            if (!entry.path.isEmpty())
                map["path"] = entry.path;
            map["status"] = entry.status;
            map["needsRoot"] = !map.value("path").toString().isEmpty()
                && needsElevation(map.value("path").toString());
            m_targets[i] = map;
        }
    }
    emit targetsChanged();
}

void Backend::setBusy(bool busy) {
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void Backend::setStatusText(const QString &text) {
    if (m_statusText == text)
        return;
    m_statusText = text;
    emit statusTextChanged();
}

void Backend::appendLog(const QString &line) {
    if (line.isEmpty())
        return;
    if (!m_logText.isEmpty())
        m_logText += '\n';
    m_logText += line;
    emit logTextChanged();
}

void Backend::clearLog() {
    if (m_logText.isEmpty())
        return;
    m_logText.clear();
    emit logTextChanged();
}

void Backend::setTargetOverride(int index, const QString &path) {
    if (index < 0 || index >= m_targets.size())
        return;
    const QString cleaned = path.trimmed();
    QVariantMap map = m_targets[index].toMap();
    map["path"] = cleaned;
    map["explicitPath"] = !cleaned.isEmpty();
    map["needsRoot"] = !cleaned.isEmpty() && needsElevation(cleaned);
    map["status"] = cleaned.isEmpty() ? "not found" : "checking";
    m_targets[index] = map;
    emit targetsChanged();
    refresh();
}

void Backend::refresh() {
    const QString managerBin = findManagerBinary();
    QString program;
    QStringList baseArgs;

    if (!managerBin.isEmpty()) {
        program = managerBin;
    } else {
        if (m_managerScript.isEmpty()) {
            m_managerScript = findManagerScript();
            emit managerScriptChanged();
            if (m_managerScript.isEmpty()) {
                setStatusText(tr("manager.py not found"));
                return;
            }
        }
        const QString python = findPythonExecutable();
        if (python.isEmpty()) {
            setStatusText(tr("python3 not found"));
            appendLog(tr("Error: python3 is required to run manager.py."));
            return;
        }
        program = python;
        baseArgs << m_managerScript;
    }

    Job scanAll;
    scanAll.label = tr("Scanning targets...");
    scanAll.program = program;
    scanAll.args = baseArgs + QStringList{"status"};
    scanAll.isStatus = true;
    enqueueJob(scanAll);

    // Also inspect any targets with explicit paths (like ~/.local/bin/agy.real).
    for (const QVariant &v : m_targets) {
        const QVariantMap map = v.toMap();
        if (!map.value("explicitPath").toBool())
            continue;
        const QString path = map.value("path").toString();
        const QString key = map.value("cliKey").toString();
        if (path.isEmpty() || !QFileInfo::exists(path))
            continue;
        Job scanOne;
        scanOne.label = tr("Checking %1...").arg(map.value("name").toString());
        scanOne.targetId = map.value("id").toString();
        scanOne.program = program;
        scanOne.args = baseArgs + QStringList{"--path-" + key, path, "status", key};
        scanOne.isStatus = true;
        enqueueJob(scanOne);
    }
}

Backend::Job Backend::makeActionJob(const QVariantMap &target, const QString &action) const {
    const QString key = target.value("cliKey").toString();
    const QString path = target.value("path").toString();
    const QString name = target.value("name").toString();
    const bool useRoot = target.value("needsRoot").toBool();
    const QString managerBin = findManagerBinary();
    const QString pkexec = QStandardPaths::findExecutable("pkexec");

    QString runnerProgram;
    QStringList runnerArgs;
    if (!managerBin.isEmpty()) {
        runnerProgram = managerBin;
    } else {
        runnerProgram = findPythonExecutable();
        runnerArgs << m_managerScript;
    }
    if (!path.isEmpty())
        runnerArgs << ("--path-" + key) << path;
    runnerArgs << action << key;

    Job job;
    job.label = (action == "patch") ? tr("Patching %1...").arg(name) : tr("Restoring %1...").arg(name);
    job.targetId = target.value("id").toString();
    job.refreshAfter = true;

    if (useRoot && !pkexec.isEmpty()) {
        job.program = pkexec;
        job.args = QStringList{runnerProgram} + runnerArgs;
    } else {
        job.program = runnerProgram;
        job.args = runnerArgs;
    }
    return job;
}

void Backend::patchSelected() {
    if (m_selectedIndex < 0 || m_selectedIndex >= m_targets.size())
        return;
    const QVariantMap target = m_targets[m_selectedIndex].toMap();
    const QString status = target.value("status").toString();
    if (status == "not found" || status == "unknown" || target.value("path").toString().isEmpty()) {
        setStatusText(tr("Target cannot be patched right now"));
        return;
    }
    enqueueJob(makeActionJob(target, "patch"));
}

void Backend::restoreSelected() {
    if (m_selectedIndex < 0 || m_selectedIndex >= m_targets.size())
        return;
    const QVariantMap target = m_targets[m_selectedIndex].toMap();
    if (target.value("path").toString().isEmpty()) {
        setStatusText(tr("Target not found"));
        return;
    }
    enqueueJob(makeActionJob(target, "restore"));
}

void Backend::patchAll() {
    int queued = 0;
    for (const QVariant &v : m_targets) {
        const QVariantMap target = v.toMap();
        if (target.value("status").toString() == "unpatched" && !target.value("path").toString().isEmpty()) {
            enqueueJob(makeActionJob(target, "patch"));
            ++queued;
        }
    }
    if (queued == 0)
        setStatusText(tr("All detected targets are already patched"));
}

void Backend::restoreAll() {
    int queued = 0;
    for (const QVariant &v : m_targets) {
        const QVariantMap target = v.toMap();
        if (target.value("status").toString() == "patched" && !target.value("path").toString().isEmpty()) {
            enqueueJob(makeActionJob(target, "restore"));
            ++queued;
        }
    }
    if (queued == 0)
        setStatusText(tr("No patched targets to restore"));
}

void Backend::enqueueJob(const Job &job) {
    m_queue.enqueue(job);
    if (!m_busy)
        runNextJob();
}

void Backend::runNextJob() {
    if (m_queue.isEmpty()) {
        setBusy(false);
        m_locker.reset();
        return;
    }

    if (!m_locker)
        m_locker = std::make_unique<QEventLoopLocker>();

    setBusy(true);
    m_activeJob = m_queue.dequeue();
    m_stdoutBuffer.clear();
    m_stderrBuffer.clear();
    setStatusText(m_activeJob.label);

    if (!m_process) {
        m_process = new QProcess(this);
        hideConsoleOnWindows(m_process);
        connect(m_process, &QProcess::readyReadStandardOutput, this, [this] {
            m_stdoutBuffer += QString::fromUtf8(m_process->readAllStandardOutput());
        });
        connect(m_process, &QProcess::readyReadStandardError, this, [this] {
            m_stderrBuffer += QString::fromUtf8(m_process->readAllStandardError());
        });
        connect(m_process, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus exitStatus) {
            m_stdoutBuffer += QString::fromUtf8(m_process->readAllStandardOutput());
            m_stderrBuffer += QString::fromUtf8(m_process->readAllStandardError());

            const QString combined = (m_stdoutBuffer + "\n" + m_stderrBuffer).trimmed();
            if (!combined.isEmpty() && (!m_activeJob.isStatus || exitCode != 0))
                appendLog(combined);

            if (m_activeJob.isStatus) {
                const auto parsed = parseStatusOutput(m_stdoutBuffer);
                applyParsedStatuses(parsed, m_activeJob.targetId);
                setStatusText(tr("%1 patched, %2 unpatched").arg(patchedCount()).arg(unpatchedCount()));
            } else if (exitStatus == QProcess::NormalExit && exitCode == 0) {
                setStatusText(tr("Done"));
                if (m_activeJob.refreshAfter && m_queue.isEmpty())
                    refresh();
            } else {
                setStatusText(tr("Action failed (exit %1)").arg(exitCode));
            }

            runNextJob();
        });
        connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
            appendLog(tr("Process error (%1): %2").arg(static_cast<int>(error)).arg(m_process->errorString()));
            setStatusText(tr("Failed to start process"));
            if (m_process->state() == QProcess::NotRunning)
                runNextJob();
        });
    }

    appendLog("$ " + m_activeJob.program + " " + m_activeJob.args.join(' '));
    m_process->start(m_activeJob.program, m_activeJob.args);
}
