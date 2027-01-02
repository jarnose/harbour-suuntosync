import QtQuick 2.0
import Sailfish.Silica 1.0

// The services workouts are sent to and fetched from. Each account says
// whether it is signed in and has two switches, one for workouts and one for
// health data: whether that kind of data is sent to it in "Sync everything"
// on the main page and on the cover, and automatically after a watch sync.
// A kind that is switched off is not sent by either; the Suunto cloud is
// still read from, since reading is not sending.
//
// More accounts are expected to follow these two, and each gets a section
// here of the same shape.
Page {
    id: page

    property string lastError: ""

    // Not bindings: each is a read of the database, wanted when the page
    // opens and when something that changes it has happened.
    property int pending: 0
    property int heldBack: 0

    function refreshCounts() {
        pending = Endurain.pendingCount()
        heldBack = Endurain.heldBackCount()
    }

    Component.onCompleted: refreshCounts()

    Connections {
        target: AppController
        onErrorOccurred: page.lastError = message
        // A sync that has just ended may have brought workouts in.
        onWorkoutSyncInProgressChanged: page.refreshCounts()
    }

    Connections {
        target: Endurain
        onAccountChanged: page.refreshCounts()
        onUploadFinished: page.refreshCounts()
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height

        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader { title: qsTr("Accounts") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                visible: page.lastError.length > 0
                text: page.lastError
                wrapMode: Text.Wrap
                color: Theme.highlightColor
                font.pixelSize: Theme.fontSizeExtraSmall
            }

            // ---- Suunto ----
            SectionHeader { text: qsTr("Suunto") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                text: AppController.cloudSignedIn
                      ? AppController.cloudEmail
                      : qsTr("Not signed in. The app works without an account - "
                             + "signing in adds cloud workouts and lets you upload.")
                wrapMode: Text.Wrap
                color: AppController.cloudSignedIn ? Theme.primaryColor
                                                    : Theme.secondaryHighlightColor
                font.pixelSize: Theme.fontSizeSmall
            }

            Button {
                x: Theme.horizontalPageMargin
                text: AppController.cloudSignedIn ? qsTr("Sign out") : qsTr("Sign in")
                onClicked: {
                    if (AppController.cloudSignedIn)
                        AppController.logoutFromCloud()
                    else
                        pageStack.push(Qt.resolvedUrl("LoginPage.qml"))
                }
            }

            TextSwitch {
                text: qsTr("Send workouts automatically")
                description: qsTr("Sends watch workouts to the Suunto cloud during "
                                  + "\"Sync everything\" and from the cover, and uploads new "
                                  + "ones after every watch sync, without asking. Off: "
                                  + "nothing is sent unless you send it.")
                enabled: AppController.cloudSignedIn
                checked: AppController.autoUploadSuuntoWorkouts
                onClicked: AppController.autoUploadSuuntoWorkouts = !AppController.autoUploadSuuntoWorkouts
            }

            TextSwitch {
                text: qsTr("Send health data automatically")
                description: qsTr("Sends the sleep, recovery and steps read from the watch "
                                  + "to the Suunto cloud during \"Sync everything\" and "
                                  + "after every health sync.")
                enabled: AppController.cloudSignedIn
                checked: AppController.autoUploadSuuntoHealth
                onClicked: AppController.autoUploadSuuntoHealth = !AppController.autoUploadSuuntoHealth
            }

            TextSwitch {
                text: qsTr("Mark workouts as synced on the watch")
                description: qsTr("After a workout has been sent to the Suunto cloud, tells "
                                  + "the watch it is synced, as the official Suunto app does. "
                                  + "Without it, the official app sends the same workouts to "
                                  + "the cloud again. Needs the watch in reach; the marks wait "
                                  + "until it is.")
                enabled: AppController.cloudSignedIn
                checked: AppController.markSyncedOnWatch
                onClicked: AppController.markSyncedOnWatch = !AppController.markSyncedOnWatch
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                visible: AppController.markSyncedOnWatch
                wrapMode: Text.Wrap
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeExtraSmall
                text: AppController.watchMarkBusy
                      ? qsTr("Marking on the watch…")
                      : (AppController.pendingWatchMarks > 0
                         ? qsTr("%1 workouts are waiting to be marked on the watch.")
                               .arg(AppController.pendingWatchMarks)
                         : qsTr("Nothing is waiting to be marked on the watch."))
            }

            Button {
                x: Theme.horizontalPageMargin
                visible: AppController.markSyncedOnWatch
                enabled: !AppController.watchMarkBusy && !AppController.wifiBusy
                         && AppController.pendingWatchMarks > 0
                text: qsTr("Mark them on the watch now")
                onClicked: AppController.flushWatchMarks()
            }

            Button {
                x: Theme.horizontalPageMargin
                visible: AppController.markSyncedOnWatch
                enabled: !AppController.watchMarkBusy && !AppController.wifiBusy
                // The workouts sent before the switch was on: a separate,
                // deliberate action, like the older-workouts button below.
                text: qsTr("Mark the workouts already sent too")
                onClicked: AppController.markUploadedWorkoutsOnWatch()
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                visible: AppController.cloudSignedIn
                // "or changed" is load-bearing and measured: the cloud's
                // `since` matches a workout's last-modified time, so an
                // ordinary sync does bring back an edit made elsewhere.
                // This text used to offer that as the reason to re-fetch
                // everything, which was wrong.
                text: qsTr("A normal sync asks the cloud only for what is new "
                           + "or changed, including workouts edited elsewhere. "
                           + "Fetch everything again only if this phone's copy "
                           + "looks wrong.")
                wrapMode: Text.Wrap
                color: Theme.secondaryHighlightColor
                font.pixelSize: Theme.fontSizeExtraSmall
            }

            Button {
                x: Theme.horizontalPageMargin
                visible: AppController.cloudSignedIn
                text: AppController.workoutSyncInProgress
                      ? qsTr("Fetching…") : qsTr("Fetch all workouts again")
                enabled: !AppController.workoutSyncInProgress
                onClicked: AppController.resyncCloudWorkouts()
            }

            // ---- Endurain ----
            SectionHeader { text: qsTr("Endurain") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                visible: !Endurain.signedIn
                wrapMode: Text.Wrap
                color: Theme.secondaryHighlightColor
                font.pixelSize: Theme.fontSizeSmall
                text: qsTr("Your own Endurain server. Signing in lets the app send your "
                           + "workouts to it as FIT files.")
            }

            // Signed out: the three things a sign-in needs. The password is
            // used once and not kept; the session is stored in the vault.
            Column {
                width: parent.width
                visible: !Endurain.signedIn
                spacing: Theme.paddingSmall

                TextField {
                    id: serverField
                    width: parent.width
                    label: qsTr("Server address")
                    placeholderText: qsTr("endurain.example.com")
                    text: Endurain.serverUrl
                    inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase
                                      | Qt.ImhNoPredictiveText
                    EnterKey.iconSource: "image://theme/icon-m-enter-next"
                    EnterKey.onClicked: userField.focus = true
                }

                // An explicit http:// is taken at its word - a server on the
                // home network is a normal setup - but the password, the
                // one-time code and the session all cross it unencrypted, so
                // say so where the address is typed.
                Label {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * x
                    visible: serverField.text.trim().toLowerCase().indexOf("http://") === 0
                    wrapMode: Text.Wrap
                    color: Theme.errorColor
                    font.pixelSize: Theme.fontSizeSmall
                    text: qsTr("This address uses http://, so your password and session are sent "
                               + "without encryption. Use https:// unless the server is on a network "
                               + "you trust.")
                }

                TextField {
                    id: userField
                    width: parent.width
                    label: qsTr("User name")
                    text: Endurain.username
                    inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
                    EnterKey.iconSource: "image://theme/icon-m-enter-next"
                    EnterKey.onClicked: passwordField.focus = true
                }

                PasswordField {
                    id: passwordField
                    width: parent.width
                    label: qsTr("Password")
                    EnterKey.iconSource: "image://theme/icon-m-enter-accept"
                    EnterKey.onClicked: signInButton.clicked()
                }

                TextField {
                    id: mfaField
                    width: parent.width
                    visible: Endurain.mfaRequired
                    label: qsTr("Code from your authenticator app")
                    inputMethodHints: Qt.ImhDigitsOnly
                    EnterKey.iconSource: "image://theme/icon-m-enter-accept"
                    EnterKey.onClicked: Endurain.submitMfa(text)
                }

                Button {
                    id: signInButton
                    x: Theme.horizontalPageMargin
                    enabled: !Endurain.busy
                    text: Endurain.mfaRequired ? qsTr("Send the code") : qsTr("Sign in")
                    onClicked: {
                        if (Endurain.mfaRequired) {
                            Endurain.submitMfa(mfaField.text)
                        } else {
                            Endurain.signIn(serverField.text, userField.text, passwordField.text)
                        }
                    }
                }
            }

            // Signed in.
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                visible: Endurain.signedIn
                wrapMode: Text.WrapAnywhere
                color: Theme.primaryColor
                font.pixelSize: Theme.fontSizeSmall
                text: qsTr("%1 on %2").arg(Endurain.username).arg(Endurain.serverUrl)
            }

            Button {
                x: Theme.horizontalPageMargin
                visible: Endurain.signedIn
                text: qsTr("Sign out")
                onClicked: Endurain.signOut()
            }

            TextSwitch {
                visible: Endurain.signedIn
                text: qsTr("Send workouts automatically")
                description: qsTr("Sends watch workouts to Endurain during \"Sync everything\" "
                                  + "and from the cover, and after every watch sync. What is "
                                  + "already on the phone when you switch this on is not sent "
                                  + "unless you choose to send it.")
                checked: Endurain.syncWorkouts
                onClicked: Endurain.syncWorkouts = !Endurain.syncWorkouts
            }

            TextSwitch {
                visible: Endurain.signedIn
                text: qsTr("Send health data automatically")
                description: qsTr("Writes your nights and daily step counts from the last two "
                                  + "weeks into Endurain's sleep and steps records, during "
                                  + "\"Sync everything\" and after every health sync. A record "
                                  + "for a date that differs replaces the one Endurain has. "
                                  + "Recovery and stress have no place in Endurain.")
                checked: Endurain.syncHealth
                onClicked: Endurain.syncHealth = !Endurain.syncHealth
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                visible: Endurain.signedIn
                wrapMode: Text.Wrap
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeExtraSmall
                text: page.pending > 0
                      ? qsTr("%1 workouts are waiting to be sent.").arg(page.pending)
                      : qsTr("Nothing is waiting to be sent.")
            }

            Button {
                x: Theme.horizontalPageMargin
                visible: Endurain.signedIn
                enabled: !Endurain.uploading && page.pending > 0
                text: Endurain.uploading ? qsTr("Sending…") : qsTr("Send them now")
                onClicked: Endurain.uploadPending()
            }

            Button {
                x: Theme.horizontalPageMargin
                visible: Endurain.signedIn
                enabled: !Endurain.uploading
                text: qsTr("Send all health data now")
                onClicked: Endurain.uploadHealth(0)
            }

            Button {
                // The workouts that were on the phone when sync was first
                // switched on. A separate, deliberate action: it puts that
                // many activities on somebody's server.
                x: Theme.horizontalPageMargin
                visible: Endurain.signedIn && page.heldBack > 0
                enabled: !Endurain.uploading
                text: qsTr("Send the %1 older workouts too").arg(page.heldBack)
                onClicked: Endurain.releaseHeldBack()
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                visible: Endurain.message.length > 0
                wrapMode: Text.Wrap
                color: Theme.secondaryHighlightColor
                font.pixelSize: Theme.fontSizeExtraSmall
                text: Endurain.message
            }

            Item { width: 1; height: Theme.paddingLarge }
        }

        VerticalScrollDecorator {}
    }
}
