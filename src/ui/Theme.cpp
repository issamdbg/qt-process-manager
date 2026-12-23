#include "Theme.h"

#include <QColor>
#include <QDir>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPolygonF>
#include <QTemporaryDir>

namespace procpilot::theme {
namespace {

QPixmap makeArrow(const QString &dir, const QString &fileName, bool pointsDown, const QColor &color)
{
    QPixmap pixmap(20, 12);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QPen pen(color, 2.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    QPolygonF line;
    if (pointsDown) {
        line << QPointF(3.0, 2.5) << QPointF(10.0, 9.0) << QPointF(17.0, 2.5);
    } else {
        line << QPointF(3.0, 9.0) << QPointF(10.0, 2.5) << QPointF(17.0, 9.0);
    }
    painter.drawPolyline(line);
    painter.end();
    const QString path = QDir(dir).filePath(fileName);
    pixmap.save(path, "PNG");
    return pixmap;
}

QString iconDirectory()
{
    static QTemporaryDir dir;
    static QString path;
    if (path.isEmpty() && dir.isValid()) {
        path = dir.path();
    }
    return path;
}

} // namespace

QPalette darkPalette()
{
    QPalette p;
    const QColor window(0x0a, 0x0f, 0x1c);
    const QColor base(0x0e, 0x16, 0x28);
    const QColor alternate(0x0f, 0x18, 0x2b);
    const QColor text(0xe6, 0xed, 0xf9);
    const QColor muted(0x84, 0x96, 0xb5);
    const QColor button(0x14, 0x1f, 0x36);
    const QColor highlight(0x1d, 0x3a, 0x6e);

    for (QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
        p.setColor(group, QPalette::Window, window);
        p.setColor(group, QPalette::WindowText, text);
        p.setColor(group, QPalette::Base, base);
        p.setColor(group, QPalette::AlternateBase, alternate);
        p.setColor(group, QPalette::Text, text);
        p.setColor(group, QPalette::Button, button);
        p.setColor(group, QPalette::ButtonText, text);
        p.setColor(group, QPalette::BrightText, QColor(0xff, 0xff, 0xff));
        p.setColor(group, QPalette::Highlight, highlight);
        p.setColor(group, QPalette::HighlightedText, QColor(0xff, 0xff, 0xff));
        p.setColor(group, QPalette::ToolTipBase, QColor(0x11, 0x1a, 0x30));
        p.setColor(group, QPalette::ToolTipText, text);
        p.setColor(group, QPalette::PlaceholderText, QColor(0x60, 0x72, 0x92));
        p.setColor(group, QPalette::Link, QColor(0x38, 0xbd, 0xf8));
        p.setColor(group, QPalette::LinkVisited, QColor(0xa7, 0x8b, 0xfa));
        p.setColor(group, QPalette::Light, QColor(0x2a, 0x3c, 0x60));
        p.setColor(group, QPalette::Midlight, QColor(0x22, 0x31, 0x50));
        p.setColor(group, QPalette::Dark, QColor(0x08, 0x0c, 0x16));
        p.setColor(group, QPalette::Mid, QColor(0x16, 0x22, 0x3a));
        p.setColor(group, QPalette::Shadow, QColor(0x04, 0x07, 0x0e));
    }
    p.setColor(QPalette::Disabled, QPalette::Text, QColor(0x55, 0x63, 0x7f));
    p.setColor(QPalette::Disabled, QPalette::WindowText, QColor(0x55, 0x63, 0x7f));
    p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(0x55, 0x63, 0x7f));
    return p;
}

QString styleSheet()
{
    const QString dir = iconDirectory();
    QString arrow, arrowDown, arrowUp;
    if (!dir.isEmpty()) {
        makeArrow(dir, QStringLiteral("arrow-down.png"), true, QColor(0x8f, 0xa3, 0xc4));
        makeArrow(dir, QStringLiteral("arrow-up.png"), false, QColor(0x8f, 0xa3, 0xc4));
        arrow = QDir(dir).filePath(QStringLiteral("arrow-down.png"));
        arrowDown = arrow;
        arrowUp = QDir(dir).filePath(QStringLiteral("arrow-up.png"));
    }

    QString qss = QStringLiteral(R"QSS(
QWidget {
    color: #e6edf9;
    font-family: "Segoe UI", "Inter", "Noto Sans", "DejaVu Sans", sans-serif;
    font-size: 13px;
}
QMainWindow, QWidget#root, QDialog {
    background-color: #0a0f1c;
}

/* ---------- Menu bar ---------- */
QMenuBar {
    background-color: #0a0f1c;
    color: #a9b8d4;
    border-bottom: 1px solid #16223a;
    padding: 2px 6px;
}
QMenuBar::item {
    background: transparent;
    padding: 5px 10px;
    border-radius: 6px;
}
QMenuBar::item:selected {
    background-color: #16213a;
    color: #f1f5f9;
}
QMenu {
    background-color: #101a2d;
    border: 1px solid #24324f;
    padding: 6px;
}
QMenu::item {
    padding: 6px 26px 6px 12px;
    border-radius: 6px;
    color: #dbe6f7;
}
QMenu::item:selected {
    background-color: #1c2b4a;
    color: #ffffff;
}
QMenu::item:disabled {
    color: #5a6a86;
}
QMenu::separator {
    height: 1px;
    background-color: #1f2d48;
    margin: 5px 8px;
}

/* ---------- Header ---------- */
QFrame#header {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #141f38, stop:0.55 #0f1930, stop:1 #0c1426);
    border: 1px solid #1e2c47;
    border-radius: 14px;
}
QLabel#appTitle {
    font-size: 21px;
    font-weight: 700;
    color: #f8fafc;
}
QLabel#appSubtitle {
    color: #8193b3;
    font-size: 12px;
}
QLabel#demoBadge {
    background-color: #2f2719;
    color: #fbbf24;
    border: 1px solid #6b5523;
    border-radius: 7px;
    padding: 2px 7px;
    font-size: 10px;
    font-weight: 700;
}
QFrame#statChip {
    background-color: #0b1324;
    border: 1px solid #223150;
    border-radius: 10px;
}
QLabel#statKey {
    color: #7c8db0;
    font-size: 10px;
    font-weight: 700;
}
QLabel#statValue {
    color: #e9f0fb;
    font-size: 13px;
    font-weight: 700;
    font-family: "Cascadia Mono", "Consolas", "DejaVu Sans Mono", monospace;
}

