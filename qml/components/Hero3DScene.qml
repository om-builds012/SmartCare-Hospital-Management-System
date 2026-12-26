import QtQuick
import QtQuick3D
import SmartCare

/**
 * Interactive Qt Quick 3D medical emblem for the SmartCare welcome/login screen.
 * Built with Qt Quick 3D built-in primitives (zero external .glb asset required).
 * Loaded only when SMARTCARE_HAS_QUICK3D == 1.
 */
Item {
    id: root
    property real hoverTiltX: 0.0
    property real hoverTiltY: 0.0

    View3D {
        id: view3D
        anchors.fill: parent
        environment: SceneEnvironment {
            backgroundMode: SceneEnvironment.Transparent
            antialiasingMode: SceneEnvironment.MSAA
            antialiasingQuality: SceneEnvironment.High
        }

        PerspectiveCamera {
            position: Qt.vector3d(0, 0, 520)
            fieldOfView: 42
        }

        DirectionalLight {
            eulerRotation.x: -32
            eulerRotation.y: -28
            color: "#E6FFFA"
            brightness: 1.5
        }

        DirectionalLight {
            eulerRotation.x: 24
            eulerRotation.y: 135
            color: "#2DD4BF"
            brightness: 0.9
        }

        PointLight {
            position: Qt.vector3d(0, 40, 260)
            color: "#CCFBF1"
            brightness: 2.2
        }

        // Main rotating medical emblem group
        Node {
            id: emblemGroup
            eulerRotation.x: root.hoverTiltY * 14
            eulerRotation.y: root.hoverTiltX * 18

            // Core glassmorphic translucent sphere
            Model {
                source: "#Sphere"
                scale: Qt.vector3d(1.65, 1.65, 1.65)
                materials: PrincipledMaterial {
                    baseColor: "#164E63"
                    metalness: 0.25
                    roughness: 0.22
                    opacity: 0.36
                    alphaMode: PrincipledMaterial.Blend
                }
            }

            // 3D Medical Cross (vertical bar + horizontal bar)
            Node {
                id: crossNode

                Model {
                    source: "#Cube"
                    scale: Qt.vector3d(0.42, 1.26, 0.34)
                    materials: PrincipledMaterial {
                        baseColor: "#99F6E4"
                        emissiveFactor: Qt.vector3d(0.04, 0.26, 0.24)
                        metalness: 0.35
                        roughness: 0.18
                    }
                }

                Model {
                    source: "#Cube"
                    scale: Qt.vector3d(1.26, 0.42, 0.34)
                    materials: PrincipledMaterial {
                        baseColor: "#CCFBF1"
                        emissiveFactor: Qt.vector3d(0.04, 0.26, 0.24)
                        metalness: 0.35
                        roughness: 0.18
                    }
                }

                NumberAnimation on eulerRotation.y {
                    from: 0
                    to: 360
                    duration: 18000
                    loops: Animation.Infinite
                    running: root.visible
                }
            }

            // Orbital Ring 1
            Node {
                eulerRotation.x: 68
                eulerRotation.z: -24

                Model {
                    source: "#Torus"
                    scale: Qt.vector3d(2.35, 2.35, 0.18)
                    materials: PrincipledMaterial {
                        baseColor: "#2DD4BF"
                        emissiveFactor: Qt.vector3d(0.05, 0.28, 0.25)
                        metalness: 0.65
                        roughness: 0.22
                    }
                }

                Model {
                    source: "#Sphere"
                    position: Qt.vector3d(118, 0, 0)
                    scale: Qt.vector3d(0.18, 0.18, 0.18)
                    materials: PrincipledMaterial {
                        baseColor: "#FFFFFF"
                        emissiveFactor: Qt.vector3d(0.35, 0.85, 0.78)
                    }
                }

                NumberAnimation on eulerRotation.y {
                    from: 0
                    to: 360
                    duration: 12000
                    loops: Animation.Infinite
                    running: root.visible
                }
            }

            // Orbital Ring 2
            Node {
                eulerRotation.x: 112
                eulerRotation.z: 36

                Model {
                    source: "#Torus"
                    scale: Qt.vector3d(2.05, 2.05, 0.14)
                    materials: PrincipledMaterial {
                        baseColor: "#CCFBF1"
                        metalness: 0.45
                        roughness: 0.3
                        opacity: 0.72
                        alphaMode: PrincipledMaterial.Blend
                    }
                }

                NumberAnimation on eulerRotation.y {
                    from: 360
                    to: 0
                    duration: 15000
                    loops: Animation.Infinite
                    running: root.visible
                }
            }

            SequentialAnimation on y {
                loops: Animation.Infinite
                running: root.visible
                NumberAnimation { to: 10; duration: 2800; easing.type: Easing.InOutSine }
                NumberAnimation { to: -10; duration: 2800; easing.type: Easing.InOutSine }
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onPositionChanged: function(mouse) {
            if (width > 0 && height > 0) {
                root.hoverTiltX = (mouse.x / width) - 0.5
                root.hoverTiltY = (mouse.y / height) - 0.5
            }
        }
        onExited: {
            root.hoverTiltX = 0
            root.hoverTiltY = 0
        }
    }
}
