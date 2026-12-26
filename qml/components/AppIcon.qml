import QtQuick

/**
 * Lightweight vector icon renderer using QML Canvas.
 * Keeps Phase 1 crisp at any DPI with zero external icon font or PNG dependencies.
 */
Canvas {
    id: root
    property string name: "dashboard"
    property color color: "#0D9488"
    property real strokeWidth: 1.8

    implicitWidth: 20
    implicitHeight: 20
    antialiasing: true

    onNameChanged: requestPaint()
    onColorChanged: requestPaint()
    onStrokeWidthChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()

    onPaint: {
        var ctx = getContext("2d")
        ctx.reset()
        var s = Math.min(width, height)
        if (s <= 0) return

        ctx.scale(s / 24.0, s / 24.0)
        ctx.strokeStyle = root.color.toString()
        ctx.fillStyle = root.color.toString()
        ctx.lineWidth = root.strokeWidth
        ctx.lineCap = "round"
        ctx.lineJoin = "round"

        switch (root.name) {
        case "logo":
            // Medical cross inside rounded frame
            ctx.beginPath()
            ctx.roundedRect(2, 2, 20, 20, 5, 5)
            ctx.fill()
            ctx.fillStyle = "#FFFFFF"
            ctx.beginPath()
            ctx.roundedRect(10, 5.5, 4, 13, 1.2, 1.2)
            ctx.fill()
            ctx.beginPath()
            ctx.roundedRect(5.5, 10, 13, 4, 1.2, 1.2)
            ctx.fill()
            break

        case "dashboard":
            ctx.strokeRect(3.5, 3.5, 7, 7)
            ctx.strokeRect(13.5, 3.5, 7, 4.5)
            ctx.strokeRect(13.5, 11, 7, 9.5)
            ctx.strokeRect(3.5, 13.5, 7, 7)
            break

        case "patients":
            ctx.beginPath()
            ctx.arc(9, 8.5, 3.2, 0, Math.PI * 2)
            ctx.stroke()
            ctx.beginPath()
            ctx.arc(9, 19.5, 5.2, Math.PI, Math.PI * 2, false)
            ctx.stroke()
            ctx.beginPath()
            ctx.arc(16.5, 9.5, 2.4, 0, Math.PI * 2)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(15.5, 14.5)
            ctx.quadraticCurveTo(20, 14.5, 20.5, 19)
            ctx.stroke()
            break

        case "doctors":
            // Stethoscope
            ctx.beginPath()
            ctx.moveTo(6, 4.5)
            ctx.lineTo(6, 9)
            ctx.arc(9, 9, 3, Math.PI, 0, true)
            ctx.lineTo(12, 4.5)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(9, 12)
            ctx.lineTo(9, 15.5)
            ctx.arc(13, 15.5, 4, Math.PI, 0, true)
            ctx.lineTo(17, 13)
            ctx.stroke()
            ctx.beginPath()
            ctx.arc(17, 11, 2, 0, Math.PI * 2)
            ctx.stroke()
            break

        case "appointments":
            ctx.beginPath()
            ctx.roundedRect(3.5, 5, 17, 15.5, 2.5, 2.5)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(3.5, 9.5)
            ctx.lineTo(20.5, 9.5)
            ctx.moveTo(8, 3)
            ctx.lineTo(8, 6.5)
            ctx.moveTo(16, 3)
            ctx.lineTo(16, 6.5)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(8.5, 14.5)
            ctx.lineTo(11, 17)
            ctx.lineTo(15.5, 12.5)
            ctx.stroke()
            break

        case "departments":
            ctx.beginPath()
            ctx.roundedRect(4, 3.5, 16, 17, 2, 2)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(9.5, 8)
            ctx.lineTo(14.5, 8)
            ctx.moveTo(12, 5.5)
            ctx.lineTo(12, 10.5)
            ctx.moveTo(8, 14)
            ctx.lineTo(10, 14)
            ctx.moveTo(14, 14)
            ctx.lineTo(16, 14)
            ctx.moveTo(10.5, 20.5)
            ctx.lineTo(10.5, 17)
            ctx.lineTo(13.5, 17)
            ctx.lineTo(13.5, 20.5)
            ctx.stroke()
            break

        case "opd":
            ctx.beginPath()
            ctx.moveTo(3, 12.5)
            ctx.lineTo(7, 12.5)
            ctx.lineTo(9.5, 6.5)
            ctx.lineTo(13.5, 18)
            ctx.lineTo(16.5, 10.5)
            ctx.lineTo(18.5, 12.5)
            ctx.lineTo(21, 12.5)
            ctx.stroke()
            break

        case "ipd":
            ctx.beginPath()
            ctx.moveTo(3.5, 18)
            ctx.lineTo(3.5, 8)
            ctx.moveTo(3.5, 14)
            ctx.lineTo(20.5, 14)
            ctx.lineTo(20.5, 18)
            ctx.moveTo(6, 11.5)
            ctx.lineTo(10, 11.5)
            ctx.moveTo(12, 11)
            ctx.lineTo(19, 11)
            ctx.arc(19, 12.5, 1.5, -Math.PI/2, Math.PI/2)
            ctx.stroke()
            break

        case "emergency":
            ctx.beginPath()
            ctx.moveTo(12, 3.5)
            ctx.lineTo(21, 19.5)
            ctx.lineTo(3, 19.5)
            ctx.closePath()
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(12, 9.5)
            ctx.lineTo(12, 14)
            ctx.stroke()
            ctx.beginPath()
            ctx.arc(12, 16.8, 0.9, 0, Math.PI * 2)
            ctx.fill()
            break

        case "laboratory":
            ctx.beginPath()
            ctx.moveTo(9, 4)
            ctx.lineTo(15, 4)
            ctx.moveTo(10, 4)
            ctx.lineTo(10, 9.5)
            ctx.lineTo(5, 18.5)
            ctx.quadraticCurveTo(4.2, 20, 6, 20)
            ctx.lineTo(18, 20)
            ctx.quadraticCurveTo(19.8, 20, 19, 18.5)
            ctx.lineTo(14, 9.5)
            ctx.lineTo(14, 4)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(7.5, 15.5)
            ctx.lineTo(16.5, 15.5)
            ctx.stroke()
            break

        case "pharmacy":
            ctx.beginPath()
            ctx.roundedRect(4.5, 8.5, 15, 7, 3.5, 3.5)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(12, 8.5)
            ctx.lineTo(12, 15.5)
            ctx.stroke()
            break

        case "beds":
            ctx.beginPath()
            ctx.roundedRect(3, 6, 18, 12, 2, 2)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(3, 12)
            ctx.lineTo(21, 12)
            ctx.moveTo(12, 6)
            ctx.lineTo(12, 18)
            ctx.stroke()
            break

        case "billing":
            ctx.beginPath()
            ctx.roundedRect(5, 3.5, 14, 17, 2, 2)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(8.5, 8.5)
            ctx.lineTo(15.5, 8.5)
            ctx.moveTo(8.5, 12.5)
            ctx.lineTo(15.5, 12.5)
            ctx.moveTo(8.5, 16.5)
            ctx.lineTo(12.5, 16.5)
            ctx.stroke()
            break

        case "staff":
            ctx.beginPath()
            ctx.roundedRect(4, 5, 16, 14, 2, 2)
            ctx.stroke()
            ctx.beginPath()
            ctx.arc(9.5, 11, 2.1, 0, Math.PI * 2)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(6.5, 16.5)
            ctx.quadraticCurveTo(9.5, 13.8, 12.5, 16.5)
            ctx.moveTo(14.5, 10)
            ctx.lineTo(17.5, 10)
            ctx.moveTo(14.5, 13.5)
            ctx.lineTo(17.5, 13.5)
            ctx.stroke()
            break

        case "reports":
            ctx.beginPath()
            ctx.moveTo(4, 19.5)
            ctx.lineTo(20, 19.5)
            ctx.moveTo(7, 19.5)
            ctx.lineTo(7, 13)
            ctx.moveTo(12, 19.5)
            ctx.lineTo(12, 7.5)
            ctx.moveTo(17, 19.5)
            ctx.lineTo(17, 10.5)
            ctx.stroke()
            break

        case "bell":
            ctx.beginPath()
            ctx.moveTo(6, 16.5)
            ctx.lineTo(18, 16.5)
            ctx.lineTo(16.5, 14)
            ctx.lineTo(16.5, 10)
            ctx.arc(12, 10, 4.5, 0, Math.PI, true)
            ctx.lineTo(7.5, 14)
            ctx.closePath()
            ctx.stroke()
            ctx.beginPath()
            ctx.arc(12, 18.8, 1.5, 0, Math.PI, false)
            ctx.stroke()
            break

        case "chevronDown":
            ctx.beginPath()
            ctx.moveTo(6.5, 9.5)
            ctx.lineTo(12, 15)
            ctx.lineTo(17.5, 9.5)
            ctx.stroke()
            break

        case "search":
            ctx.beginPath()
            ctx.arc(10.5, 10.5, 5.5, 0, Math.PI * 2)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(14.8, 14.8)
            ctx.lineTo(19.5, 19.5)
            ctx.stroke()
            break

        case "logout":
            ctx.beginPath()
            ctx.moveTo(10, 4.5)
            ctx.lineTo(5, 4.5)
            ctx.lineTo(5, 19.5)
            ctx.lineTo(10, 19.5)
            ctx.moveTo(15, 8.5)
            ctx.lineTo(19, 12)
            ctx.lineTo(15, 15.5)
            ctx.moveTo(10, 12)
            ctx.lineTo(19, 12)
            ctx.stroke()
            break

        case "database":
            ctx.beginPath()
            ctx.ellipse(5, 5, 14, 4.5)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(5, 7.3)
            ctx.lineTo(5, 16.7)
            ctx.moveTo(19, 7.3)
            ctx.lineTo(19, 16.7)
            ctx.stroke()
            ctx.beginPath()
            ctx.ellipse(5, 10, 14, 4.5)
            ctx.stroke()
            ctx.beginPath()
            ctx.ellipse(5, 14.8, 14, 4.5)
            ctx.stroke()
            break

        case "check":
            ctx.beginPath()
            ctx.moveTo(5, 12.5)
            ctx.lineTo(9.8, 17.2)
            ctx.lineTo(19, 7.5)
            ctx.stroke()
            break

        case "arrowLeft":
            ctx.beginPath()
            ctx.moveTo(19, 12)
            ctx.lineTo(5.5, 12)
            ctx.moveTo(10.5, 6.5)
            ctx.lineTo(5, 12)
            ctx.lineTo(10.5, 17.5)
            ctx.stroke()
            break

        case "lock":
            ctx.beginPath()
            ctx.roundedRect(5.5, 11, 13, 9, 2, 2)
            ctx.stroke()
            ctx.beginPath()
            ctx.arc(12, 11, 3.8, Math.PI, 0, false)
            ctx.stroke()
            break

        case "mail":
            ctx.beginPath()
            ctx.roundedRect(3.5, 6, 17, 12, 2, 2)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(4, 7)
            ctx.lineTo(12, 13)
            ctx.lineTo(20, 7)
            ctx.stroke()
            break

        case "shield":
            ctx.beginPath()
            ctx.moveTo(12, 3.5)
            ctx.lineTo(19, 6.5)
            ctx.lineTo(19, 12.2)
            ctx.quadraticCurveTo(19, 17.5, 12, 20.5)
            ctx.quadraticCurveTo(5, 17.5, 5, 12.2)
            ctx.lineTo(5, 6.5)
            ctx.closePath()
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(9, 12.2)
            ctx.lineTo(11.2, 14.4)
            ctx.lineTo(15.4, 9.8)
            ctx.stroke()
            break

        default:
            ctx.beginPath()
            ctx.arc(12, 12, 7.5, 0, Math.PI * 2)
            ctx.stroke()
            break
        }
    }
}
