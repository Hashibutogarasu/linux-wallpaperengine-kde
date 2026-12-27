import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.plasma.plasma5support as P5Support

Item {
    id: root

    property string helper
    property string target
    property bool isImage: false

    readonly property string path: {
        const text = String(target);
        return text.startsWith("file://") ? decodeURIComponent(text.substring(7)) : text;
    }

    Image {
        id: picture
        anchors.fill: parent
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        sourceSize.width: root.width * 2
        source: root.isImage ? root.target : ""
        visible: status === Image.Ready
    }

    Kirigami.Icon {
        anchors.centerIn: parent
        width: Kirigami.Units.iconSizes.huge
        height: width
        visible: !picture.visible
        source: root.path.endsWith("/") || root.path.lastIndexOf(".") < root.path.lastIndexOf("/")
            ? "folder-video" : "video-x-generic"
    }

    P5Support.DataSource {
        id: runner
        engine: "executable"
        connectedSources: []

        onNewData: (sourceName, data) => {
            const output = String(data.stdout).trim();
            if (output !== "") {
                picture.source = "file://" + encodeURI(output);
            }
            disconnectSource(sourceName);
        }
    }

    Component.onCompleted: {
        if (!root.isImage && root.helper !== "") {
            runner.connectSource(root.helper + " thumbnail '" + root.path.replace(/'/g, "'\\''") + "'");
        }
    }
}
