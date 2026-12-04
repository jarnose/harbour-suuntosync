import QtQuick 2.0
import Sailfish.Silica 1.0

// The app's own preferences. What belongs to an account is on Accounts and
// what belongs to the watch is on Watch settings; this page used to hold
// all three, in one long scroll, and the first two have moved out.
Page {
    id: page

    // What each of the two pages beneath says about itself, so the entry
    // tells you its state without opening it.
    function accountsSummary() {
        var parts = []
        parts.push(AppController.cloudSignedIn
                   ? qsTr("Suunto: %1").arg(AppController.cloudEmail)
                   : qsTr("Suunto: not signed in"))
        parts.push(Endurain.signedIn
                   ? qsTr("Endurain: %1").arg(Endurain.username)
                   : qsTr("Endurain: not signed in"))
        return parts.join(" · ")
    }

    function watchSummary() {
        if (!AppController.watchPaired)
            return qsTr("No watch paired")
        return AppController.pairedWatchName + " · "
                + (AppController.watchConnected ? qsTr("connected") : qsTr("not connected"))
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height

        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader { title: qsTr("Settings") }

            BackgroundItem {
                id: accountsItem
                width: parent.width
                height: Theme.itemSizeMedium
                onClicked: pageStack.push(Qt.resolvedUrl("AccountsPage.qml"))

                Column {
                    anchors {
                        left: parent.left
                        right: chevron1.left
                        leftMargin: Theme.horizontalPageMargin
                        rightMargin: Theme.paddingMedium
                        verticalCenter: parent.verticalCenter
                    }
                    Label {
                        width: parent.width
                        text: qsTr("Accounts")
                        color: accountsItem.highlighted ? Theme.highlightColor : Theme.primaryColor
                    }
                    Label {
                        width: parent.width
                        truncationMode: TruncationMode.Fade
                        text: page.accountsSummary()
                        color: Theme.secondaryColor
                        font.pixelSize: Theme.fontSizeExtraSmall
                    }
                }
                Image {
                    id: chevron1
                    anchors {
                        right: parent.right
                        rightMargin: Theme.horizontalPageMargin
                        verticalCenter: parent.verticalCenter
                    }
                    source: "image://theme/icon-m-right?"
                            + (accountsItem.highlighted ? Theme.highlightColor : Theme.primaryColor)
                }
            }

            BackgroundItem {
                id: watchItem
                width: parent.width
                height: Theme.itemSizeMedium
                onClicked: pageStack.push(Qt.resolvedUrl("WatchSettingsPage.qml"))

                Column {
                    anchors {
                        left: parent.left
                        right: chevron2.left
                        leftMargin: Theme.horizontalPageMargin
                        rightMargin: Theme.paddingMedium
                        verticalCenter: parent.verticalCenter
                    }
                    Label {
                        width: parent.width
                        text: qsTr("Watch settings")
                        color: watchItem.highlighted ? Theme.highlightColor : Theme.primaryColor
                    }
                    Label {
                        width: parent.width
                        truncationMode: TruncationMode.Fade
                        text: page.watchSummary()
                        color: Theme.secondaryColor
                        font.pixelSize: Theme.fontSizeExtraSmall
                    }
                }
                Image {
                    id: chevron2
                    anchors {
                        right: parent.right
                        rightMargin: Theme.horizontalPageMargin
                        verticalCenter: parent.verticalCenter
                    }
                    source: "image://theme/icon-m-right?"
                            + (watchItem.highlighted ? Theme.highlightColor : Theme.primaryColor)
                }
            }

            // ---- map ----
            SectionHeader { text: qsTr("Map") }

            TextSwitch {
                text: qsTr("Show a base map under the track")
                description: qsTr("Off by default: the tiles come from somebody else's "
                                  + "servers, and a map is a want rather than a need.")
                checked: AppController.baseMapEnabled
                onClicked: AppController.baseMapEnabled = !AppController.baseMapEnabled
            }

            // Only shown when the map is on: a URL field above a switch that
            // ignores it would invite filling in something that does nothing.
            Column {
                width: parent.width
                visible: AppController.baseMapEnabled

                TextField {
                    width: parent.width
                    label: qsTr("Tile address")
                    text: AppController.mapTileUrl
                    inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase
                    EnterKey.iconSource: "image://theme/icon-m-enter-accept"
                    EnterKey.onClicked: {
                        AppController.mapTileUrl = text
                        focus = false
                    }
                    onActiveFocusChanged: {
                        if (!activeFocus)
                            AppController.mapTileUrl = text
                    }
                }

                Label {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * x
                    wrapMode: Text.Wrap
                    text: qsTr("Either a TileJSON address or a {z}/{x}/{y} template. The "
                               + "default is OpenFreeMap, which needs no account and allows "
                               + "this use; its attribution is drawn on the map. Vector "
                               + "tiles only for now - an address serving images will say so.")
                    color: Theme.secondaryColor
                    font.pixelSize: Theme.fontSizeExtraSmall
                }

                Button {
                    x: Theme.horizontalPageMargin
                    visible: AppController.mapTileUrl !== AppController.defaultMapTileUrl
                    text: qsTr("Back to the default source")
                    onClicked: AppController.mapTileUrl = AppController.defaultMapTileUrl
                }
            }

            SectionHeader { text: qsTr("Cover") }

            ComboBox {
                width: parent.width
                label: qsTr("Cover button")
                description: qsTr("What the cover's one button does.")
                currentIndex: {
                    var a = AppController.coverAction
                    if (a === "watchHealth") return 1
                    if (a === "uploadWorkouts") return 2
                    if (a === "uploadHealth") return 3
                    if (a === "all") return 4
                    return 0
                }
                menu: ContextMenu {
                    MenuItem {
                        text: qsTr("Sync workouts from the watch")
                        onClicked: AppController.coverAction = "watchWorkouts"
                    }
                    MenuItem {
                        text: qsTr("Sync health data from the watch")
                        onClicked: AppController.coverAction = "watchHealth"
                    }
                    MenuItem {
                        text: qsTr("Upload workouts to the cloud")
                        onClicked: AppController.coverAction = "uploadWorkouts"
                    }
                    MenuItem {
                        text: qsTr("Upload health data to the cloud")
                        onClicked: AppController.coverAction = "uploadHealth"
                    }
                    MenuItem {
                        text: qsTr("Everything, both directions")
                        onClicked: AppController.coverAction = "all"
                    }
                }
            }

            TextSwitch {
                text: qsTr("Show today's steps too")
                description: qsTr("Under whatever the cover shows - the day's steps "
                                  + "and last night's sleep are not alternatives.")
                checked: AppController.coverSteps
                onClicked: AppController.coverSteps = !AppController.coverSteps
            }

            ComboBox {
                width: parent.width
                label: qsTr("Show")
                currentIndex: {
                    var m = AppController.coverMode
                    if (m === "totals") return 1
                    if (m === "progress") return 2
                    if (m === "sleep") return 3
                    if (m === "nothing") return 4
                    return 0
                }
                menu: ContextMenu {
                    MenuItem { text: qsTr("Latest workout") }
                    MenuItem { text: qsTr("Lifetime totals") }
                    MenuItem { text: qsTr("Fitness, fatigue and form") }
                    MenuItem { text: qsTr("Last night's sleep") }
                    MenuItem { text: qsTr("Nothing") }
                }
                onCurrentIndexChanged: {
                    // Index order is presentation only - the mode is stored
                    // as its own name, so inserting one in the middle does
                    // not reinterpret what somebody already chose.
                    var modes = ["latest", "totals", "progress", "sleep", "nothing"]
                    AppController.coverMode = modes[currentIndex]
                }
            }

            // ---- about ----
            SectionHeader { text: qsTr("About") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                text: qsTr("Syncs workouts and health data with a Suunto watch over "
                           + "Bluetooth, and with the Suunto cloud. Not affiliated with "
                           + "or endorsed by Suunto.")
                wrapMode: Text.Wrap
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeExtraSmall
            }

            Item { width: 1; height: Theme.paddingLarge }
        }

        VerticalScrollDecorator {}
    }
}
