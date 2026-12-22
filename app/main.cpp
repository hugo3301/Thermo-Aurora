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
    app->setApplicationName("Fakel");
    QScopedPointer<QQuickView> view(Aurora::Application::createView());
#else
    QScopedPointer<QGuiApplication> app(new QGuiApplication(argc, argv));
    QScopedPointer<QQuickView> view(new QQuickView);
    view->resize(420, 760);
    app->setApplicationName("ru.tpu.Fakel");
#endif
    Monitor monitor;
    view->setTitle("Факел • DS18B20");
    view->setResizeMode(QQuickView::SizeRootObjectToView);
    view->rootContext()->setContextProperty("meter", &monitor);
    view->setSource(QUrl("qrc:/Main.qml"));
    if (view->status() == QQuickView::Error) return 1;
#ifdef AURORA
    view->showFullScreen();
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


