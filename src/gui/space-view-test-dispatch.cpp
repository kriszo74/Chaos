// Thin selector dispatcher for the split desktop Qt test executables.
// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QList>
#include <QPair>
#include <QProcess>
#include <QProcessEnvironment>
#include <QString>
#include <QStringList>

#include <cstdio>

namespace {

struct Topic
{
    QString binary;
    QList<QString> functions;
};

const QStringList &topicBinaries()
{
    static const QStringList binaries{
        QStringLiteral("gui-rendering-test"),
        QStringLiteral("gui-input-test"),
        QStringLiteral("gui-popup-test"),
        QStringLiteral("gui-run-lifecycle-test"),
    };
    return binaries;
}

QString binaryPath(const QString &name)
{
    return QDir(QCoreApplication::applicationDirPath()).absoluteFilePath(name);
}

bool queryFunctions(const QString &binary, QList<QString> &functions)
{
    QProcess process;
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));
    process.setProcessEnvironment(environment);
    process.start(binary, QStringList{QStringLiteral("-functions")});
    if (!process.waitForStarted(5000)) {
        std::fprintf(stderr, "space-view-test: cannot start %s: %s\n",
                     qPrintable(binary), qPrintable(process.errorString()));
        return false;
    }
    if (!process.waitForFinished(30000)) {
        process.kill();
        process.waitForFinished(5000);
        std::fprintf(stderr, "space-view-test: timed out listing functions from %s\n",
                     qPrintable(binary));
        return false;
    }
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        std::fprintf(stderr, "space-view-test: %s -functions exited with status %d\n%s%s",
                     qPrintable(binary), process.exitCode(),
                     process.readAllStandardError().constData(),
                     process.readAllStandardOutput().constData());
        return false;
    }
    const QString output = QString::fromUtf8(process.readAllStandardOutput());
    functions.clear();
    for (const QString &rawLine : output.split(QLatin1Char('\n'))) {
        const QString line = rawLine.trimmed();
        if (!line.endsWith(QStringLiteral("()")))
            continue;
        const QString name = line.left(line.size() - 2);
        if (!name.isEmpty() && !functions.contains(name))
            functions.append(name);
    }
    return true;
}

bool loadTopics(QList<Topic> &topics)
{
    topics.clear();
    for (const QString &binaryName : topicBinaries()) {
        const QString path = binaryPath(binaryName);
        if (!QFileInfo::exists(path)) {
            std::fprintf(stderr, "space-view-test: missing topic test executable %s\n",
                         qPrintable(path));
            return false;
        }
        Topic topic;
        topic.binary = binaryName;
        if (!queryFunctions(path, topic.functions))
            return false;
        topics.append(topic);
    }
    return true;
}

bool optionTakesValue(const QString &option)
{
    static const QStringList options{
        QStringLiteral("-platform"),
        QStringLiteral("-platformpluginpath"),
        QStringLiteral("-platformtheme"),
        QStringLiteral("-plugin"),
        QStringLiteral("-display"),
        QStringLiteral("-geometry"),
        QStringLiteral("-screen"),
        QStringLiteral("-stylesheet"),
        QStringLiteral("-qwindowgeometry"),
        QStringLiteral("-qwindowtitle"),
        QStringLiteral("-qwindowicon"),
        QStringLiteral("-o"),
        QStringLiteral("-output"),
        QStringLiteral("-eventdelay"),
        QStringLiteral("-keydelay"),
        QStringLiteral("-mousedelay"),
        QStringLiteral("-maxwarnings"),
        QStringLiteral("-iterations"),
        QStringLiteral("-repeat"),
        QStringLiteral("-perfcounter"),
        QStringLiteral("-median"),
        QStringLiteral("-minimumtotal"),
        QStringLiteral("-minimumvalue"),
        QStringLiteral("-style"),
        QStringLiteral("-session"),
        QStringLiteral("-fps"),
    };
    return options.contains(option);
}

QString normalizedSelector(const QString &selector)
{
    const int dataSeparator = selector.indexOf(QLatin1Char(':'));
    QString name = dataSeparator >= 0 ? selector.left(dataSeparator) : selector;
    const QString suffix = dataSeparator >= 0 ? selector.mid(dataSeparator) : QString();
    if (name.endsWith(QStringLiteral("()")))
        name.chop(2);
    return name + suffix;
}

