import QtQuick 2.0
import Sailfish.Silica 1.0

// Everything about the watch, in one place: which one is paired, what it is
// told to do, and the things it is given - notifications, WiFi, GPS data.
// Pairing a watch and the watch's settings used to be two pages, one under
// the other; they are one page now.
Page {
    id: page

    // Shared between real errors and the probes' success summaries (which
    // start with "OK ") - only tinted red for an actual failure. The first
    // incarnation of this was the pairing page's, which surfaced
    // AppController::errorOccurred() persistently, not as a fading toast, so
    // that a failed GetManagedObjects/StartDiscovery call is visible
    // instead of looking identical to "scanned fine, found nothing".
    property string lastError: ""

    // What the watch answered to the last WiFi attempt, kept so it stays on
    // screen while reading it.
    property string wifiReport: ""

    // Not a binding: knownWatches() hits SQLite, so it is read when the
    // page opens and when the active watch changes, not on every repaint.
    property var knownWatches: []

    function refreshKnownWatches() {
        knownWatches = AppController.knownWatches()
    }

    // -1 until the watch has been asked, which only works while connected.
    property int watchNotifications: -1
    property string watchNotificationsDetail: ""

    Component.onCompleted: {
        refreshKnownWatches()
        AppController.refreshDevices()
        // Asking attaches to the watch for the one read and lets go again,
        // so this is gated on the watch being connected rather than on a
        // session already being up - there is none, most of the time.
        if (AppController.watchConnected)
            AppController.readWatchNotificationsEnabled()
    }

    onStatusChanged: {
        // Scanning burns battery and radio time on both ends - only run it
        // while this page is actually the one the user is looking at.
        if (status === PageStatus.Active) {
            // The installer is another process and tells this one nothing,
            // so the "is it there" signal is re-read whenever the page
            // becomes visible - which is when the user is back from it.
            AppController.refreshNotifyServiceState()
            AppController.startScan()
        } else if (status === PageStatus.Inactive) {
            AppController.stopScan()
        }
    }

    Connections {
        target: AppController
        onErrorOccurred: page.lastError = message
        onWifiResult: page.wifiReport = message
        // Phase 6 validation probe result (testWhiteboard()) - reuses the
        // same banner, not a separate one, since only one is ever relevant
        // to look at at a time here.
        onWhiteboardTestResult: page.lastError = summary
        // Same reuse as whiteboardTestResult - see testLogbookFetch()'s doc
        // comment in appcontroller.h for what this probe actually does.
        onLogbookTestResult: page.lastError = summary
        onPairedWatchChanged: page.refreshKnownWatches()
        onWatchNotificationsRead: {
            page.watchNotifications = value
            page.watchNotificationsDetail = detail
        }
        onWatchConnectedChanged: {
            if (AppController.watchConnected)
                AppController.readWatchNotificationsEnabled()
            else
                page.watchNotifications = -1
        }
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height

        PullDownMenu {
            MenuItem {
                text: qsTr("Refresh the list of watches")
                onClicked: AppController.refreshDevices()
            }
        }

        Column {
            id: column
            width: parent.width
            // Buttons have no margins of their own, so a run of them -
            // the watch section has four, the WiFi section six - came out
            // as one solid block. Reported from the forum thread.
            spacing: Theme.paddingMedium

            PageHeader { title: qsTr("Watch settings") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                visible: page.lastError.length > 0
                text: page.lastError
                wrapMode: Text.Wrap
                color: page.lastError.indexOf("OK ") === 0 ? Theme.secondaryColor
                                                            : Theme.errorColor
                font.pixelSize: Theme.fontSizeExtraSmall
            }

            // ---- the watch ----
            SectionHeader { text: qsTr("Watch") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                text: {
                    if (!AppController.watchPaired)
                        return qsTr("No watch paired")
                    var state = AppController.watchConnected
                            ? qsTr("connected")
                            : qsTr("not connected")
                    return AppController.pairedWatchName + " · " + state
                }
                wrapMode: Text.Wrap
                color: Theme.primaryColor
                font.pixelSize: Theme.fontSizeSmall
            }

            Label {
                visible: AppController.watchPaired && AppController.pairingLikelyLost
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.WordWrap
                color: Theme.errorColor
                font.pixelSize: Theme.fontSizeExtraSmall
                text: qsTr("The watch keeps hanging up the moment it connects. That is what a watch does when it has forgotten this phone - for instance after a reset, an update, or pairing it with another phone. Remove it in Settings > Bluetooth and pair it again.")
            }

            // Every watch that has been paired here, as a menu. Switching
            // used to mean forgetting one watch and finding the other in a
            // scan, which is three screens for something done daily when
            // two watches are in use.
            ListItem {
                id: watchSwitcher
                visible: page.knownWatches.length > 1
                contentHeight: Theme.itemSizeSmall
                onClicked: openMenu()

                Label {
                    x: Theme.horizontalPageMargin
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("Switch watch")
                    color: watchSwitcher.highlighted ? Theme.highlightColor : Theme.primaryColor
                }

                menu: ContextMenu {
                    Repeater {
                        model: page.knownWatches
                        MenuItem {
                            // The active one is listed too, marked, so the
                            // menu says which watch is in use rather than
                            // only offering the ones that are not.
                            text: modelData.active
                                  ? qsTr("%1 (in use)").arg(modelData.name) : modelData.name
                            onClicked: AppController.switchToWatch(modelData.address)
                        }
                    }
                }
            }

            // ---- finding and pairing ----
            //
            // The scan runs while this page is the one on screen. A watch has
            // to be paired in Settings > Bluetooth first - the system owns
            // the bond - and is then chosen here.
            SectionHeader {
                text: AppController.watchPaired ? qsTr("Change watch") : qsTr("Pair a watch")
            }

            Repeater {
                model: AppController.deviceModel

                delegate: ListItem {
                    id: delegateItem
                    width: column.width
                    contentHeight: Theme.itemSizeMedium
                    enabled: model.paired

                    Column {
                        anchors {
                            left: parent.left
                            right: parent.right
                            leftMargin: Theme.horizontalPageMargin
                            rightMargin: Theme.horizontalPageMargin
                            verticalCenter: parent.verticalCenter
                        }
                        spacing: Theme.paddingSmall

                        Label {
                            text: model.name
                            width: parent.width
                            truncationMode: TruncationMode.Fade
                            color: delegateItem.enabled ? Theme.primaryColor : Theme.secondaryColor
                        }
                        Label {
                            text: model.paired
                                  ? (model.connected ? qsTr("Paired · Connected") : qsTr("Paired"))
                                  : qsTr("Not paired - pair it in Settings > Bluetooth first")
                            color: Theme.secondaryColor
                            font.pixelSize: Theme.fontSizeExtraSmall
                            width: parent.width
                            truncationMode: TruncationMode.Fade
                        }
                    }

                    onClicked: AppController.selectWatch(model.objectPath, model.address, model.name)
                }
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                visible: AppController.deviceModel.count === 0
                wrapMode: Text.Wrap
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeSmall
                text: qsTr("No Suunto watch found yet. Make sure the watch is on and nearby, "
                           + "and paired in Settings > Bluetooth.")
            }

            Button {
                // The switcher's list only ever grew without this. Behind a
                // remorse timer because it is the one watch-side action that
                // throws something away - though not the field table, which
                // is kept per address and costs a minute to fetch again.
                x: Theme.horizontalPageMargin
                visible: AppController.watchPaired
                text: qsTr("Forget this watch")
                onClicked: forgetRemorse.execute(qsTr("Forgetting %1")
                                                  .arg(AppController.pairedWatchName),
                                                 function() { AppController.forgetWatch() })
            }

            RemorsePopup { id: forgetRemorse }

            // ---- what the watch is told to do ----
            SectionHeader { text: qsTr("Behaviour") }

            TextSwitch {
                // The watch's own switch, not a preference of this app's: a
                // watch with this off refuses a notification with 400, which
                // is exactly what a 9 Baro did while its own menu said
                // notifications were on.
                //
                // Shown whenever a watch is paired, and disabled with the
                // reason when the watch has not answered - the first version
                // hid it until the value was known, which made "could not
                // ask" look exactly like "this was never built".
                visible: AppController.watchPaired
                enabled: page.watchNotifications >= 0
                text: qsTr("Accept notifications on the watch")
                description: page.watchNotifications >= 0
                        ? qsTr("The setting on the watch itself. Needed before "
                                + "the notification daemon can send anything.")
                        : qsTr("The watch has not said: %1")
                                .arg(page.watchNotificationsDetail.length > 0
                                      ? page.watchNotificationsDetail
                                      : qsTr("not asked yet"))
                automaticCheck: false
                checked: page.watchNotifications === 1
                onClicked: AppController.setWatchNotificationsEnabled(
                               page.watchNotifications !== 1)
            }

            Button {
                // The one watch-side feature that needs no account: the
                // assist-data endpoints take no credential at all.
                x: Theme.horizontalPageMargin
                visible: AppController.watchPaired
                enabled: !AppController.gpsUpdateInProgress
                text: AppController.gpsUpdateInProgress
                      ? qsTr("Updating GPS data…")
                      : qsTr("Update GPS data")
                onClicked: AppController.updateWatchGps()
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                visible: AppController.watchPaired
                wrapMode: Text.Wrap
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeExtraSmall
                text: qsTr("Downloads the satellite predictions the watch uses to get a fix "
                           + "quickly, and writes them to it. Needs no Suunto account.")
            }

            TextSwitch {
                visible: AppController.watchPaired
                text: qsTr("Update GPS data daily")
                description: qsTr("The first watch sync of each day also refreshes the "
                                  + "watch's satellite predictions, so you never have to "
                                  + "do it by hand. Needs no Suunto account.")
                checked: AppController.dailyGpsUpdate
                onClicked: AppController.dailyGpsUpdate = !AppController.dailyGpsUpdate
            }

            TextSwitch {
                visible: AppController.watchPaired
                text: qsTr("Update the weather daily")
                description: qsTr("The first watch sync of each day also asks the watch to "
                                  + "fetch a new forecast. The watch does it over its own "
                                  + "WiFi, which has to be set up below, and this needs a "
                                  + "Suunto account.")
                enabled: AppController.cloudSignedIn
                checked: AppController.dailyWeatherSync
                onClicked: AppController.dailyWeatherSync = !AppController.dailyWeatherSync
            }

            TextSwitch {
                text: qsTr("Sync workouts when the watch connects")
                description: qsTr("Off by default: a sync is minutes of radio time, "
                                  + "and the watch coming into range isn't always a "
                                  + "reason to start one. Health data is not included "
                                  + "- the health page has its own action for that.")
                checked: AppController.syncOnConnect
                onClicked: AppController.syncOnConnect = checked
            }

            // ---- notifications ----
            //
            // The service section is absent in a build that carries no
            // service to install, rather than present and inert. See
            // AppController::installNotifyService().
            SectionHeader {
                text: qsTr("Notifications")
                visible: AppController.notifyServiceInstallable
            }

            Label {
                visible: AppController.notifyServiceInstallable
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeExtraSmall
                text: AppController.notifyServiceSeen
                      ? qsTr("The notification service is installed. The phone's own "
                             + "notifications are forwarded to the watch.")
                      : qsTr("Forwarding the phone's notifications to the watch needs a "
                             + "small second package. It cannot be part of this app: "
                             + "seeing another app's notification needs a connection the "
                             + "sandbox will not relay. This app carries it and the "
                             + "system installs it - you will be asked to confirm.")
            }

            Button {
                visible: AppController.notifyServiceInstallable
                x: Theme.horizontalPageMargin
                text: AppController.notifyServiceSeen
                      ? qsTr("Reinstall the service")
                      : qsTr("Install the service")
                onClicked: AppController.installNotifyService()
            }

            Label {
                // Said before the attempt, not only after a refusal: an
                // unsigned package is rejected without explaining itself.
                visible: AppController.notifyServiceInstallable
                         && !AppController.notifyServiceSeen
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeExtraSmall
                text: qsTr("If the install is refused, allow untrusted software in "
                           + "Settings | Untrusted software, then try again.")
            }

            // The notification encoder's first contact with a watch. Every
            // byte of it was built against three captured requests and
            // checked byte-for-byte against them, which says nothing about
            // whether a watch accepts one we composed - that is what this
            // is for. The category picker is here because it is the one
            // field whose effect can only be seen on the watch's own
            // screen: 0 arrives filed the way a calendar alert is, 6 the
            // way a text message is.
            SectionHeader {
                text: qsTr("Send a test notification")
                visible: AppController.watchConnected
            }

            Column {
                visible: AppController.watchConnected
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                spacing: Theme.paddingSmall

                TextField {
                    id: notificationTitleField
                    width: parent.width
                    label: qsTr("Notification title")
                    placeholderText: qsTr("Testi")
                    EnterKey.iconSource: "image://theme/icon-m-enter-next"
                    EnterKey.onClicked: notificationMessageField.focus = true
                }

                TextField {
                    id: notificationMessageField
                    width: parent.width
                    label: qsTr("Notification message")
                    placeholderText: qsTr("Alarivin teksti")
                    EnterKey.iconSource: "image://theme/icon-m-enter-accept"
                    EnterKey.onClicked: sendNotificationButton.clicked()
                }

                ComboBox {
                    id: notificationCategoryBox
                    width: parent.width
                    label: qsTr("Category")
                    currentIndex: 0
                    menu: ContextMenu {
                        MenuItem { text: qsTr("Other") }
                        MenuItem { text: qsTr("Incoming call") }
                        MenuItem { text: qsTr("Missed call") }
                        MenuItem { text: qsTr("Social") }
                        MenuItem { text: qsTr("Schedule") }
                        MenuItem { text: qsTr("Email or message") }
                    }
                    // The ANCS ids behind those six, in order.
                    property var ids: [0, 1, 2, 4, 5, 6]
                }

                Row {
                    spacing: Theme.paddingSmall

                    Button {
                        id: sendNotificationButton
                        enabled: notificationTitleField.text.length > 0
                        text: qsTr("Send to watch")
                        onClicked: AppController.testNotification(notificationTitleField.text,
                                                                  notificationMessageField.text,
                                                                  notificationCategoryBox.ids[
                                                                      notificationCategoryBox.currentIndex])
                    }

                    Button {
                        text: qsTr("Take it back")
                        onClicked: AppController.testNotificationRemove()
                    }
                }
            }

            // ---- the watch's wifi ----
            SectionHeader { text: qsTr("Watch WiFi") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
                // Said plainly because it is the point of the feature: the
                // watch does the downloading, not the phone.
                text: qsTr("The watch downloads offline maps and GPS predictions over "
                           + "WiFi by itself. The network is stored here and handed to "
                           + "the watch; the passphrase goes into the same vault as the "
                           + "account's and is never shown again.")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                visible: AppController.wifiSsid.length > 0
                color: Theme.highlightColor
                text: AppController.wifiKeyStored
                       ? qsTr("Stored: %1, with a passphrase").arg(AppController.wifiSsid)
                       : qsTr("Stored: %1, open network").arg(AppController.wifiSsid)
            }

            TextField {
                id: wifiSsidField
                width: parent.width
                label: qsTr("Network name (SSID)")
                text: AppController.wifiSsid
                inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
                EnterKey.iconSource: "image://theme/icon-m-enter-next"
                EnterKey.onClicked: wifiKeyField.focus = true
            }

            TextField {
                id: wifiKeyField
                width: parent.width
                label: qsTr("Passphrase")
                placeholderText: AppController.wifiKeyStored
                                  ? qsTr("Stored - type to replace")
                                  : qsTr("Leave empty for an open network")
                echoMode: TextInput.PasswordEchoOnEdit
                inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
                EnterKey.iconSource: "image://theme/icon-m-enter-accept"
                EnterKey.onClicked: focus = false
            }

            Button {
                x: Theme.horizontalPageMargin
                text: qsTr("Save the network")
                enabled: wifiSsidField.text.length > 0
                onClicked: {
                    AppController.setWifiCredentials(wifiSsidField.text, wifiKeyField.text)
                    // Not kept on the page: it is in the vault now, and a
                    // field that still holds it is a field that can show it.
                    wifiKeyField.text = ""
                }
            }

            Button {
                x: Theme.horizontalPageMargin
                text: AppController.wifiBusy ? qsTr("Talking to the watch…")
                                              : qsTr("Send to the watch")
                enabled: !AppController.wifiBusy && AppController.wifiSsid.length > 0
                         && AppController.watchPaired
                onClicked: AppController.sendWifiToWatch()
            }

            Button {
                x: Theme.horizontalPageMargin
                // Needed before the watch can fetch anything itself: the
                // API address and a credential of its own.
                text: qsTr("Give the watch its cloud credentials")
                enabled: !AppController.wifiBusy && AppController.watchPaired
                         && AppController.cloudSignedIn
                onClicked: AppController.sendCloudCredentialsToWatch()
            }

            Button {
                x: Theme.horizontalPageMargin
                // Same mechanism as the weather, one page further: the
                // regions are chosen there and the watch fetches them.
                text: qsTr("Offline maps for the watch")
                enabled: AppController.cloudSignedIn
                onClicked: pageStack.push(Qt.resolvedUrl("OfflineMapsPage.qml"))
            }

            Button {
                x: Theme.horizontalPageMargin
                // Not a command, which the captures settled: it writes the
                // credential the watch needs and subscribes to the
                // resource the official app subscribes to. The watch does
                // the fetching, over its own WiFi.
                text: qsTr("Let the watch fetch its weather")
                enabled: !AppController.wifiBusy && AppController.watchPaired
                         && AppController.cloudSignedIn
                onClicked: AppController.syncWatchWeather()
            }

            Button {
                x: Theme.horizontalPageMargin
                // Reads what the watch holds: when it last synced the
                // weather - the date on its own screen - where it thinks
                // it is, and the current reading.
                text: qsTr("Read the watch's weather state")
                enabled: !AppController.wifiBusy && AppController.watchPaired
                onClicked: AppController.readWatchWeatherState()
            }

            Button {
                x: Theme.horizontalPageMargin
                // Writes the phone's time, zone and daylight-saving offsets
                // to the watch, after reading the watch's own value and
                // finding it laid out as expected. Winter only for now.
                text: qsTr("Set the watch's clock from the phone")
                enabled: !AppController.wifiBusy && AppController.watchPaired
                onClicked: AppController.setWatchClockFromPhone()
            }

            Button {
                x: Theme.horizontalPageMargin
                // Whose fault a wrong forecast is: asks the weather server
                // the way the watch does, with the watch's own position,
                // and sets the answer beside what the watch holds.
                text: qsTr("Compare the watch's weather with the server's")
                enabled: !AppController.wifiBusy && AppController.watchPaired
                         && AppController.cloudSignedIn
                onClicked: AppController.diagnoseWatchWeather()
            }

            Button {
                x: Theme.horizontalPageMargin
                // The watch is the only one that knows whether its own
                // download worked; this is where it says so.
                text: qsTr("Read the watch's event log")
                enabled: !AppController.wifiBusy && AppController.watchPaired
                onClicked: AppController.readWatchEventLog()
            }

            Button {
                x: Theme.horizontalPageMargin
                text: qsTr("Read the watch's WiFi state")
                enabled: !AppController.wifiBusy && AppController.watchPaired
                onClicked: AppController.readWatchWifiState()
            }

            Button {
                x: Theme.horizontalPageMargin
                visible: AppController.wifiSsid.length > 0
                text: qsTr("Forget the network")
                onClicked: AppController.forgetWifiCredentials()
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                visible: page.wifiReport.length > 0
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryHighlightColor
                // The watch's own answers, byte for byte where they are not
                // decoded yet. This is the measurement - see
                // docs/wifi-and-offline-maps.md - so it is shown rather
                // than swallowed.
                text: page.wifiReport
            }

            Item { width: 1; height: Theme.paddingLarge }
        }

        VerticalScrollDecorator {}
    }
}