/* ---------- Inputs ---------- */
QLineEdit, QComboBox {
    background-color: #0e1729;
    border: 1px solid #24324f;
    border-radius: 9px;
    padding: 8px 12px;
    color: #e6edf9;
    selection-background-color: #2563eb;
    selection-color: #ffffff;
    min-height: 20px;
}
QLineEdit:hover, QComboBox:hover {
    border-color: #31456c;
}
QLineEdit:focus, QComboBox:focus {
    border-color: #38bdf8;
}
QLineEdit#searchEdit {
    padding-left: 12px;
    font-size: 13px;
}
QComboBox {
    padding-right: 28px;
    combobox-popup: 0;
}
QComboBox::drop-down {
    subcontrol-origin: padding;
    subcontrol-position: top right;
    width: 28px;
    border: none;
    background: transparent;
}
QComboBox::down-arrow {
    image: url(@ARROW@);
    width: 10px;
    height: 6px;
}
QComboBox QAbstractItemView {
    background-color: #101a2d;
    border: 1px solid #2a3b5c;
    border-radius: 8px;
    padding: 4px;
    outline: 0;
    selection-background-color: #1c355f;
    selection-color: #ffffff;
}
QComboBox QAbstractItemView::item {
    padding: 6px 10px;
    border-radius: 5px;
    min-height: 22px;
}

/* ---------- Buttons ---------- */
QPushButton {
    background-color: #16213a;
    border: 1px solid #2a3a5e;
    border-radius: 8px;
    padding: 8px 14px;
    color: #dbe6f7;
    font-weight: 600;
    min-height: 18px;
}
QPushButton:hover {
    background-color: #1b2a48;
    border-color: #38507f;
    color: #ffffff;
}
QPushButton:pressed {
    background-color: #111a2e;
}
QPushButton:disabled {
    color: #56657f;
    background-color: #111a2b;
    border-color: #1c2740;
}
QPushButton:focus {
    border-color: #38bdf8;
}
QPushButton#ghostButton {
    background-color: transparent;
    border: 1px solid #263653;
    color: #a9b9d6;
    padding: 7px 12px;
}
QPushButton#ghostButton:hover {
    background-color: #142036;
    border-color: #38507f;
    color: #ffffff;
}
QPushButton#dangerButton {
    background-color: #2a1620;
    border: 1px solid #6b2833;
    color: #fca5a5;
}
QPushButton#dangerButton:hover {
    background-color: #3a1c29;
    border-color: #a13a48;
    color: #fecaca;
}
QPushButton#dangerButton:disabled {
    background-color: #16141f;
    border-color: #2a1c26;
    color: #6b5560;
}
QPushButton#warningButton {
    background-color: #2c2517;
    border: 1px solid #6b5523;
    color: #fcd34d;
}
QPushButton#warningButton:hover {
    background-color: #3a301c;
    border-color: #a17f2f;
    color: #fde68a;
}
QPushButton#warningButton:disabled {
    background-color: #17161a;
    border-color: #2a251c;
    color: #6f6348;
}

