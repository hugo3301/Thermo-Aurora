#pragma once
#include <QtCore>
#include <QtNetwork/QTcpSocket>
#include <QtSql>
#ifdef AURORA
#include <QtDBus>
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#include <cstring>

class SppProfile : public QObject, protected QDBusContext {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.bluez.Profile1")
public:
    const QString device = "/org/bluez/hci0/dev_98_DA_50_03_E6_74";
    QString owner;
    bool authorized() {
        if (!owner.isEmpty() && message().service()==owner) return true;
        sendErrorReply(QDBusError::AccessDenied,"Expected BlueZ");
        return false;
    }
signals:
    void opened(int fd);
    void lost();
public slots:
    void Release() { if (authorized()) emit lost(); }
    void RequestDisconnection(const QDBusObjectPath &path) {
        if (authorized() && path.path()==device) emit lost();
    }
    void NewConnection(const QDBusObjectPath &path, const QDBusUnixFileDescriptor &fd,
                       const QVariantMap &) {
        if (!authorized()) return;
        if (path.path()!=device || !fd.isValid()) {
            sendErrorReply("org.bluez.Error.Rejected","Expected HC-05");
            return;
        }
        const int copy = ::dup(fd.fileDescriptor());
        if (copy<0) {
            sendErrorReply("org.bluez.Error.Rejected","Cannot copy file descriptor");
            return;
        }
        emit opened(copy);
    }
};
#endif

class Monitor : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString reading MEMBER reading NOTIFY changed)
    Q_PROPERTY(QString state MEMBER state NOTIFY changed)
    Q_PROPERTY(QString host MEMBER host NOTIFY changed)
    Q_PROPERTY(QString warning MEMBER warning NOTIFY changed)
    Q_PROPERTY(QString folder MEMBER folder CONSTANT)
    Q_PROPERTY(QVariantList rows MEMBER rows NOTIFY changed)
    Q_PROPERTY(int total MEMBER total NOTIFY changed)
    Q_PROPERTY(bool live MEMBER live NOTIFY changed)
    Q_PROPERTY(int page MEMBER page NOTIFY changed)
    Q_PROPERTY(bool bluetooth MEMBER bluetooth NOTIFY changed)
    Q_PROPERTY(bool supportsBluetooth READ supportsBluetooth CONSTANT)
    Q_PROPERTY(QString radioDetail MEMBER radioDetail NOTIFY changed)
    QString radioDetail;
    bool bluetooth = false;
#ifdef AURORA
    QDBusConnection bus = QDBusConnection::systemBus();
    const QString profilePath = "/ru/tpu/Fakel/spp";
    const QString uuid = "00001101-0000-1000-8000-00805f9b34fb";
    SppProfile profile;
    bool exported = false;
    int generation = 0;
    int radio = -1;
    QSocketNotifier *notifier = nullptr;
#endif
    void closeRadio() {
#ifdef AURORA
        if (notifier) {
            notifier->setEnabled(false);
            notifier->deleteLater();
            notifier = nullptr;
        }
        ++generation;
        if (radio >= 0) ::close(radio);
        if (exported) {
            auto msg = QDBusMessage::createMethodCall("org.bluez","/org/bluez",
                "org.bluez.ProfileManager1","UnregisterProfile");
            msg << QVariant::fromValue(QDBusObjectPath(profilePath));
            bus.send(msg);
            bus.unregisterObject(profilePath);
            exported = false;
        }
        radio = -1;
#endif
    }
#ifdef AURORA
    void radioError(int code, const char *step = "connect") {
        const QString reason = code ? QString::fromLocal8Bit(strerror(code)) : QStringLiteral("Канал закрыт");
        radioDetail = QString("%1 · %2 · %3").arg(QString::fromLatin1(step)).arg(code).arg(reason);
        closeRadio();
        qWarning() << "HC-05 RFCOMM" << code;
        offline(code == EACCES || code == EPERM ? "Нет доступа" : "Нет связи");
        watchdog.start(5000);
    }
    void radioReady() {
        if (notifier) {
            notifier->setEnabled(false);
            notifier->deleteLater();
        }
        notifier = new QSocketNotifier(radio,QSocketNotifier::Read,this);
        connect(notifier,&QSocketNotifier::activated,this,[this] {
            char bytes[512];
            const auto n = ::recv(radio,bytes,sizeof bytes,MSG_DONTWAIT);
            if (n > 0) consume(QByteArray(bytes,int(n)));
            else if (!n || (errno != EAGAIN && errno != EINTR)) radioError(n ? errno : 0,"recv");
        });
        radioDetail = "SPP открыт";
        offline("Ждём данные");
        watchdog.start(6000);
    }
