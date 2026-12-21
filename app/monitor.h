#pragma once
#include <QtCore>
#include <QtNetwork/QTcpSocket>
#include <QtSql>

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
    void reconnect() {
        watchdog.stop();
        socket.abort();
        buffer.clear();
        dropping = false;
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
    ~Monitor() override { socket.disconnect(this); socket.abort(); }
    Monitor() {
#ifdef AURORA
        const QString initial = "10.0.2.2";
#else
        const QString initial = "127.0.0.1";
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
        connect(&socket,&QTcpSocket::readyRead,this,[this] {
            for (char c : socket.readAll()) {
                if (c=='\n') {
                    if (buffer.endsWith('\r')) buffer.chop(1);
                    if (!dropping) accept(buffer);
                    dropping = false;
                    buffer.clear();
                } else if (buffer.size() < 96) buffer.append(c);
                else dropping = true;
            }
        });
        connect(&socket,&QTcpSocket::disconnected,this,[this] { offline("Связь потеряна"); });
        connect(&watchdog,&QTimer::timeout,this,&Monitor::reconnect);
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
        host = address.trimmed();
        QSettings().setValue("host",host);
        reconnect();
    }
signals:
    void changed();
};


