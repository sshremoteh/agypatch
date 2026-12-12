#pragma once

#include <QEventLoopLocker>
#include <QObject>
#include <QProcess>
#include <QQueue>
#include <QStringList>
#include <QVariantList>
#include <memory>

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList targets READ targets NOTIFY targetsChanged)
    Q_PROPERTY(int selectedIndex READ selectedIndex WRITE setSelectedIndex NOTIFY selectedIndexChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(QString logText READ logText NOTIFY logTextChanged)
    Q_PROPERTY(QString managerScript READ managerScript NOTIFY managerScriptChanged)
    Q_PROPERTY(int patchedCount READ patchedCount NOTIFY targetsChanged)
    Q_PROPERTY(int unpatchedCount READ unpatchedCount NOTIFY targetsChanged)
    Q_PROPERTY(int foundCount READ foundCount NOTIFY targetsChanged)

public:
    struct ParsedTarget {
        QString key;
        QString path;
        QString status;
    };

    explicit Backend(bool autoRefresh = true, QObject *parent = nullptr);
    ~Backend() override;

    QVariantList targets() const { return m_targets; }
    int selectedIndex() const { return m_selectedIndex; }
    void setSelectedIndex(int index);
    bool busy() const { return m_busy; }
    QString statusText() const { return m_statusText; }
    QString logText() const { return m_logText; }
    QString managerScript() const { return m_managerScript; }

    int patchedCount() const;
    int unpatchedCount() const;
    int foundCount() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void patchSelected();
    Q_INVOKABLE void restoreSelected();
    Q_INVOKABLE void patchAll();
    Q_INVOKABLE void restoreAll();
    Q_INVOKABLE void clearLog();
    Q_INVOKABLE void setTargetOverride(int index, const QString &path);

    // Pure helpers used by the unit tests and the backend alike.
    static QList<ParsedTarget> parseStatusOutput(const QString &output);
    static QString findManagerScript();
    static bool needsElevation(const QString &path);

signals:
    void targetsChanged();
    void selectedIndexChanged();
    void busyChanged();
    void statusTextChanged();
    void logTextChanged();
    void managerScriptChanged();

private:
    struct Job {
        QString label;
        QString targetId;
        QString program;
        QStringList args;
        bool isStatus = false;
        bool refreshAfter = false;
    };

    void initTargets();
    void enqueueJob(const Job &job);
    void runNextJob();
    void appendLog(const QString &line);
    void setBusy(bool busy);
    void setStatusText(const QString &text);
    void applyParsedStatuses(const QList<ParsedTarget> &parsed, const QString &onlyTargetId = {});
    Job makeActionJob(const QVariantMap &target, const QString &action) const;

    QString m_managerScript;
    QVariantList m_targets;
    int m_selectedIndex = 0;
    bool m_busy = false;
    QString m_statusText;
    QString m_logText;
    QQueue<Job> m_queue;
    Job m_activeJob;
    QString m_stdoutBuffer;
    QString m_stderrBuffer;
    QProcess *m_process = nullptr;
    std::unique_ptr<QEventLoopLocker> m_locker;
};
