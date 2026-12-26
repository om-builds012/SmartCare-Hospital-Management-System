pragma Singleton
import QtQuick

/**
 * SmartCare Design System (Deep Navy, Medical Teal, Soft Mint, White, Cool Grey)
 * Centralized tokens ensure every page and component stays visually consistent.
 */
QtObject {
    // Brand Palette
    readonly property color navyDeep: "#0B1F3A"
    readonly property color navy: "#102A43"
    readonly property color navyLight: "#163A5F"
    readonly property color navySoft: "#1E4976"

    readonly property color teal: "#0D9488"
    readonly property color tealDark: "#0F766E"
    readonly property color tealBright: "#14B8A6"
    readonly property color tealGlow: "#2DD4BF"

    readonly property color mint: "#CCFBF1"
    readonly property color mintSoft: "#E6FFFA"
    readonly property color mintBorder: "#99F6E4"

    // Neutrals
    readonly property color white: "#FFFFFF"
    readonly property color bgPage: "#F4F7FA"
    readonly property color bgCard: "#FFFFFF"
    readonly property color bgSubtle: "#EEF2F7"
    readonly property color border: "#E2E8F0"
    readonly property color borderStrong: "#CBD5E1"

    // Typography Colors
    readonly property color textPrimary: "#0F172A"
    readonly property color textSecondary: "#334155"
    readonly property color textMuted: "#64748B"
    readonly property color textLight: "#94A3B8"
    readonly property color textOnDark: "#F8FAFC"
    readonly property color textOnDarkMuted: "#CBD5E1"

    // Semantic Status Colors
    readonly property color success: "#10B981"
    readonly property color successBg: "#ECFDF5"
    readonly property color successText: "#065F46"

    readonly property color warning: "#F59E0B"
    readonly property color warningBg: "#FFFBEB"
    readonly property color warningText: "#92400E"

    readonly property color danger: "#EF4444"
    readonly property color dangerBg: "#FEF2F2"
    readonly property color dangerText: "#991B1B"

    readonly property color info: "#3B82F6"
    readonly property color infoBg: "#EFF6FF"
    readonly property color infoText: "#1E40AF"

    // Typography
    readonly property string fontFamily: "Segoe UI"
    readonly property int textXs: 11
    readonly property int textSm: 12
    readonly property int textBase: 13
    readonly property int textMd: 14
    readonly property int textLg: 16
    readonly property int textXl: 20
    readonly property int text2Xl: 26
    readonly property int text3Xl: 32

    // Spacing & Radius
    readonly property int spaceXs: 6
    readonly property int spaceSm: 10
    readonly property int spaceMd: 16
    readonly property int spaceLg: 24
    readonly property int spaceXl: 32

    readonly property int radiusSm: 8
    readonly property int radiusMd: 12
    readonly property int radiusLg: 16
    readonly property int radiusXl: 22
    readonly property int radiusPill: 999

    // Layout Metrics
    readonly property int topNavHeight: 68
    readonly property int contentMaxWidth: 1440

    // Animation Durations (ms)
    readonly property int animFast: 140
    readonly property int animNormal: 220
    readonly property int animSlow: 360
}
