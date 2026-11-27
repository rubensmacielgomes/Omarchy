#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>

// Opens a file through xdg-desktop-portal, never QFileDialog, so the dialog
// belongs to the desktop. Based on Omacut's portalfilepicker (MIT, David
// Heinemeier Hansson), reduced to picking one PDF.
class FilePicker : public QObject {
    Q_OBJECT

public:
    explicit FilePicker(QObject *parent = nullptr);

    void pickPdf();

signals:
    void picked(const QString &path);
    void failed(const QString &message);

private slots:
    void handleResponse(uint response, const QVariantMap &results);

private:
    QString m_token;
    bool m_waiting = false;
};
