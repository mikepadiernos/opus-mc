/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QHash>
#include <QHostAddress>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUrl>

/**
 * A minimal HTTP/1.0 server on 127.0.0.1 for tests: serves scripted responses
 * by path and records each request's headers. One request per connection.
 */
class TestFeedServer : public QTcpServer
{
public:
    struct Response {
        int status = 200;
        QByteArray body;
        QList<std::pair<QByteArray, QByteArray>> headers;
    };

    TestFeedServer()
    {
        listen(QHostAddress::LocalHost);
        connect(this, &QTcpServer::newConnection, this, &TestFeedServer::serveNext);
    }

    [[nodiscard]] QUrl url(const QString &path) const
    {
        return QUrl(QStringLiteral("http://127.0.0.1:%1%2").arg(serverPort()).arg(path));
    }

    /** Responses by path; unknown paths get 404. */
    QHash<QString, Response> responses;
    /** Headers of each request received, in order, with the path under "path". */
    QList<QHash<QByteArray, QByteArray>> requests;

private:
    void serveNext()
    {
        while (QTcpSocket *socket = nextPendingConnection()) {
            connect(socket, &QTcpSocket::readyRead, socket, [this, socket]() {
                if (!socket->canReadLine() || !socket->peek(65536).contains("\r\n\r\n")) {
                    return;
                }
                QHash<QByteArray, QByteArray> headers;
                const QList<QByteArray> requestLine = socket->readLine().trimmed().split(' ');
                headers.insert("path", requestLine.value(1));
                while (socket->canReadLine()) {
                    const QByteArray line = socket->readLine().trimmed();
                    if (line.isEmpty()) {
                        break;
                    }
                    const qsizetype colon = line.indexOf(':');
                    headers.insert(line.left(colon).toLower(), line.mid(colon + 1).trimmed());
                }
                requests.append(headers);
                const Response response = responses.value(QString::fromLatin1(headers.value("path")), Response{404, "not found", {}});
                QByteArray reply = "HTTP/1.0 " + QByteArray::number(response.status) + " Test\r\n";
                for (const auto &[name, value] : response.headers) {
                    reply += name + ": " + value + "\r\n";
                }
                reply += "Content-Length: " + QByteArray::number(response.body.size()) + "\r\nConnection: close\r\n\r\n" + response.body;
                socket->write(reply);
                socket->disconnectFromHost();
                connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
            });
        }
    }
};
