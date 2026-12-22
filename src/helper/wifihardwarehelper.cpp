#include "wifihardwarehelper.h"

#include <KAuth/HelperSupport>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QSettings>
#include <QTextStream>

KAuth::ActionReply WifiHardwareHelper::apply(const QVariantMap &args)
{
    const QString iface = args.value(QStringLiteral("interface")).toString();
    const QString phy = args.value(QStringLiteral("phy")).toString();
    const QString driver = args.value(QStringLiteral("driver")).toString();
    const QStringList holders = args.value(QStringLiteral("holders")).toStringList();
    const QVariantMap paramsByModule = args.value(QStringLiteral("parametersByModule")).toMap();
    const bool powerSave = args.value(QStringLiteral("powerSave")).toBool();
    const int txPowerLevel = args.value(QStringLiteral("txPowerLevel"), 0).toInt();
    const bool wowlanMagicPacket = args.value(QStringLiteral("wowlanMagicPacket"), false).toBool();
    const bool groOffload = args.value(QStringLiteral("groOffload"), true).toBool();
    const int preferredBand = args.value(QStringLiteral("preferredBand"), 0).toInt();
    const int roamingAggressiveness = args.value(QStringLiteral("roamingAggressiveness"), 2).toInt();
    const bool reloadModule = args.value(QStringLiteral("reloadModule")).toBool();

    const QRegularExpression safeName(QStringLiteral("^[a-zA-Z0-9_-]+$"));
    if (!safeName.match(iface).hasMatch() || !safeName.match(driver).hasMatch()) {
        auto reply = KAuth::ActionReply::HelperErrorReply();
        reply.setErrorDescription(QStringLiteral("Invalid interface or driver name."));
        return reply;
    }

    // 1. Runtime nl80211 settings via iw
    QProcess::execute(QStringLiteral("iw"), {
        QStringLiteral("dev"), iface, QStringLiteral("set"), QStringLiteral("power_save"),
        powerSave ? QStringLiteral("on") : QStringLiteral("off")
    });

    if (txPowerLevel == 0) {
        QProcess::execute(QStringLiteral("iw"), {QStringLiteral("dev"), iface, QStringLiteral("set"), QStringLiteral("txpower"), QStringLiteral("auto")});
    } else {
        static const int mBmLevels[] = {2000, 1500, 1200, 900, 500};
        const int idx = qBound(1, txPowerLevel, 4);
        QProcess::execute(QStringLiteral("iw"), {
            QStringLiteral("dev"), iface, QStringLiteral("set"), QStringLiteral("txpower"),
            QStringLiteral("fixed"), QString::number(mBmLevels[idx])
        });
    }

    if (!phy.isEmpty() && safeName.match(phy).hasMatch()) {
        if (wowlanMagicPacket) {
            QProcess::execute(QStringLiteral("iw"), {QStringLiteral("phy"), phy, QStringLiteral("wowlan"), QStringLiteral("enable"), QStringLiteral("magic-packet")});
        } else {
            QProcess::execute(QStringLiteral("iw"), {QStringLiteral("phy"), phy, QStringLiteral("wowlan"), QStringLiteral("disable")});
        }
    }

    // 2. Hardware offloads via ethtool
    QProcess::execute(QStringLiteral("ethtool"), {
        QStringLiteral("-K"), iface, QStringLiteral("gro"), groOffload ? QStringLiteral("on") : QStringLiteral("off")
    });

    // 3. Band preference & roaming aggressiveness via /etc/iwd/main.conf
    QDir().mkpath(QStringLiteral("/etc/iwd"));
    QSettings iwdConf(QStringLiteral("/etc/iwd/main.conf"), QSettings::IniFormat);
    static const int roamThresholds[] = {-85, -80, -75, -70, -65};
    const int roamDbm = roamThresholds[qBound(0, roamingAggressiveness, 4)];
    iwdConf.setValue(QStringLiteral("General/RoamThreshold"), roamDbm);
    iwdConf.setValue(QStringLiteral("General/RoamThreshold5G"), roamDbm - 5);

    switch (preferredBand) {
    case 1: // 2.4 GHz
        iwdConf.setValue(QStringLiteral("Rank/BandModifier2_4Ghz"), 2.0);
        iwdConf.setValue(QStringLiteral("Rank/BandModifier5Ghz"), 0.5);
        iwdConf.setValue(QStringLiteral("Rank/BandModifier6Ghz"), 0.5);
        break;
    case 2: // 5 GHz
        iwdConf.setValue(QStringLiteral("Rank/BandModifier2_4Ghz"), 0.5);
        iwdConf.setValue(QStringLiteral("Rank/BandModifier5Ghz"), 2.0);
        iwdConf.setValue(QStringLiteral("Rank/BandModifier6Ghz"), 0.5);
        break;
    case 3: // 6 GHz
        iwdConf.setValue(QStringLiteral("Rank/BandModifier2_4Ghz"), 0.1);
        iwdConf.setValue(QStringLiteral("Rank/BandModifier5Ghz"), 0.5);
        iwdConf.setValue(QStringLiteral("Rank/BandModifier6Ghz"), 2.0);
        break;
    case 4: // 5/6 GHz
        iwdConf.setValue(QStringLiteral("Rank/BandModifier2_4Ghz"), 0.1);
        iwdConf.setValue(QStringLiteral("Rank/BandModifier5Ghz"), 2.0);
        iwdConf.setValue(QStringLiteral("Rank/BandModifier6Ghz"), 2.0);
        break;
    default: // No preference
        iwdConf.setValue(QStringLiteral("Rank/BandModifier2_4Ghz"), 1.0);
        iwdConf.setValue(QStringLiteral("Rank/BandModifier5Ghz"), 1.0);
        iwdConf.setValue(QStringLiteral("Rank/BandModifier6Ghz"), 1.0);
        break;
    }
    iwdConf.sync();

    if (QProcess::execute(QStringLiteral("systemctl"), {QStringLiteral("is-active"), QStringLiteral("--quiet"), QStringLiteral("iwd")}) == 0) {
        QProcess::execute(QStringLiteral("systemctl"), {QStringLiteral("restart"), QStringLiteral("iwd")});
    }

    // 4. Write /etc/modprobe.d/99-kcm-wifi-hardware.conf for all modified modules (driver + holders)
    if (!paramsByModule.isEmpty()) {
        QStringList lines;
        for (auto modIt = paramsByModule.cbegin(); modIt != paramsByModule.cend(); ++modIt) {
            const QString modName = modIt.key();
            if (!safeName.match(modName).hasMatch()) {
                continue;
            }
            const QVariantMap modParams = modIt.value().toMap();
            QStringList options;
            for (auto it = modParams.cbegin(); it != modParams.cend(); ++it) {
                if (!safeName.match(it.key()).hasMatch()) {
                    continue;
                }
                QString val;
                if (it.value().metaType().id() == QMetaType::Bool) {
                    val = it.value().toBool() ? QStringLiteral("1") : QStringLiteral("0");
                } else {
                    val = it.value().toString();
                }
                options.append(QStringLiteral("%1=%2").arg(it.key(), val));
            }
            if (!options.isEmpty()) {
                lines.append(QStringLiteral("options %1 %2").arg(modName, options.join(QLatin1Char(' '))));
            }
        }

        if (!lines.isEmpty()) {
            QFile conf(QStringLiteral("/etc/modprobe.d/99-kcm-wifi-hardware.conf"));
            if (!conf.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
                auto reply = KAuth::ActionReply::HelperErrorReply();
                reply.setErrorDescription(QStringLiteral("Could not write modprobe config."));
                return reply;
            }
            QTextStream out(&conf);
            out << "# Generated by kcm-wifi-hardware\n";
            for (const QString &line : lines) {
                out << line << "\n";
            }
        }

        if (reloadModule) {
            QStringList unloadArgs{QStringLiteral("-r")};
            for (const QString &h : holders) {
                if (safeName.match(h).hasMatch()) {
                    unloadArgs.append(h);
                }
            }
            unloadArgs.append(driver);
            QProcess::execute(QStringLiteral("modprobe"), unloadArgs);
            QProcess::execute(QStringLiteral("modprobe"), {driver});
        }
    }

    return KAuth::ActionReply::SuccessReply();
}

