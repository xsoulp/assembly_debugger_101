#include "MainWindow.h"
#include "RegisterModel.h"
#include "Theme.h"
#include <QAction>
#include <QApplication>
#include <QContextMenuEvent>
#include <QElapsedTimer>
#include <QFile>
#include <QLineEdit>
#include <QMessageBox>
#include <QStatusBar>
#include <QTableView>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QToolBar>
#include <functional>

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    applyTheme(app);
    auto require = [](bool ok, const QString &message) {
        if (!ok) {
            qCritical().noquote() << message;
            std::exit(1);
        }
    };
    auto wait = [&](std::function<bool()> condition) {
        QElapsedTimer timer;
        timer.start();
        while (!condition() && timer.elapsed() < 7000)
            QTest::qWait(10);
        require(condition(), "Timed out waiting for debugger/UI state");
    };
    // An external library object in a folder whose name needs quoting.
    QTemporaryDir dir;
    const auto librarySource = dir.filePath("bib.asm");
    const auto library = dir.filePath("my lib/bib.o");
    QDir(dir.path()).mkdir("my lib");
    QFile source(librarySource);
    require(source.open(QIODevice::WriteOnly) &&
                source.write("global bib_value\nsection .text\nbib_value:\n    mov eax, 42\n    "
                             "ret\n") > 0,
            "Could not write library fixture");
    source.close();
    // Debug lines of its own (like a course library) must not take over the editor.
    require(QProcess::execute(
                "nasm", {"-f", "elf64", "-g", "-F", "dwarf", librarySource, "-o", library}) == 0,
            "Could not assemble library fixture");

    MainWindow window;
    window.show();
    QTimer watchdog;
    QObject::connect(&watchdog, &QTimer::timeout, [&] {
        for (auto widget : app.topLevelWidgets())
            if (auto box = qobject_cast<QMessageBox *>(widget))
                require(false, box->text());
    });
    watchdog.start(100);
    auto action = [&](const QString &name) -> QAction * {
        for (auto a : window.findChildren<QAction *>())
            if (a->text() == name)
                return a;
        require(false, "Missing action " + name);
        return nullptr;
    };
    auto bar = window.findChild<QToolBar *>("linkOptionsBar");
    auto field = window.findChild<QLineEdit *>("linkOptionsEdit");
    auto button = window.findChild<QWidget *>("buildButton");
    require(bar && field && button && bar->isHidden(), "Link field should initially be hidden");
    window.activateWindow();
    wait([&] {
        return window.isActiveWindow();
    });
    QTest::keyClick(&window, Qt::Key_F8);
    require(!bar->isHidden() && field->hasFocus(), "F8 did not open/focus link inputs");
    QTest::keyClick(field, Qt::Key_Return);
    require(bar->isHidden(), "Enter did not hide the link field");
    const auto global = button->mapToGlobal(button->rect().center());
    QContextMenuEvent context(QContextMenuEvent::Mouse, button->rect().center(), global);
    QApplication::sendEvent(button, &context);
    require(!bar->isHidden(), "Right-click on Build did not reveal link inputs");

    field->setText("'unclosed");
    action("Build")->trigger();
    require(action("Build")->isEnabled() && !action("Start")->isEnabled(),
            "Invalid link inputs started a build");

    field->setText("\"" + library + "\"");
    action("Build")->trigger();
    wait([&] {
        return action("Start")->isEnabled();
    });
    field->setText(field->text() + " ");
    require(!action("Start")->isEnabled(), "Changing link inputs must require a rebuild");
    action("Build")->trigger();
    wait([&] {
        return action("Start")->isEnabled();
    });

    RegisterModel *registers = nullptr;
    for (auto view : window.findChildren<QTableView *>())
        if (auto model = dynamic_cast<RegisterModel *>(view->model()))
            registers = model;
    require(registers, "Missing register model");
    action("Start")->trigger();
    wait([&] {
        return action("Step")->isEnabled();
    });
    require(field->isReadOnly(), "Link inputs must be locked during a run");
    const auto callAddress = registers->values.value("rip");
    action("Step")->trigger();
    wait([&] {
        return action("Step")->isEnabled();
    });
    require(registers->values.value("rax") == 42,
            "Program was not linked with the external object");
    require(registers->values.value("rip") == callAddress + 5,
            "One Step did not run the external call to its return address");
    require(window.statusBar()->currentMessage().contains("Stepped over bib_value"),
            "Status bar did not report the stepped-over call");
    action("Step")->trigger();
    wait([&] {
        return action("Step")->isEnabled();
    });
    for (int step = 0; step < 4; ++step) {
        action("Step")->trigger();
        wait([&] {
            return action("Step")->isEnabled();
        });
    }
    require(registers->values.value("rbx") == 42, "Stepping after the call failed");
    require(registers->values.value("rip") == callAddress + 0x18 &&
                qint64(registers->values.value("rax")) >= 3,
            "Program did not run in the source folder: relative open failed");
    action("Stop")->trigger();
    wait([&] {
        return action("Build")->isEnabled();
    });
    qInfo() << "PASS: F8, right-click Build, quoted external object, rebuild on change";
}
