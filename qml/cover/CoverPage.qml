import QtQuick 2.0
import Sailfish.Silica 1.0
import "../pages/ActivityTypes.js" as ActivityTypes

// What the cover shows is a setting, because there is no one right answer:
// somebody training for a distance wants lifetime totals, somebody tracking
// recovery wants last night, and somebody who just uses the app to sync
// wants neither. See AppController::coverMode().
CoverBackground {
    id: cover

    property var summary: ({})

    function refresh() {
        summary = AppController.coverSummary()
    }

    Component.onCompleted: refresh()

    Connections {
        target: AppController
        // There is no "workouts changed" signal, so this keys off the sync
        // finishing - which is when the list has actually changed. Checked
        // against AppController's signal list rather than assumed; an
        // invented signal name fails silently in QML.
        onWorkoutSyncInProgressChanged: {
            if (!AppController.workoutSyncInProgress)
                cover.refresh()
        }
        onHealthDataChanged: cover.refresh()
        onCoverModeChanged: cover.refresh()
    }

    function formatDuration(seconds) {
        var h = Math.floor(seconds / 3600)
        var m = Math.floor((seconds % 3600) / 60)
        return h > 0 ? h + " h " + m + " min" : m + " min"
    }

    Label {
        id: title
        anchors {
            top: parent.top
            topMargin: Theme.paddingLarge
            horizontalCenter: parent.horizontalCenter
        }
        text: "Suunto Sync"
        color: Theme.secondaryColor
        font.pixelSize: Theme.fontSizeExtraSmall
        visible: AppController.coverMode !== "nothing"
    }

    // The cover's action strip owns the bottom of the cover, and content
    // centred in the *whole* cover runs under it - last night's sleep did,
    // by about a third of the button's height. So there is one content
    // area, from under the title to above the strip, and every mode is
    // centred in that.
    //
    // The clearance is measured on the device rather than taken from the
    // theme: Silica does not publish the strip's height, and
    // Theme.itemSizeSmall alone still left the lowest line a few pixels
    // under the button.
    Item {
        id: content
        anchors {
            top: title.bottom
            left: parent.left
            right: parent.right
            bottom: parent.bottom
            bottomMargin: Theme.itemSizeSmall + Theme.paddingLarge
        }
    }

    // ---- latest workout ----
    Column {
        anchors {
            centerIn: content
            verticalCenterOffset: Theme.paddingSmall
        }
        width: parent.width - 2 * Theme.paddingMedium
        spacing: Theme.paddingSmall
        visible: AppController.coverMode === "latest" && cover.summary.hasWorkout === true

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: cover.summary.hasWorkout
                  ? ActivityTypes.name(cover.summary.activityId, cover.summary.source)
                  : ""
            color: Theme.primaryColor
            font.pixelSize: Theme.fontSizeSmall
            truncationMode: TruncationMode.Fade
        }
        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: cover.summary.hasWorkout
                  ? (cover.summary.distance > 0
                     ? (cover.summary.distance / 1000).toFixed(1) + " km"
                     : cover.formatDuration(cover.summary.duration))
                  : ""
            color: Theme.highlightColor
            font.pixelSize: Theme.fontSizeLarge
        }
        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: cover.summary.hasWorkout
                  ? Qt.formatDateTime(new Date(cover.summary.startTime), "d.M.")
                  : ""
            color: Theme.secondaryColor
            font.pixelSize: Theme.fontSizeExtraSmall
        }
    }

    // ---- lifetime totals ----
    Column {
        anchors {
            centerIn: content
            verticalCenterOffset: Theme.paddingSmall
        }
        width: parent.width - 2 * Theme.paddingMedium
        spacing: Theme.paddingSmall
        visible: AppController.coverMode === "totals" && cover.summary.hasWorkout === true

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: cover.summary.hasWorkout
                  ? (cover.summary.totalDistance / 1000).toFixed(0) + " km"
                  : ""
            color: Theme.highlightColor
            font.pixelSize: Theme.fontSizeLarge
        }
        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: cover.summary.hasWorkout
                  ? cover.formatDuration(cover.summary.totalTime) : ""
            color: Theme.primaryColor
            font.pixelSize: Theme.fontSizeExtraSmall
        }
        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            //: %1 is a number of workouts
            text: cover.summary.hasWorkout
                  ? qsTr("%1 workouts").arg(cover.summary.count) : ""
            color: Theme.secondaryColor
            font.pixelSize: Theme.fontSizeExtraSmall
        }
    }

    // ---- fitness, fatigue and form ----
    // Three figures rather than one, because each is meaningless without
    // the others: a high fitness with a high fatigue is not the same state
    // as a high fitness with a low one, which is the whole point of form.
    Column {
        anchors {
            centerIn: content
            verticalCenterOffset: Theme.paddingSmall
        }
        width: parent.width - 2 * Theme.paddingLarge
        spacing: Theme.paddingSmall
        visible: AppController.coverMode === "progress"
                 && cover.summary.hasProgress === true

        Repeater {
            model: cover.summary.hasProgress === true
                   ? [
                       { value: String(Math.round(cover.summary.ctl)),
                         label: qsTr("Fitness") },
                       { value: String(Math.round(cover.summary.atl)),
                         label: qsTr("Fatigue") },
                       { value: cover.summary.tsb >= 0
                                ? "+" + Math.round(cover.summary.tsb)
                                : String(Math.round(cover.summary.tsb)),
                         label: qsTr("Form") }
                     ]
                   : []

            Item {
                width: parent.width
                height: value.height

                Label {
                    anchors.left: parent.left
                    anchors.baseline: value.baseline
                    text: modelData.label
                    color: Theme.secondaryColor
                    font.pixelSize: Theme.fontSizeExtraSmall
                }
                Label {
                    id: value
                    anchors.right: parent.right
                    text: modelData.value
                    color: Theme.highlightColor
                    font.pixelSize: Theme.fontSizeMedium
                }
            }
        }
    }

    // ---- last night ----
    Column {
        anchors {
            centerIn: content
            verticalCenterOffset: Theme.paddingSmall
        }
        width: parent.width - 2 * Theme.paddingMedium
        spacing: Theme.paddingSmall
        visible: AppController.coverMode === "sleep" && cover.summary.hasSleep === true

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: cover.summary.hasSleep
                  ? cover.formatDuration(cover.summary.sleepDuration) : ""
            color: Theme.highlightColor
            font.pixelSize: Theme.fontSizeLarge
        }
        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            // Quality is 0..1 and can be absent - the watch does not always
            // measure it, and an absent value must not show as 0 %.
            text: (cover.summary.hasSleep && cover.summary.sleepQuality > 0)
                  ? Math.round(cover.summary.sleepQuality * 100) + " %"
                  : ""
            color: Theme.primaryColor
            font.pixelSize: Theme.fontSizeExtraSmall
        }
        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: cover.summary.hasSleep
                  ? Qt.formatDateTime(new Date(cover.summary.sleepStart), "d.M.") : ""
            color: Theme.secondaryColor
            font.pixelSize: Theme.fontSizeExtraSmall
        }
    }

    // Nothing to show yet - better than an empty cover that looks broken.
    Label {
        anchors.centerIn: content
        width: parent.width - 2 * Theme.paddingMedium
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        // Each mode has its own idea of "nothing yet", so this asks the
        // mode rather than carrying one condition with exceptions bolted
        // on - the shape that was already one mode away from being wrong.
        visible: {
            var m = AppController.coverMode
            if (m === "nothing") return false
            if (m === "sleep") return cover.summary.hasSleep !== true
            if (m === "progress") return cover.summary.hasProgress !== true
            return cover.summary.hasWorkout !== true
        }
        text: qsTr("Nothing synced yet")
        color: Theme.secondaryColor
        font.pixelSize: Theme.fontSizeExtraSmall
    }

    // Steps, under whatever the chosen mode draws. Its own anchor at the
    // bottom rather than a sixth mode, because the day's steps and last
    // night's sleep are not alternatives - that was the point of the
    // request.
    Label {
        anchors {
            bottom: content.bottom
            horizontalCenter: parent.horizontalCenter
        }
        width: parent.width - 2 * Theme.paddingMedium
        horizontalAlignment: Text.AlignHCenter
        visible: AppController.coverSteps && cover.summary.hasSteps === true
        text: cover.summary.hasSteps
              ? Math.round(cover.summary.steps) + " " + qsTr("steps") : ""
        color: Theme.secondaryHighlightColor
        font.pixelSize: Theme.fontSizeExtraSmall
    }

    // What the button does is a setting - the five things worth doing from
    // the cover are not interchangeable, and which one matters depends on
    // how the watch is used. See AppController::coverAction().
    CoverActionList {
        id: syncAction
        // Enabled when the chosen action has something to work with: the
        // watch for the two reads, an account for the two uploads, either
        // for "all". And never while something is already running.
        enabled: !AppController.workoutSyncInProgress
                 && !AppController.healthSyncInProgress
                 && !AppController.uploadInProgress
                 && !Endurain.uploading
                 && (AppController.coverAction === "all"
                     ? (AppController.watchPaired || AppController.cloudSignedIn
                        || Endurain.signedIn)
                     : (AppController.coverAction === "uploadWorkouts"
                        || AppController.coverAction === "uploadHealth"
                        ? AppController.cloudSignedIn
                        : AppController.watchPaired))

        CoverAction {
            iconSource: "image://theme/icon-cover-sync"
            onTriggered: AppController.runCoverAction()
        }
    }
}
