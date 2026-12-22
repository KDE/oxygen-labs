import QtQuick

ShaderEffect {
    id: root

    property variant source
    property variant maskSource

    fragmentShader: "opacitymask.frag.qsb"
}
