import QtQuick
import QtQuick.Window
import org.kde.plasma.plasmoid
import org.kde.plasma.plasma5support as P5Support

WallpaperItem {
    id: root

    readonly property string helper: "linux-wallpaperengine-plasma"

    readonly property string screenName: Screen.name
    readonly property string source: root.configuration.Source
    readonly property string scaling: root.configuration.Scaling
    readonly property bool mute: root.configuration.Mute
    readonly property int fps: root.configuration.Fps
    readonly property string assets: root.configuration.Assets
    readonly property int volume: root.configuration.Volume
    readonly property bool fade: root.configuration.Fade
    readonly property bool loopCrossfade: root.configuration.LoopCrossfade
    readonly property string owner: Date.now().toString(36) + Math.random().toString(36).slice(2)

    function shellQuote(text) {
        return "'" + String(text).replace(/'/g, "'\\''") + "'";
    }

    function localPath(url) {
        const text = String(url);
        return text.startsWith("file://") ? decodeURIComponent(text.substring(7)) : text;
    }

    function apply() {
        if (root.screenName === "") {
            return;
        }
        ensureGuard();
        if (root.source === "") {
            runner.run(root.helper + " stop " + shellQuote(root.screenName) + " " + root.owner);
            return;
        }
        runner.run([
            root.helper, "start",
            shellQuote(root.screenName),
            shellQuote(localPath(root.source)),
            shellQuote(root.scaling),
            root.mute ? "true" : "false",
            String(root.fps),
            shellQuote(localPath(root.assets)),
            String(root.volume),
            root.fade ? "true" : "false",
            root.loopCrossfade ? "true" : "false",
            root.owner
        ].join(" "));
    }

    property bool guardStarted: false

    function ensureGuard() {
        if (root.guardStarted || root.screenName === "") {
            return;
        }
        root.guardStarted = true;
        guardRunner.connectSource(root.helper + " guard " + shellQuote(root.screenName) + " " + root.owner);
    }

    onScreenNameChanged: apply()
    onSourceChanged: apply()
    onScalingChanged: apply()
    onMuteChanged: apply()
    onFpsChanged: apply()
    onAssetsChanged: apply()
    onVolumeChanged: apply()
    onFadeChanged: apply()
    onLoopCrossfadeChanged: apply()

    Component.onCompleted: apply()
    Component.onDestruction: {
        if (root.seeThrough && root.Window.window) {
            root.Window.window.color = "black";
        }
        runner.run(root.helper + " stop " + shellQuote(root.screenName) + " " + root.owner);
    }

    readonly property bool seeThrough: Qt.application.name === "plasmashell" && root.source !== ""

    Binding {
        target: root.Window.window
        property: "color"
        value: "transparent"
        when: root.seeThrough && root.Window.window !== null
    }

    P5Support.DataSource {
        id: runner
        engine: "executable"
        connectedSources: []

        onNewData: (sourceName, data) => disconnectSource(sourceName)

        function run(command) {
            connectSource(command);
        }
    }

    P5Support.DataSource {
        id: guardRunner
        engine: "executable"
        connectedSources: []
    }

    Rectangle {
        anchors.fill: parent
        color: "black"
        visible: !root.seeThrough
    }
}
