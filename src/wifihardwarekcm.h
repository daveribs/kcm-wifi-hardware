#pragma once

#include <KQuickConfigModule>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

class WifiHardwareKcm : public KQuickConfigModule
{
    Q_OBJECT
    Q_PROPERTY(QStringList interfaces READ interfaces NOTIFY interfacesChanged)
    Q_PROPERTY(QString currentInterface READ currentInterface WRITE setCurrentInterface NOTIFY currentInterfaceChanged)
    Q_PROPERTY(QVariantMap adapterInfo READ adapterInfo NOTIFY adapterInfoChanged)
    Q_PROPERTY(QVariantList moduleParameters READ moduleParameters NOTIFY moduleParametersChanged)
    Q_PROPERTY(bool linkUp READ linkUp NOTIFY linkStateChanged)
    Q_PROPERTY(bool linkBusy READ linkBusy NOTIFY linkStateChanged)
    Q_PROPERTY(bool powerSave READ powerSave WRITE setPowerSave NOTIFY runtimeStateChanged)
    Q_PROPERTY(int txPowerLevel READ txPowerLevel WRITE setTxPowerLevel NOTIFY runtimeStateChanged)
    Q_PROPERTY(bool wowlanMagicPacket READ wowlanMagicPacket WRITE setWowlanMagicPacket NOTIFY runtimeStateChanged)
    Q_PROPERTY(bool groOffload READ groOffload WRITE setGroOffload NOTIFY runtimeStateChanged)
    Q_PROPERTY(int preferredBand READ preferredBand WRITE setPreferredBand NOTIFY runtimeStateChanged)
    Q_PROPERTY(int roamingAggressiveness READ roamingAggressiveness WRITE setRoamingAggressiveness NOTIFY runtimeStateChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)

public:
    explicit WifiHardwareKcm(QObject *parent, const KPluginMetaData &data);

    QStringList interfaces() const;
    QString currentInterface() const;
    void setCurrentInterface(const QString &iface);

    QVariantMap adapterInfo() const;
    QVariantList moduleParameters() const;

    bool linkUp() const;
    bool linkBusy() const;

    bool powerSave() const;
    void setPowerSave(bool enabled);

    int txPowerLevel() const;
    void setTxPowerLevel(int level);

    bool wowlanMagicPacket() const;
    void setWowlanMagicPacket(bool enabled);

    bool groOffload() const;
    void setGroOffload(bool enabled);

    int preferredBand() const;
    void setPreferredBand(int band);

    int roamingAggressiveness() const;
    void setRoamingAggressiveness(int level);

    QString statusMessage() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void refreshLinkState();
    // Takes effect immediately, independently of saveAndApply().
    Q_INVOKABLE void setLinkUp(bool up);
    Q_INVOKABLE void setParameterValue(const QString &module, const QString &name, const QVariant &value);
    Q_INVOKABLE void saveAndApply(bool reloadModule);

Q_SIGNALS:
    void interfacesChanged();
    void currentInterfaceChanged();
    void adapterInfoChanged();
    void moduleParametersChanged();
    void linkStateChanged();
    void runtimeStateChanged();
    void statusMessageChanged();

private:
    void loadInterfaces();
    void loadAdapterInfo();
    void loadModuleParameters();
    void loadParametersForModule(const QString &moduleName);
    void loadRuntimeState();
    QString runCommand(const QString &program, const QStringList &args) const;

    QStringList m_interfaces;
    QString m_currentInterface;
    QVariantMap m_adapterInfo;
    QVariantList m_moduleParameters;
    QVariantMap m_pendingParamsByModule;
    bool m_linkUp = false;
    bool m_linkBusy = false;
    bool m_powerSave = false;
    int m_txPowerLevel = 0; // 0=Auto/Highest, 1=75%, 2=50%, 3=25%, 4=Lowest
    bool m_wowlanMagicPacket = false;
    bool m_groOffload = true;
    int m_preferredBand = 0; // 0=Auto, 1=2.4G, 2=5G, 3=6G, 4=5/6G
    int m_roamingAggressiveness = 2; // 0=Lowest .. 4=Highest (default 2=Medium)
    QString m_statusMessage;
};
