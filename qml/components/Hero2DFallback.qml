import QtQuick
import SmartCare

/**
 * Polished animated 2D medical emblem fallback.
 * Automatically displayed if Qt Quick 3D is not installed on the build machine.
 * Features pseudo-3D orbital rings, glowing medical cross, floating telemetry nodes,
 * and a live animated ECG pulse line in Deep Navy / Medical Teal / Soft Mint.
 */
Item {
    id: root
    property real phase: 0.0
    property real mouseOffsetX: 0.0
    property real mouseOffsetY: 0.0

    NumberAnimation on phase {
        from: 0
        to: Math.PI * 2
        duration: 14000
        loops: Animation.Infinite
        running: root.visible
    }

    onPhaseChanged: canvas.requestPaint()
    onMouseOffsetXChanged: canvas.requestPaint()
    onMouseOffsetYChanged: canvas.requestPaint()

    Canvas {
        id: canvas
        anchors.fill: parent
        antialiasing: true

        onPaint: {
            var ctx = getContext("2d")
            ctx.reset()
            var w = width
            var h = height
            if (w <= 0 || h <= 0) return

            var cx = w * 0.5 + root.mouseOffsetX * 14
            var cy = h * 0.48 + root.mouseOffsetY * 14
            var r = Math.min(w, h) * 0.30

            // Soft radial ambient glow behind emblem
            var glow = ctx.createRadialGradient(cx, cy, r * 0.1, cx, cy, r * 1.65)
            glow.addColorStop(0.0, "rgba(20, 184, 166, 0.32)")
            glow.addColorStop(0.45, "rgba(13, 148, 136, 0.12)")
            glow.addColorStop(1.0, "rgba(11, 31, 58, 0.0)")
            ctx.fillStyle = glow
            ctx.beginPath()
            ctx.arc(cx, cy, r * 1.65, 0, Math.PI * 2)
            ctx.fill()

            // Faint diagnostic grid arcs
            ctx.strokeStyle = "rgba(153, 246, 228, 0.10)"
            ctx.lineWidth = 1
            for (var g = 1; g <= 3; g++) {
                ctx.beginPath()
                ctx.arc(cx, cy, r * (0.72 + g * 0.28), 0, Math.PI * 2)
                ctx.stroke()
            }

            // Pseudo-3D tilted orbital ring 1
            ctx.save()
            ctx.translate(cx, cy)
            ctx.rotate(-0.42 + Math.sin(root.phase) * 0.08)
            ctx.strokeStyle = "rgba(45, 212, 191, 0.55)"
            ctx.lineWidth = 2.0
            ctx.beginPath()
            ctx.ellipse(-r * 1.18, -r * 0.40, r * 2.36, r * 0.80)
            ctx.stroke()

            // Orbiting node on ring 1
            var a1 = root.phase * 2.0
            var nx1 = Math.cos(a1) * r * 1.18
            var ny1 = Math.sin(a1) * r * 0.40
            ctx.fillStyle = "#CCFBF1"
            ctx.beginPath()
            ctx.arc(nx1, ny1, 5.5, 0, Math.PI * 2)
            ctx.fill()
            ctx.fillStyle = "rgba(45, 212, 191, 0.35)"
            ctx.beginPath()
            ctx.arc(nx1, ny1, 12, 0, Math.PI * 2)
            ctx.fill()
            ctx.restore()

            // Pseudo-3D tilted orbital ring 2
            ctx.save()
            ctx.translate(cx, cy)
            ctx.rotate(0.55 - Math.cos(root.phase) * 0.06)
            ctx.strokeStyle = "rgba(204, 251, 241, 0.35)"
            ctx.lineWidth = 1.6
            ctx.beginPath()
            ctx.ellipse(-r * 1.05, -r * 0.34, r * 2.10, r * 0.68)
            ctx.stroke()

            var a2 = -root.phase * 2.0 + 1.4
            var nx2 = Math.cos(a2) * r * 1.05
            var ny2 = Math.sin(a2) * r * 0.34
            ctx.fillStyle = "#14B8A6"
            ctx.beginPath()
            ctx.arc(nx2, ny2, 4.5, 0, Math.PI * 2)
            ctx.fill()
            ctx.restore()

            // Core glassmorphic sphere
            var bob = Math.sin(root.phase * 2.0) * 6
            var scy = cy + bob

            var sphereGrad = ctx.createRadialGradient(
                cx - r * 0.25, scy - r * 0.28, r * 0.08,
                cx, scy, r * 0.68
            )
            sphereGrad.addColorStop(0.0, "#1E6F7E")
            sphereGrad.addColorStop(0.55, "#103C5E")
            sphereGrad.addColorStop(1.0, "#0B1F3A")

            ctx.fillStyle = sphereGrad
            ctx.beginPath()
            ctx.arc(cx, scy, r * 0.66, 0, Math.PI * 2)
            ctx.fill()

            ctx.strokeStyle = "rgba(153, 246, 228, 0.55)"
            ctx.lineWidth = 1.8
            ctx.stroke()

            // Glossy top-left rim highlight
            ctx.strokeStyle = "rgba(255, 255, 255, 0.25)"
            ctx.lineWidth = 2.4
            ctx.beginPath()
            ctx.arc(cx, scy, r * 0.58, Math.PI * 1.08, Math.PI * 1.62)
            ctx.stroke()

            // Extruded glowing medical cross inside sphere
            var armW = r * 0.24
            var armL = r * 0.68

            // Subtle dark shadow bevel
            ctx.fillStyle = "rgba(0, 0, 0, 0.22)"
            ctx.beginPath()
            ctx.roundedRect(cx - armW / 2 + 2, scy - armL / 2 + 3, armW, armL, 8, 8)
            ctx.fill()
            ctx.beginPath()
            ctx.roundedRect(cx - armL / 2 + 2, scy - armW / 2 + 3, armL, armW, 8, 8)
            ctx.fill()

            // Foreground mint-teal cross
            var crossGrad = ctx.createLinearGradient(cx - armL / 2, scy - armL / 2, cx + armL / 2, scy + armL / 2)
            crossGrad.addColorStop(0.0, "#E6FFFA")
            crossGrad.addColorStop(0.55, "#99F6E4")
            crossGrad.addColorStop(1.0, "#14B8A6")
            ctx.fillStyle = crossGrad
            ctx.beginPath()
            ctx.roundedRect(cx - armW / 2, scy - armL / 2, armW, armL, 8, 8)
            ctx.fill()
            ctx.beginPath()
            ctx.roundedRect(cx - armL / 2, scy - armW / 2, armL, armW, 8, 8)
            ctx.fill()

            // Bottom subtle ECG heartbeat waveform
            var ey = h * 0.80
            var ex0 = w * 0.14
            var ew = w * 0.72
            ctx.strokeStyle = "rgba(45, 212, 191, 0.65)"
            ctx.lineWidth = 2.0
            ctx.lineJoin = "round"
            ctx.lineCap = "round"
            ctx.beginPath()
            var steps = 90
            var scanX = ex0 + ((root.phase / (Math.PI * 2)) * ew)
            for (var i = 0; i <= steps; i++) {
                var t = i / steps
                var x = ex0 + t * ew
                var y = ey
                // Heartbeat spike shape
                var p = (t * 2.0) % 1.0
                if (p > 0.34 && p < 0.39) y -= Math.sin((p - 0.34) / 0.05 * Math.PI) * 8
                else if (p >= 0.43 && p < 0.46) y += ((p - 0.43) / 0.03) * 10
                else if (p >= 0.46 && p < 0.50) y -= Math.sin((p - 0.46) / 0.04 * Math.PI) * 30 - 10
                else if (p >= 0.50 && p < 0.54) y += Math.sin((p - 0.50) / 0.04 * Math.PI) * 14
                else if (p >= 0.60 && p < 0.68) y -= Math.sin((p - 0.60) / 0.08 * Math.PI) * 9

                if (i === 0) ctx.moveTo(x, y)
                else ctx.lineTo(x, y)
            }
            ctx.stroke()

            // Subtle scanning pulse dot along ECG line
            ctx.fillStyle = "#E6FFFA"
            ctx.beginPath()
            ctx.arc(scanX, ey, 3.5, 0, Math.PI * 2)
            ctx.fill()
        }
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onPositionChanged: function(mouse) {
            if (width > 0 && height > 0) {
                root.mouseOffsetX = (mouse.x / width) - 0.5
                root.mouseOffsetY = (mouse.y / height) - 0.5
            }
        }
        onExited: {
            root.mouseOffsetX = 0
            root.mouseOffsetY = 0
        }
    }
}