KAuth::ActionReply WifiHardwareHelper::setlink(const QVariantMap &args)
{
    const auto fail = [](const QString &message) {
        auto reply = KAuth::ActionReply::HelperErrorReply();
        reply.setErrorDescription(message);
        return reply;
    };

    const QString iface = args.value(QStringLiteral("interface")).toString();
    const QVariant up = args.value(QStringLiteral("up"));

    // Only wireless interfaces may be changed through this action.
    static const QRegularExpression safeName(QStringLiteral("^[a-zA-Z0-9_-]+$"));
    if (!safeName.match(iface).hasMatch()
        || !QFileInfo::exists(QStringLiteral("/sys/class/net/%1/wireless").arg(iface))) {
        return fail(QStringLiteral("Not a wireless interface."));
    }
    if (up.metaType().id() != QMetaType::Bool) {
        return fail(QStringLiteral("Missing link state."));
    }

    QProcess ip;
    ip.start(QStringLiteral("ip"), {
        QStringLiteral("link"), QStringLiteral("set"), QStringLiteral("dev"), iface,
        up.toBool() ? QStringLiteral("up") : QStringLiteral("down")
    });
    if (!ip.waitForFinished(10000)) {
        return fail(QStringLiteral("Could not run ip: %1").arg(ip.errorString()));
    }
    if (ip.exitStatus() != QProcess::NormalExit || ip.exitCode() != 0) {
        // e.g. "RTNETLINK answers: Operation not possible due to RF-kill"
        return fail(QString::fromLocal8Bit(ip.readAllStandardError()).trimmed());
    }

    return KAuth::ActionReply::SuccessReply();
}

KAUTH_HELPER_MAIN("org.kde.kcm.wifihardware.helper", WifiHardwareHelper)
