#pragma once

#include <KAuth/ActionReply>
#include <QObject>

class WifiHardwareHelper : public QObject
{
    Q_OBJECT

public Q_SLOTS:
    KAuth::ActionReply apply(const QVariantMap &args);
    KAuth::ActionReply setlink(const QVariantMap &args);
};
