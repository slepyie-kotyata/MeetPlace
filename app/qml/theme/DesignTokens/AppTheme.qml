pragma Singleton
import QtQuick
import "." as Tokens

QtObject {
    id: appTheme

    property bool isDarkMode: false
    readonly property var colors: isDarkMode ? Tokens.Dark_mode.colors : Tokens.Light_mode.colors
}