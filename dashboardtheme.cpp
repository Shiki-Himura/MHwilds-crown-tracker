#include "dashboardtheme.h"

namespace {
constexpr auto lightAccentText = "#624521";
constexpr auto darkAccentText = "#ebca82";
}

namespace DashboardTheme {

QColor accentColor(bool dark)
{
    return QColor(dark ? darkAccentText : lightAccentText);
}

// Both themes share widget rules; only the palette tokens differ.
QString styleSheet(bool dark)
{
    auto sheet = QStringLiteral(R"(
    #centralwidget { background: %{canvas}; }
    QFrame#detailsBackdrop { background: rgba(10, 17, 13, 130); }
    QFrame#monsterDetails { background: %{canvas}; border: 1px solid %{trim}; border-radius: 12px; }
    #centralwidget QLabel, QFrame#monsterDetails QLabel {
        color: %{text}; background: transparent; font-size: 14px;
    }
    QLabel#dashboardTitle { font-size: 22px; font-weight: 700; }
    QFrame#monsterDetails QLabel#dashboardTitle { font-size: 22px; }
    QFrame#monsterDetails QLabel#elementWeaknessBadge {
        background: %{surface}; border: 1px solid %{edge}; border-radius: 12px;
    }
    QFrame#monsterDetails QLabel[detailsSection="true"] {
        background: %{surface}; border: 1px solid %{trim}; border-radius: 7px; padding: 9px;
    }
    QFrame#monsterDetails QLabel#monsterHunterRank:focus { border-color: %{focus}; }
    QLabel#dashboardHint, QLabel#emptyResults { color: %{muted}; }
    QLabel#ownedCount { color: %{accentText}; font-size: 17px; font-weight: 700; }
    QLabel#neededCount { color: %{muted}; font-weight: 600; }
    QLabel#monsterName { font-size: 16px; font-weight: 700; }
    QToolButton#monsterArt {
        background: %{art}; color: %{text}; border: 1px solid %{edge};
        border-radius: 8px; font-size: 12px; font-weight: 600;
    }
    QToolButton#monsterArt:hover { background: %{hover}; }
    QToolButton#monsterArt:pressed, QToolButton#monsterArt:focus { border: 2px solid %{focus}; }
    #centralwidget QLabel[crownIndicator="true"] {
        background: %{surface}; border: 1px dashed %{edge}; border-radius: 6px;
    }
    #centralwidget QLabel[crownIndicator="true"][owned="true"] {
        background: %{gold}; border: 1px solid %{goldEdge}; border-radius: 6px;
    }
    QFrame#progressPanel, MonsterCard {
        background: %{surface}; border: 1px solid %{trim}; border-radius: 11px;
    }
    QProgressBar#crownProgress {
        background: %{track}; border: 0; border-radius: 4px; min-height: 8px; max-height: 8px;
    }
    QProgressBar#crownProgress::chunk { background: %{accentText}; border-radius: 4px; }
    QScrollArea#monsterScroll, QWidget#monsterGrid { background: %{canvas}; border: 0; }
    QLineEdit#monsterSearch {
        background: %{surface}; color: %{text}; border: 1px solid %{edge};
        placeholder-text-color: %{muted};
        border-radius: 7px; min-height: 35px; padding: 0 10px; font-size: 14px;
    }
    QPushButton[crownButton="true"], QPushButton[toolbarButton="true"] {
        background: %{button}; color: %{text}; border: 1px solid %{edge};
        border-radius: 7px; font-size: 14px; font-weight: 600; padding: 4px 7px;
    }
    QPushButton[toolbarButton="true"] { padding: 4px 12px; }
    QPushButton[crownButton="true"] { font-size: 13px; padding: 2px 7px; }
    QPushButton[crownButton="true"]:hover, QPushButton[toolbarButton="true"]:hover {
        background: %{hover}; border-color: %{focus};
    }
    QPushButton[crownButton="true"]:checked, QPushButton[toolbarButton="true"]:checked {
        background: %{gold}; color: #292115; border-color: %{goldEdge};
    }
    QPushButton[crownButton="true"]:checked:hover, QPushButton[toolbarButton="true"]:checked:hover {
        background: %{goldHover}; border-color: %{goldEdge};
    }
    QPushButton[crownButton="true"]:pressed, QPushButton[toolbarButton="true"]:pressed {
        border-color: %{focus};
    }
    QPushButton[crownButton="true"]:focus, QPushButton[toolbarButton="true"]:focus,
    QLineEdit#monsterSearch:focus { border: 2px solid %{focus}; }
    QMenuBar, QMenu { background: %{surface}; color: %{text}; }
    QMenuBar::item:selected, QMenu::item:selected { background: %{hover}; }
    QScrollBar:vertical { background: %{track}; width: 12px; margin: 2px; }
    QScrollBar::handle:vertical { background: %{edge}; border-radius: 4px; min-height: 28px; }
    QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
    QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: none; }
)");
    constexpr struct {
        const char *token;
        const char *light;
        const char *dark;
    } colors[] = {
        {"%{canvas}", "#b4b79e", "#1a231e"},
        {"%{surface}", "#d3d2bb", "#26342a"},
        {"%{text}", "#222f25", "#f4ebd6"},
        {"%{muted}", "#404a37", "#d4cdb4"},
        {"%{accentText}", lightAccentText, darkAccentText},
        {"%{art}", "#a5aa8b", "#53604e"},
        {"%{trim}", "#818267", "#59634e"},
        {"%{track}", "#b7b69d", "#151f17"},
        {"%{edge}", "#626748", "#9a9c80"},
        {"%{button}", "#c3c5a7", "#354537"},
        {"%{hover}", "#b9c39f", "#485d48"},
        {"%{gold}", "#c5a466", "#e6c780"},
        {"%{goldHover}", "#d1b47c", "#f3daa0"},
        {"%{goldEdge}", "#745526", "#f1d598"},
        {"%{focus}", "#285441", "#a6dec2"},
    };
    for (const auto &color : colors)
        sheet.replace(QLatin1String(color.token), QLatin1String(dark ? color.dark : color.light));
    return sheet;
}

}
