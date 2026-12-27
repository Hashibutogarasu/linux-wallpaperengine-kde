import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM

KCM.SimpleKCM {
    id: page

    property string cfg_Source
    property string cfg_SourceDefault
    property var cfg_Items: []
    property var cfg_ItemsDefault: []
    property string cfg_Scaling
    property string cfg_ScalingDefault
    property bool cfg_Mute
    property bool cfg_MuteDefault
    property int cfg_Fps
    property int cfg_FpsDefault
    property int cfg_Volume
    property int cfg_VolumeDefault
    property string cfg_Assets
    property string cfg_AssetsDefault

    readonly property string domain: "plasma_wallpaper_org.linuxwallpaperengine.kde"
    readonly property var imageSuffixes: ["png", "jpg", "jpeg", "jfif", "bmp"]

    function isImage(url) {
        return imageSuffixes.indexOf(String(url).split(".").pop().toLowerCase()) !== -1;
    }

    function fileName(url) {
        const parts = String(url).replace(/\/+$/, "").split("/");
        return decodeURIComponent(parts[parts.length - 1]);
    }

    function addItems(urls) {
        const items = cfg_Items.slice();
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
    }

    function removeItem(url) {
        cfg_Items = cfg_Items.filter(item => item !== url);
        if (cfg_Source === url) {
            cfg_Source = cfg_Items.length > 0 ? cfg_Items[0] : "";
        }
    }

    ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        Kirigami.FormLayout {
            Layout.fillWidth: true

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
                onActivated: page.cfg_Scaling = currentValue
            }

            QQC2.CheckBox {
                Kirigami.FormData.label: i18nd(page.domain, "Audio:")
                text: i18nd(page.domain, "Mute")
                checked: page.cfg_Mute
                onToggled: page.cfg_Mute = checked
            }

            RowLayout {
                Kirigami.FormData.label: i18nd(page.domain, "Volume:")
                enabled: !page.cfg_Mute

                QQC2.Slider {
                    from: 0
                    to: 100
                    stepSize: 1
                    value: page.cfg_Volume
                    onMoved: page.cfg_Volume = Math.round(value)
                }

                QQC2.Label {
                    text: page.cfg_Volume + "%"
                }
            }

            QQC2.SpinBox {
                Kirigami.FormData.label: i18nd(page.domain, "Frame rate limit (0 for none):")
                from: 0
                to: 240
                value: page.cfg_Fps
                onValueModified: page.cfg_Fps = value
            }

            RowLayout {
                Kirigami.FormData.label: i18nd(page.domain, "Assets folder:")

                QQC2.TextField {
                    Layout.preferredWidth: Kirigami.Units.gridUnit * 18
                    placeholderText: i18nd(page.domain, "Wallpaper Engine's assets folder (automatic)")
                    text: page.cfg_Assets
                    onTextEdited: page.cfg_Assets = text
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
                onClicked: page.cfg_Source = modelData

                contentItem: ColumnLayout {
                    spacing: Kirigami.Units.smallSpacing

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        Image {
                            anchors.fill: parent
                            visible: page.isImage(cell.modelData)
                            source: visible ? cell.modelData : ""
                            fillMode: Image.PreserveAspectCrop
                            sourceSize.width: width
                            asynchronous: true
                        }

                        Kirigami.Icon {
                            anchors.centerIn: parent
                            width: Kirigami.Units.iconSizes.huge
                            height: width
                            visible: !page.isImage(cell.modelData)
                            source: cell.modelData.toLowerCase().indexOf(".") === -1 || cell.modelData.endsWith("/")
                                ? "folder-video" : "video-x-generic"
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
        onAccepted: page.cfg_Assets = String(selectedFolder).replace(/^file:\/\//, "")
    }

    FolderDialog {
        id: folderDialog
        title: i18nd(page.domain, "Choose a Wallpaper Engine Project Folder")
        onAccepted: page.addItems([selectedFolder])
    }
}
