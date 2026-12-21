#include <QGuiApplication>
#include <QQuickView>
#include <QQuickItem>
#include <QQmlContext>
#include "monitor.h"
#ifdef AURORA
#include <auroraapp.h>
#endif

int main(int argc, char **argv) {
#ifdef AURORA
    QScopedPointer<QGuiApplication> app(Aurora::Application::application(argc, argv));
    app->setOrganizationName("ru.tpu");
    app->setApplicationName("Thermo");
    QScopedPointer<QQuickView> view(Aurora::Application::createView());
#else
    QScopedPointer<QGuiApplication> app(new QGuiApplication(argc, argv));
    QScopedPointer<QQuickView> view(new QQuickView);
    view->resize(420, 760);
    app->setApplicationName("ru.tpu.Thermo");
#endif
    Monitor monitor;
    view->setTitle("Термометр • DS18B20");
    view->setResizeMode(QQuickView::SizeRootObjectToView);
    view->rootContext()->setContextProperty("meter", &monitor);
    view->setSource(QUrl("qrc:/Main.qml"));
    if (view->status() == QQuickView::Error) return 1;
#ifdef AURORA
    view->showFullScreen();
    if (QFile::remove(monitor.property("folder").toString() + "/capture.request")) {
        const QString path = monitor.property("folder").toString() + "/";
        QTimer::singleShot(6000, [&, path] {
            view->grabWindow().save(path + "live.png");
            view->rootObject()->setProperty("history", true);
        });
        QTimer::singleShot(7300, [&, path] {
            view->grabWindow().save(path + "history.png");
            view->rootObject()->setProperty("history", false);
            view->rootObject()->setProperty("settings", true);
        });
        QTimer::singleShot(8600, [&, path] {
            view->grabWindow().save(path + "connection.png");
            view->rootObject()->setProperty("settings", false);
        });
    }
#else
    view->show();
    if (qEnvironmentVariableIsSet("THERMO_CAPTURE")) {
        QTimer::singleShot(5000, [&] {
            view->grabWindow().save("live.png");
            view->rootObject()->setProperty("history", true);
        });
        QTimer::singleShot(5600, [&] {
            view->grabWindow().save("history.png");
            app->quit();
        });
    }
#endif
    int result = app->exec();
    view.reset();
    return result;
}