QString selectorFunctionName(const QString &selector)
{
    const QString normalized = normalizedSelector(selector);
    const int dataSeparator = normalized.indexOf(QLatin1Char(':'));
    return dataSeparator >= 0 ? normalized.left(dataSeparator) : normalized;
}

bool runTopic(const QString &binary, const QStringList &arguments)
{
    QProcess process;
    process.setProcessChannelMode(QProcess::ForwardedChannels);
    process.setProcessEnvironment(QProcessEnvironment::systemEnvironment());
    process.start(binary, arguments);
    if (!process.waitForStarted(5000)) {
        std::fprintf(stderr, "space-view-test: cannot start %s: %s\n",
                     qPrintable(binary), qPrintable(process.errorString()));
        return false;
    }
    process.waitForFinished(-1);
    if (process.exitStatus() != QProcess::NormalExit) {
        std::fprintf(stderr, "space-view-test: %s crashed\n", qPrintable(binary));
        return false;
    }
    return process.exitCode() == 0;
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication application(argc, argv);

    QStringList options;
    QStringList selectors;
    const QStringList arguments = application.arguments().mid(1);
    for (int i = 0; i < arguments.size(); ++i) {
        const QString &argument = arguments.at(i);
        if (argument.startsWith(QLatin1Char('-'))) {
            options.append(argument);
            if (optionTakesValue(argument) && i + 1 < arguments.size()) {
                options.append(arguments.at(++i));
            }
        } else if (!argument.isEmpty()) {
            selectors.append(argument);
        }
    }

    if (options.contains(QStringLiteral("-help")) || options.contains(QStringLiteral("--help"))) {
        std::printf("Usage: space-view-test [QtTest options] [selector ...]\n"
                    "Routes selectors to gui-rendering-test, gui-input-test, gui-popup-test and\n"
                    "gui-run-lifecycle-test. Use -functions to list every selector.\n");
        return 0;
    }

    QList<Topic> topics;
    if (!loadTopics(topics))
        return 1;

    if (options.contains(QStringLiteral("-functions"))) {
        for (const Topic &topic : topics) {
            for (const QString &function : topic.functions)
                std::printf("%s()\n", qPrintable(function));
        }
        return 0;
    }

    QList<QStringList> grouped;
    grouped.resize(topics.size());
    int topicsToRun = topics.size();
    if (!selectors.isEmpty()) {
        topicsToRun = 0;
        for (const QString &selector : selectors) {
            const QString functionName = selectorFunctionName(selector);
            bool matched = false;
            for (int topicIndex = 0; topicIndex < topics.size(); ++topicIndex) {
                if (topics.at(topicIndex).functions.contains(functionName)) {
                    if (grouped.at(topicIndex).isEmpty())
                        ++topicsToRun;
                    grouped[topicIndex].append(normalizedSelector(selector));
                    matched = true;
                    break;
                }
            }
            if (!matched) {
                std::fprintf(stderr, "space-view-test: unknown test selector '%s'\n",
                             qPrintable(selector));
                return 2;
            }
        }
    }

    const bool hasOutputOption = options.contains(QStringLiteral("-o")) ||
                                 options.contains(QStringLiteral("-output"));
    if (hasOutputOption && topicsToRun > 1) {
        std::fprintf(stderr,
                     "space-view-test: -o/-output requires a single topic target, but %d topics would run\n",
                     topicsToRun);
        return 2;
    }

    if (selectors.isEmpty()) {
        bool ok = true;
        for (const Topic &topic : topics) {
            if (!runTopic(binaryPath(topic.binary), options))
                ok = false;
        }
        return ok ? 0 : 1;
    }

    bool ok = true;
    for (int topicIndex = 0; topicIndex < topics.size(); ++topicIndex) {
        if (grouped.at(topicIndex).isEmpty())
            continue;
        QStringList childArguments = options;
        childArguments += grouped.at(topicIndex);
        if (!runTopic(binaryPath(topics.at(topicIndex).binary), childArguments))
            ok = false;
    }
    return ok ? 0 : 1;
}
