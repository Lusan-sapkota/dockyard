import QtQuick

Item {
    id: root

    property string name
    property color color: Theme.text
    property int size: 18

    implicitWidth: size
    implicitHeight: size

    Image {
        anchors.fill: parent
        source: root.name !== "" ? "image://icons/" + root.name + "/" + String(root.color).replace("#", "") : ""
        sourceSize: Qt.size(root.size * 2, root.size * 2)
        fillMode: Image.PreserveAspectFit
    }
}