#endif
#ifdef AURORA
    void serviceError(QString reason) {
        closeRadio();
        radioDetail = reason;
        offline("Нет связи");
        watchdog.start(8000);
    }
    void request(const QDBusMessage &msg, bool registration) {
        const int attempt = generation;
        auto pending = new QDBusPendingCallWatcher(bus.asyncCall(msg,18000),this);
        connect(pending,&QDBusPendingCallWatcher::finished,this,[this,attempt,registration](QDBusPendingCallWatcher *reply) {
            reply->deleteLater();
            if (generation!=attempt || radio>=0) return;
            if (reply->isError()) {
                auto error = reply->error();
                return serviceError((registration ? QString("RegisterProfile") : QString("ConnectProfile"))
                    + " · " + error.name().section('.',-1) + " · " + error.message().left(85));
            }
            if (!registration) return;
            profile.owner = reply->reply().service();
            auto call = QDBusMessage::createMethodCall("org.bluez",profile.device,
                "org.bluez.Device1","ConnectProfile");
            call << uuid;
            watchdog.start(22000);
            request(call,false);
        });
    }
#endif
    void startRadio() {
#ifdef AURORA
        offline("Поиск HC-05");
        if (!bus.isConnected()) return serviceError("D-Bus · нет системной шины");
        profile.owner.clear();
        exported = bus.registerObject(profilePath,&profile,QDBusConnection::ExportAllSlots);
        if (!exported) return serviceError("D-Bus · "+bus.lastError().message());
        auto msg = QDBusMessage::createMethodCall("org.bluez","/org/bluez",
            "org.bluez.ProfileManager1","RegisterProfile");
        QVariantMap options{{"Name","Fakel HC-05"},{"Role","client"},
                            {"Channel",QVariant::fromValue(quint16(1))},
                            {"RequireAuthentication",true},{"AutoConnect",false}};
        msg << QVariant::fromValue(QDBusObjectPath(profilePath)) << uuid << options;
        watchdog.start(22000);
        request(msg,true);
#endif
    }
    QTcpSocket socket;
    QTimer watchdog;
    QByteArray buffer;
    QSqlDatabase db;
    QFile csv;
    QVariantList rows;
    QString reading, state, host, warning, folder;
    int total = 0, page = 0;
    bool live = false, dropping = false;
    qint64 anchor = 0;
    void offline(QString reason) {
        reading.clear();
        state = reason;
        live = false;
        emit changed();
    }
    void consume(const QByteArray &bytes) {
        for (char c : bytes) {
            if (c=='\n') {
                if (buffer.endsWith('\r')) buffer.chop(1);
                if (!dropping) accept(buffer);
                dropping = false;
                buffer.clear();
            } else if (buffer.size() < 96) buffer.append(c);
            else dropping = true;
        }
    }
    void reconnect() {
        watchdog.stop();
        closeRadio();
        socket.abort();
        buffer.clear();
        dropping = false;
        if (bluetooth) { startRadio(); return; }
        offline("Ожидание данных");
        socket.connectToHost(host, 18735);
        watchdog.start(4800);
    }
    void refresh() {
        QSqlQuery q(db);
        q.prepare("SELECT received_at_utc, temperature_c, status FROM measurements "
                  "WHERE id<=? ORDER BY id DESC LIMIT 60 OFFSET ?");
        q.addBindValue(page ? anchor : qint64(9223372036854775807LL));
        q.addBindValue(page * 60);
        if (!q.exec()) { warning = q.lastError().text(); return; }
        rows.clear();
        while (q.next()) {
            auto t = QDateTime::fromString(q.value(0).toString(),Qt::ISODate).toLocalTime();
            rows.append(QVariantMap{{"time",t.toString("dd.MM.yy  HH:mm:ss")},
                {"value",q.value(1).isNull() ? QString() : QString::number(q.value(1).toDouble(),'f',2)},
                {"status",q.value(2)}});
        }
    }
    void accept(const QByteArray &line) {
        static const QRegularExpression pattern(
            "^T1,DS18B20,(?:(-?[0-9]{1,3}\\.[0-9]{2}),OK|,(NO_SENSOR|BAD_DATA|RANGE|TIMEOUT))$");
        const auto m = pattern.match(QString::fromLatin1(line));
        if (!m.hasMatch()) { offline("Ошибка формата"); return; }
        if (bluetooth) radioDetail = "SPP · данные получены";
        watchdog.start();
        reading = m.captured(1);
        live = !reading.isEmpty();
        double v = reading.toDouble();
        if (live && (v < -55 || v > 125)) { offline("Вне диапазона"); return; }
        const QString status = live ? "OK" : m.captured(2);
        state = live ? "В сети" : status == "NO_SENSOR" ? "Нет датчика" :
                status == "TIMEOUT" ? "Нет ответа" :
                status == "RANGE" ? "Вне диапазона" : "Ошибка CRC";
        const QString utc = QDateTime::currentDateTimeUtc().toString("yyyy-MM-ddTHH:mm:ss.zzzZ");
        QSqlQuery q(db);
        q.prepare("INSERT INTO measurements(received_at_utc,sensor,temperature_c,status) VALUES(?,?,?,?)");
        q.addBindValue(utc);
        q.addBindValue("DS18B20");
        q.addBindValue(live ? QVariant(v) : QVariant(QVariant::Double));
        q.addBindValue(status);
        if (!q.exec()) warning = "SQLite: " + q.lastError().text();
        else {
            ++total;
            if (!page) refresh();
        }
        QByteArray record = (utc + ",DS18B20," + reading + "," + status + "\n").toUtf8();
        if (!csv.isOpen() || csv.write(record) != record.size() || !csv.flush())
            warning = "Ошибка записи CSV";
        emit changed();
    }
