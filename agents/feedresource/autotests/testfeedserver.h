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
 *
 * Responses are looked up by "METHOD path" first, then by path alone. Each
 * recorded request also holds its "method" and, when it has one, its "body".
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
    /** Headers of each request received, in order, with the path under "path", the method under "method", and the body under "body". */
    QList<QHash<QByteArray, QByteArray>> requests;

private:
    void serveNext()
    {
        while (QTcpSocket *socket = nextPendingConnection()) {
            connect(socket, &QTcpSocket::readyRead, socket, [this, socket]() {
                const QByteArray pending = socket->peek(1 << 20);
                const qsizetype headerEnd = pending.indexOf("\r\n\r\n");
                if (headerEnd < 0) {
                    return;
                }
                // Wait for the whole body announced by Content-Length.
                qsizetype bodyLength = 0;
                for (const QByteArray &line : pending.left(headerEnd).split('\n')) {
                    if (line.trimmed().toLower().startsWith("content-length:")) {
                        bodyLength = line.mid(line.indexOf(':') + 1).trimmed().toLongLong();
                    }
                }
                if (pending.size() < headerEnd + 4 + bodyLength) {
                    return;
                }
                QHash<QByteArray, QByteArray> headers;
                const QList<QByteArray> requestLine = socket->readLine().trimmed().split(' ');
                headers.insert("method", requestLine.value(0));
                headers.insert("path", requestLine.value(1));
                while (socket->canReadLine()) {
                    const QByteArray line = socket->readLine().trimmed();
                    if (line.isEmpty()) {
                        break;
                    }
                    const qsizetype colon = line.indexOf(':');
                    headers.insert(line.left(colon).toLower(), line.mid(colon + 1).trimmed());
                }
                if (bodyLength > 0) {
                    headers.insert("body", socket->read(bodyLength));
                }
                requests.append(headers);
                const QString path = QString::fromLatin1(headers.value("path"));
                const QString keyed = QString::fromLatin1(headers.value("method")) + QLatin1Char(' ') + path;
                const Response response = responses.value(keyed, responses.value(path, Response{404, "not found", {}}));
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
