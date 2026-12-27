import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

ColumnLayout {
    id: page

    property var configDialog
    property var wallpaperConfiguration: wallpaper.configuration
    property var parentLayout

    property string cfg_Source
    property string cfg_SourceDefault
    property list<string> cfg_Items: []
    property list<string> cfg_ItemsDefault: []
    property string cfg_Scaling
    property string cfg_ScalingDefault
    property bool cfg_Mute
    property bool cfg_MuteDefault
    property int cfg_Volume
    property int cfg_VolumeDefault
    property bool cfg_Fade
    property bool cfg_FadeDefault
    property bool cfg_LoopCrossfade
    property bool cfg_LoopCrossfadeDefault
    property int cfg_Fps
    property int cfg_FpsDefault
    property string cfg_Assets
    property string cfg_AssetsDefault

    signal configurationChanged()

    readonly property string domain: "plasma_wallpaper_org.linuxwallpaperengine.kde"
    readonly property string helper: "linux-wallpaperengine-plasma"
    readonly property var imageSuffixes: ["png", "jpg", "jpeg", "jfif", "bmp"]

    spacing: Kirigami.Units.largeSpacing

    function saveConfig() {
    }

    function isImage(url) {
        return imageSuffixes.indexOf(String(url).split(".").pop().toLowerCase()) !== -1;
    }

    function fileName(url) {
        const parts = String(url).replace(/\/+$/, "").split("/");
        return decodeURIComponent(parts[parts.length - 1]);
    }

    function addItems(urls) {
        const items = [];
        for (const item of cfg_Items) {
            items.push(item);
        }
        for (const url of urls) {
            const text = String(url);
            if (items.indexOf(text) === -1) {
                items.push(text);
            }
        }
        cfg_Items = items;
        if (urls.length > 0) {
            cfg_Source = String(urls[urls.length - 1]);
        }
        configurationChanged();
    }

    function removeItem(url) {
        const items = [];
        for (const item of cfg_Items) {
            if (item !== url) {
                items.push(item);
            }
        }
        cfg_Items = items;
        if (cfg_Source === url) {
            cfg_Source = items.length > 0 ? items[0] : "";
        }
        configurationChanged();
    }

    Kirigami.FormLayout {
        Layout.fillWidth: true

        Component.onCompleted: {
            if (typeof appearanceRoot !== "undefined") {
                twinFormLayouts.push(appearanceRoot.parentLayout);
            }
        }

        QQC2.ComboBox {
            Kirigami.FormData.label: i18nd(page.domain, "Positioning:")
            textRole: "text"
            valueRole: "value"
            model: [
                { text: i18nd(page.domain, "Default"), value: "default" },
                { text: i18nd(page.domain, "Scaled and cropped"), value: "fill" },
                { text: i18nd(page.domain, "Scaled"), value: "fit" },
                { text: i18nd(page.domain, "Stretched"), value: "stretch" },
                { text: i18nd(page.domain, "Centered"), value: "center" }
            ]
            currentIndex: Math.max(0, indexOfValue(page.cfg_Scaling))
            onActivated: {
                page.cfg_Scaling = currentValue;
                page.configurationChanged();
            }
        }

        QQC2.CheckBox {
            Kirigami.FormData.label: i18nd(page.domain, "Audio:")
            text: i18nd(page.domain, "Mute")
            checked: page.cfg_Mute
            onToggled: {
                page.cfg_Mute = checked;
                page.configurationChanged();
            }
        }

        RowLayout {
            Kirigami.FormData.label: i18nd(page.domain, "Volume:")
            enabled: !page.cfg_Mute

            QQC2.Slider {
                from: 0
                to: 100
                stepSize: 1
                value: page.cfg_Volume
                onMoved: {
                    page.cfg_Volume = Math.round(value);
                    page.configurationChanged();
                }
            }

            QQC2.Label {
                text: page.cfg_Volume + "%"
            }
        }

        QQC2.CheckBox {
            text: i18nd(page.domain, "Use the fade effect")
            enabled: !page.cfg_Mute
            checked: page.cfg_Fade
            onToggled: {
                page.cfg_Fade = checked;
                page.configurationChanged();
            }
        }

        QQC2.CheckBox {
            text: i18nd(page.domain, "Crossfade at the loop point")
            checked: page.cfg_LoopCrossfade
            onToggled: {
                page.cfg_LoopCrossfade = checked;
                page.configurationChanged();
            }
        }

        QQC2.SpinBox {
            Kirigami.FormData.label: i18nd(page.domain, "Frame rate limit (0 for none):")
            from: 0
            to: 240
            value: page.cfg_Fps
            onValueModified: {
                page.cfg_Fps = value;
                page.configurationChanged();
            }
        }

        RowLayout {
            Kirigami.FormData.label: i18nd(page.domain, "Assets folder:")

            QQC2.TextField {
                Layout.preferredWidth: Kirigami.Units.gridUnit * 18
                placeholderText: i18nd(page.domain, "Wallpaper Engine's assets folder (automatic)")
                text: page.cfg_Assets
                onTextEdited: {
                    page.cfg_Assets = text;
                    page.configurationChanged();
                }
            }

            QQC2.Button {
                icon.name: "folder-open"
                onClicked: assetsDialog.open()
            }
        }
    }

    RowLayout {
        Layout.alignment: Qt.AlignHCenter

        QQC2.Button {
            icon.name: "list-add"
            text: i18nd(page.domain, "Add Image or Video…")
            onClicked: fileDialog.open()
        }

        QQC2.Button {
            icon.name: "folder-add"
            text: i18nd(page.domain, "Add Wallpaper Engine Folder…")
            onClicked: folderDialog.open()
        }
    }

    GridView {
        id: grid
        Layout.fillWidth: true
        Layout.preferredHeight: Math.max(contentHeight, Kirigami.Units.gridUnit * 8)
        interactive: false
        cellWidth: Kirigami.Units.gridUnit * 10
        cellHeight: Kirigami.Units.gridUnit * 8
        model: page.cfg_Items

        delegate: QQC2.ItemDelegate {
            id: cell

            required property var modelData

            width: grid.cellWidth - Kirigami.Units.smallSpacing
            height: grid.cellHeight - Kirigami.Units.smallSpacing
            highlighted: page.cfg_Source === modelData
            onClicked: {
                page.cfg_Source = modelData;
                page.configurationChanged();
            }

            contentItem: ColumnLayout {
                spacing: Kirigami.Units.smallSpacing

                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    Thumbnail {
                        anchors.fill: parent
                        helper: page.helper
                        target: cell.modelData
                        isImage: page.isImage(cell.modelData)
                    }

                    QQC2.ToolButton {
                        anchors.top: parent.top
                        anchors.right: parent.right
                        icon.name: "edit-delete"
                        onClicked: page.removeItem(cell.modelData)
                    }
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    text: page.fileName(cell.modelData)
                    elide: Text.ElideMiddle
                    horizontalAlignment: Text.AlignHCenter
                }
            }
        }
    }

    FileDialog {
        id: fileDialog
        title: i18nd(page.domain, "Choose Images or Videos")
        fileMode: FileDialog.OpenFiles
        nameFilters: [
            i18nd(page.domain, "Images and videos (*.png *.jpg *.jpeg *.jfif *.bmp *.gif *.mp4 *.mkv *.webm *.mov *.avi *.m4v *.wmv *.html)")
        ]
        onAccepted: page.addItems(selectedFiles)
    }

    FolderDialog {
        id: assetsDialog
        title: i18nd(page.domain, "Choose Wallpaper Engine's Assets Folder")
        onAccepted: {
            page.cfg_Assets = String(selectedFolder).replace(/^file:\/\//, "");
            page.configurationChanged();
        }
    }

    FolderDialog {
        id: folderDialog
        title: i18nd(page.domain, "Choose a Wallpaper Engine Project Folder")
        onAccepted: page.addItems([selectedFolder])
    }
}
