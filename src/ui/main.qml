import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM

KCM.SimpleKCM {
    id: root

    implicitWidth: Kirigami.Units.gridUnit * 40
    implicitHeight: Kirigami.Units.gridUnit * 34

    // Other tools (NetworkManager, ip) can change the link state behind our back.
    Timer {
        interval: 2000
        repeat: true
        running: root.visible
        onTriggered: kcm.refreshLinkState()
    }

    ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: kcm.statusMessage.length > 0
            text: kcm.statusMessage
            type: kcm.statusMessage.startsWith("Failed") ? Kirigami.MessageType.Error : Kirigami.MessageType.Positive
        }

        Kirigami.FormLayout {
            Layout.fillWidth: true

            QQC2.ComboBox {
                Kirigami.FormData.label: i18n("Wireless Adapter:")
                model: kcm.interfaces
                currentIndex: kcm.interfaces.indexOf(kcm.currentInterface)
                onActivated: (idx) => { kcm.currentInterface = kcm.interfaces[idx] }
            }

            QQC2.Switch {
                Kirigami.FormData.label: i18n("Administrative State:")
                text: kcm.linkUp ? i18n("Up") : i18n("Down")
                enabled: kcm.currentInterface.length > 0 && !kcm.linkBusy
                checked: kcm.linkUp
                onToggled: {
                    kcm.setLinkUp(checked)
                    // Always show the real state, including when authentication is cancelled.
                    checked = Qt.binding(() => kcm.linkUp)
                }
            }

            QQC2.Label {
                Kirigami.FormData.label: i18n("Driver:")
                text: kcm.adapterInfo.driver || i18n("Unknown")
            }

            QQC2.Label {
                Kirigami.FormData.label: i18n("Firmware:")
                text: kcm.adapterInfo.firmware || i18n("N/A")
            }

            QQC2.Label {
                Kirigami.FormData.label: i18n("Bus:")
                text: kcm.adapterInfo.busInfo || i18n("N/A")
            }

            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: i18n("Runtime & Offloads")
            }

            QQC2.Switch {
                Kirigami.FormData.label: i18n("Wi-Fi Power Save:")
                checked: kcm.powerSave
                onToggled: kcm.powerSave = checked
            }

            QQC2.ComboBox {
                Kirigami.FormData.label: i18n("Transmit Power:")
                model: [
                    i18n("Highest (Auto)"),
                    i18n("Medium-High (15 dBm)"),
                    i18n("Medium (12 dBm)"),
                    i18n("Medium-Low (9 dBm)"),
                    i18n("Lowest (5 dBm)")
                ]
                currentIndex: kcm.txPowerLevel
                onActivated: (idx) => { kcm.txPowerLevel = idx }
            }

            QQC2.Switch {
                Kirigami.FormData.label: i18n("Wake on Magic Packet:")
                checked: kcm.wowlanMagicPacket
                onToggled: kcm.wowlanMagicPacket = checked
            }

            QQC2.Switch {
                Kirigami.FormData.label: i18n("Receive Offload (GRO):")
                checked: kcm.groOffload
                onToggled: kcm.groOffload = checked
            }

            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: i18n("Band & Roaming Policy")
            }

            QQC2.ComboBox {
                Kirigami.FormData.label: i18n("Preferred Band:")
                model: [
                    i18n("No Preference"),
                    i18n("Prefer 2.4 GHz"),
                    i18n("Prefer 5 GHz"),
                    i18n("Prefer 6 GHz"),
                    i18n("Prefer 5 / 6 GHz")
                ]
                currentIndex: kcm.preferredBand
                onActivated: (idx) => { kcm.preferredBand = idx }
            }

            QQC2.ComboBox {
                Kirigami.FormData.label: i18n("Roaming Aggressiveness:")
                model: [
                    i18n("Lowest (-85 dBm)"),
                    i18n("Medium-Low (-80 dBm)"),
                    i18n("Medium (-75 dBm)"),
                    i18n("Medium-High (-70 dBm)"),
                    i18n("Highest (-65 dBm)")
                ]
                currentIndex: kcm.roamingAggressiveness
                onActivated: (idx) => { kcm.roamingAggressiveness = idx }
            }

            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: i18n("Advanced Hardware Settings")
            }

            Repeater {
                model: kcm.moduleParameters

                RowLayout {
                    Kirigami.FormData.label: modelData.label + ":"
                    spacing: Kirigami.Units.smallSpacing

                    QQC2.Switch {
                        visible: modelData.controlType === "bool"
                        checked: Boolean(modelData.value)
                        onToggled: kcm.setParameterValue(modelData.module, modelData.name, checked)
                    }

                    QQC2.ComboBox {
                        visible: modelData.controlType === "enum"
                        textRole: "label"
                        valueRole: "value"
                        model: modelData.options
                        currentIndex: {
                            const opts = modelData.options || []
                            for (let i = 0; i < opts.length; ++i) {
                                if (opts[i].value === Number(modelData.value)) return i
                            }
                            return 0
                        }
                        onActivated: (idx) => {
                            kcm.setParameterValue(modelData.module, modelData.name, modelData.options[idx].value)
                        }
                    }

                    QQC2.SpinBox {
                        visible: modelData.controlType === "range"
                        from: Number(modelData.min)
                        to: Number(modelData.max)
                        value: Number(modelData.value)
                        editable: false
                        onValueModified: kcm.setParameterValue(modelData.module, modelData.name, value)
                    }

                    QQC2.TextField {
                        visible: modelData.controlType === "text"
                        text: String(modelData.value)
                        onEditingFinished: kcm.setParameterValue(modelData.module, modelData.name, text)
                    }

                    QQC2.Label {
                        Layout.fillWidth: true
                        text: modelData.description
                        wrapMode: Text.WordWrap
                        opacity: 0.7
                        font: Kirigami.Theme.smallFont
                    }
                }
            }
        }

        RowLayout {
            Layout.alignment: Qt.AlignRight
            spacing: Kirigami.Units.smallSpacing

            QQC2.Button {
                text: i18n("Save (Apply on Reboot)")
                icon.name: "document-save"
                onClicked: kcm.saveAndApply(false)
            }

            QQC2.Button {
                text: i18n("Save & Reload Driver")
                icon.name: "view-refresh"
                onClicked: kcm.saveAndApply(true)
            }
        }
    }
}