/* ---------- Panels ---------- */
QFrame#panel, QFrame#detailsPanel {
    background-color: #0d1526;
    border: 1px solid #1e2c47;
    border-radius: 14px;
}
QSplitter::handle {
    background-color: transparent;
    width: 10px;
}

/* ---------- Process table ---------- */
QTableView#processTable {
    background-color: #0e1628;
    alternate-background-color: #0f182b;
    border: 1px solid #1b2943;
    border-radius: 10px;
    gridline-color: transparent;
    outline: 0;
    selection-background-color: #1d3a6e;
    selection-color: #ffffff;
}
QTableView#processTable::item {
    padding: 0px 8px;
    border: none;
}
QHeaderView {
    background-color: transparent;
    border: none;
}
QHeaderView::section {
    background-color: #111c31;
    color: #8ea2c3;
    border: none;
    border-bottom: 1px solid #1f2e4b;
    padding: 9px 30px 9px 10px;
    font-size: 11px;
    font-weight: 700;
}
QHeaderView::section:hover {
    color: #c7d5ec;
    background-color: #142139;
}
QHeaderView::section:first {
    border-top-left-radius: 10px;
}
QHeaderView::section:last {
    border-top-right-radius: 10px;
}
QHeaderView::down-arrow {
    image: url(@ARROW_DOWN@);
    width: 10px;
    height: 6px;
    subcontrol-position: center right;
    right: 6px;
}
QHeaderView::up-arrow {
    image: url(@ARROW_UP@);
    width: 10px;
    height: 6px;
    subcontrol-position: center right;
    right: 6px;
}

/* ---------- Scroll bars ---------- */
QScrollBar:vertical {
    background: transparent;
    width: 10px;
    margin: 2px;
}
QScrollBar::handle:vertical {
    background-color: #283957;
    border-radius: 4px;
    min-height: 30px;
}
QScrollBar::handle:vertical:hover {
    background-color: #3a5078;
}
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
    height: 0px;
    background: none;
    border: none;
}
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
    background: transparent;
}
QScrollBar:horizontal {
    background: transparent;
    height: 10px;
    margin: 2px;
}
QScrollBar::handle:horizontal {
    background-color: #283957;
    border-radius: 4px;
    min-width: 30px;
}
QScrollBar::handle:horizontal:hover {
    background-color: #3a5078;
}
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
    width: 0px;
    background: none;
    border: none;
}
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {
    background: transparent;
}

/* ---------- Details panel ---------- */
QScrollArea {
    background: transparent;
    border: none;
}
QScrollArea > QWidget > QWidget {
    background: transparent;
}
QWidget#detailsContent {
    background: transparent;
}
QLabel#eyebrow {
    color: #7c8db0;
    font-size: 10px;
    font-weight: 700;
}
QLabel#processName {
    color: #f8fafc;
    font-size: 19px;
    font-weight: 700;
}
QFrame#detailsPanel QPushButton {
    padding: 7px 12px;
}
QLabel#chipPid {
    background-color: #16233c;
    border: 1px solid #2b3d61;
    border-radius: 7px;
    padding: 3px 8px;
    color: #93c5fd;
    font-family: "Cascadia Mono", "Consolas", "DejaVu Sans Mono", monospace;
    font-size: 11px;
    font-weight: 600;
}
QLabel#statusChip {
    background-color: #1a2336;
    border: 1px solid #33415c;
    border-radius: 7px;
    padding: 3px 8px;
    color: #cbd5e1;
    font-size: 10px;
    font-weight: 700;
}
QLabel#statusChip[state="running"] {
    background-color: #102e2a;
    border-color: #1d5a4d;
    color: #6ee7b7;
}
QLabel#statusChip[state="sleeping"] {
    background-color: #182338;
    border-color: #33456a;
    color: #b6c5dd;
}
QLabel#statusChip[state="suspended"] {
    background-color: #2f2719;
    border-color: #6b5523;
    color: #fbbf24;
}
QLabel#statusChip[state="zombie"] {
    background-color: #2c1821;
    border-color: #6e2a38;
    color: #f87171;
}
QLabel#statusChip[state="idle"] {
    background-color: #12283a;
    border-color: #1f4f6e;
    color: #7dd3fc;
}
QLabel#systemChip {
    background-color: #241c36;
    border: 1px solid #4c3a75;
    border-radius: 7px;
    padding: 3px 8px;
    color: #c4b5fd;
    font-size: 10px;
    font-weight: 700;
}
QLabel#sectionHint {
    color: #7c8db0;
    font-size: 11px;
}
QFrame#card {
    background-color: #111b2e;
    border: 1px solid #1c2a43;
    border-radius: 11px;
}
QLabel#cardTitle {
    color: #7f92b3;
    font-size: 10px;
    font-weight: 700;
}
QLabel#metricKey {
    color: #8294b4;
    font-size: 12px;
}
QLabel#metricValue {
    color: #e8effa;
    font-size: 12px;
    font-weight: 600;
}
QLabel#monoValue {
    color: #c7d4ea;
    font-family: "Cascadia Mono", "Consolas", "DejaVu Sans Mono", monospace;
    font-size: 11px;
}
QLabel#noSelectionTitle {
    color: #dbe6f7;
    font-size: 17px;
    font-weight: 700;
}
QLabel#noSelectionText {
    color: #8294b4;
    font-size: 12px;
}
QLabel#emptyIcon {
    background-color: #131e35;
    border: 1px solid #24344f;
    border-radius: 22px;
    color: #5b8fc7;
    font-family: "Cascadia Mono", "Consolas", monospace;
    font-size: 16px;
    font-weight: 700;
}