public:
    bool supportsBluetooth() const {
#ifdef AURORA
        return true;
#else
        return false;
#endif
    }
    Q_INVOKABLE void openBluetooth() {
        if (!supportsBluetooth()) return;
        bluetooth = true;
        QSettings().setValue("bluetooth",true);
        reconnect();
    }
    ~Monitor() override { closeRadio(); socket.disconnect(this); socket.abort(); }
    Monitor() {
#ifdef AURORA
        connect(&profile,&SppProfile::opened,this,[this](int fd) {
            if (!bluetooth || !exported || radio>=0) { ::close(fd); return; }
            radio = fd;
            radioReady();
        });
        connect(&profile,&SppProfile::lost,this,[this] {
            if (exported) serviceError("BlueZ · соединение закрыто");
        });
#endif
#ifdef AURORA
        const QString initial = "10.0.2.2";
#else
        const QString initial = "127.0.0.1";
#endif
#if defined(AURORA) && defined(__aarch64__)
        bluetooth = QSettings().value("bluetooth",true).toBool();
#elif defined(AURORA)
        bluetooth = QSettings().value("bluetooth",false).toBool();
#endif
        host = QSettings().value("host",initial).toString();
        folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        const auto testDir = QString::fromLocal8Bit(qgetenv("THERMO_DATA"));
        if (!testDir.isEmpty()) folder = testDir;
        QDir().mkpath(folder);
        db = QSqlDatabase::addDatabase("QSQLITE");
        db.setDatabaseName(folder + "/thermo.sqlite");
        if (db.open()) {
            QSqlQuery q(db);
            if (!q.exec("CREATE TABLE IF NOT EXISTS measurements(id INTEGER PRIMARY KEY, "
                        "received_at_utc TEXT NOT NULL, sensor TEXT, temperature_c REAL, status TEXT)"))
                warning = q.lastError().text();
            q.exec("CREATE INDEX IF NOT EXISTS by_time ON measurements(sensor,received_at_utc)");
            if (q.exec("SELECT count(*) FROM measurements") && q.next()) total=q.value(0).toInt();
            refresh();
        } else warning = db.lastError().text();
        csv.setFileName(folder + "/measurements.csv");
        if (!csv.open(QIODevice::Append)) warning = csv.errorString();
        else if (!csv.size()) csv.write("received_at_utc,sensor,temperature_c,status\n");
        connect(&socket,&QTcpSocket::readyRead,this,[this] { consume(socket.readAll()); });
        connect(&socket,&QTcpSocket::disconnected,this,[this] { offline("Связь потеряна"); });
        connect(&watchdog,&QTimer::timeout,this,[this] {
#ifdef AURORA
            if (bluetooth && radio >= 0) return radioError(ETIMEDOUT,"read");
            if (bluetooth && exported) return serviceError("BlueZ · нет ответа SPP");
#endif
            reconnect();
        });
        reconnect();
    }
    Q_INVOKABLE void selectPage(int n) {
        if (n < 0 || (n && n*60 >= total)) return;
        if (!page && n) {
            QSqlQuery q("SELECT max(id) FROM measurements",db);
            if(q.next()) anchor=q.value(0).toLongLong();
        }
        if (n && n*60 >= anchor) return;
        page = n;
        refresh();
        emit changed();
    }
    Q_INVOKABLE void openHost(QString address) {
        bluetooth = false;
        QSettings().setValue("bluetooth",false);
        host = address.trimmed();
        QSettings().setValue("host",host);
        reconnect();
    }
signals:
    void changed();
};