/* ---------- Status bar ---------- */
QStatusBar {
    background-color: #0a0f1c;
    color: #8b9dbb;
    border-top: 1px solid #16223a;
}
QStatusBar::item {
    border: none;
}
QStatusBar QLabel {
    color: #8b9dbb;
    font-size: 11px;
    padding: 2px 4px;
}
QLabel#statusRight {
    color: #667997;
    font-size: 11px;
    padding-right: 8px;
}

/* ---------- Dialogs ---------- */
QMessageBox {
    background-color: #0f1729;
}
QMessageBox QLabel {
    color: #e2e8f0;
    font-size: 13px;
}
QTextBrowser#infoText {
    background-color: #0f1729;
    border: 1px solid #1e2c47;
    border-radius: 10px;
    padding: 8px;
    color: #cbd5e1;
    font-size: 13px;
}
QToolTip {
    background-color: #111a30;
    color: #e2e8f0;
    border: 1px solid #2a3a5e;
    padding: 5px 8px;
}
)QSS");
    qss.replace(QLatin1String("@ARROW_DOWN@"), arrowDown);
    qss.replace(QLatin1String("@ARROW_UP@"), arrowUp);
    qss.replace(QLatin1String("@ARROW@"), arrow);
    return qss;
}

QPixmap logoPixmap(int size)
{
    if (size <= 0) {
        size = 40;
    }
    QPixmap pixmap(size * 2, size * 2);
    pixmap.setDevicePixelRatio(2.0);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF rect(1.0, 1.0, size - 2.0, size - 2.0);
    const qreal radius = size * 0.27;

    QLinearGradient gradient(rect.topLeft(), rect.bottomRight());
    gradient.setColorAt(0.0, QColor(0x38, 0xbd, 0xf8));
    gradient.setColorAt(0.55, QColor(0x3b, 0x82, 0xf6));
    gradient.setColorAt(1.0, QColor(0x63, 0x66, 0xf1));
    painter.setPen(Qt::NoPen);
    painter.setBrush(gradient);
    painter.drawRoundedRect(rect, radius, radius);

    // Subtle glossy highlight along the top edge.
    QLinearGradient gloss(rect.topLeft(), rect.bottomLeft());
    gloss.setColorAt(0.0, QColor(255, 255, 255, 46));
    gloss.setColorAt(0.45, QColor(255, 255, 255, 0));
    painter.setBrush(gloss);
    painter.drawRoundedRect(rect.adjusted(1.0, 1.0, -1.0, -1.0), radius - 1.0, radius - 1.0);

    const auto px = [size](qreal x) { return x * size; };
    QPolygonF pulse;
    pulse << QPointF(px(0.20), px(0.52))
          << QPointF(px(0.36), px(0.52))
          << QPointF(px(0.45), px(0.27))
          << QPointF(px(0.55), px(0.75))
          << QPointF(px(0.64), px(0.46))
          << QPointF(px(0.80), px(0.46));

    QPen pen(QColor(255, 255, 255, 240), size * 0.078, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    painter.drawPolyline(pulse);
    painter.end();
    return pixmap;
}

QIcon appIcon()
{
    QIcon icon;
    for (int size : {16, 24, 32, 48, 64, 128}) {
        icon.addPixmap(logoPixmap(size));
    }
    return icon;
}

} // namespace procpilot::theme
