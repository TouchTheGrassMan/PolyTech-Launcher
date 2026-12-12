// SPDX-License-Identifier: GPL-3.0-only
#include "ObsidiumDialog.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWindow>

#include "ui/obsidium/ObsidiumFrame.h"

namespace ObsidiumStyle {


QString rgb(const QColor& c)
{
    return c.name(QColor::HexRgb);
}

QString fontCss(int px)
{
    return QStringLiteral("font-family: \"%1\"; font-size: %2px;").arg(Obsidium::pixelFont(px).family()).arg(px);
}

QString buttonCss()
{
    return QStringLiteral(
               "QPushButton { %1 color: %2; background: #1a1230; border: 2px solid %3; border-radius: 5px; padding: 5px 10px; }"
               "QPushButton:hover { border-color: %4; background: #26183f; color: #ffffff; }"
               "QPushButton:pressed { background: #3a2160; }"
               "QPushButton:disabled { color: #6e6878; border-color: #4a3a30; }")
        .arg(fontCss(TEXT_PX), rgb(Obsidium::TEXT_COLOR), rgb(BRONZE), rgb(Obsidium::ACCENT_COLOR));
}

/// The face of a skin (with the hat layer) for the list.
QPixmap faceOf(const QImage& skin, int size)
{
    if (skin.isNull() || skin.width() < 64 || skin.height() < 16)
        return {};
    QImage face = skin.copy(8, 8, 8, 8).convertToFormat(QImage::Format_ARGB32);
    QPainter p(&face);
    p.drawImage(0, 0, skin.copy(40, 8, 8, 8));
    p.end();
    return QPixmap::fromImage(face.scaled(size, size, Qt::IgnoreAspectRatio, Qt::FastTransformation));
}


QString accentButtonCss()
{
    return QStringLiteral(
               "QPushButton { %1 color: #ffffff; border: 2px solid #e6a8ff; border-radius: 5px; padding: 7px 22px; "
               "background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #b45cf0, stop:1 #6a1fa8); }"
               "QPushButton:hover { border-color: #ffffff; "
               "background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #c97bff, stop:1 #7d2bc2); }"
               "QPushButton:pressed { background: #5a1890; }")
        .arg(fontCss(14));
}

QString lineEditCss()
{
    return QStringLiteral("QLineEdit { %1 color: %2; background: %3; border: 2px solid %4; border-radius: 5px; "
                          "padding: 3px 6px; selection-background-color: %5; }"
                          "QLineEdit:focus { border-color: %5; }")
        .arg(fontCss(TEXT_PX), rgb(Obsidium::TEXT_COLOR), rgb(PANEL_BG), rgb(BRONZE), rgb(Obsidium::ACCENT_COLOR));
}

QString listCss()
{
    return QStringLiteral("QListWidget { %1 color: %2; background: %3; border: 2px solid %4; border-radius: 6px; padding: 3px; "
                          "outline: none; }"
                          "QListWidget::item { border-radius: 5px; padding: 2px; }"
                          "QListWidget::item:selected { background: rgba(214, 120, 255, 45); color: #ffffff; }"
                          "QListWidget::item:hover:!selected { background: rgba(214, 120, 255, 20); }")
        .arg(fontCss(TEXT_PX), rgb(Obsidium::TEXT_COLOR), rgb(PANEL_BG), rgb(BRONZE));
}

QString radioCss()
{
    return QStringLiteral("QRadioButton { %1 color: %2; spacing: 6px; background: transparent; }"
                          "QRadioButton:disabled { color: #6e6878; }"
                          "QRadioButton::indicator { width: 10px; height: 10px; border: 2px solid %3; border-radius: 7px; background: %4; }"
                          "QRadioButton::indicator:checked { background: %5; border-color: %5; }"
                          "QRadioButton::indicator:hover { border-color: %5; }")
        .arg(fontCss(TEXT_PX), rgb(Obsidium::TEXT_COLOR), rgb(BRONZE), rgb(PANEL_BG), rgb(Obsidium::ACCENT_COLOR));
}

QString panelCss(const QString& objectName)
{
    return QStringLiteral("#%1 { background: %2; border: 2px solid %3; border-radius: 6px; }").arg(objectName, rgb(PANEL_BG), rgb(BRONZE));
}

QString hintCss()
{
    return QStringLiteral("QLabel { %1 color: #ffffff; background: rgba(214, 120, 255, 38); "
                          "border: 2px solid %2; border-radius: 6px; padding: 7px 10px; }")
        .arg(fontCss(TEXT_PX), rgb(Obsidium::ACCENT_COLOR));
}

QString labelCss(const QColor& color, int px)
{
    return QStringLiteral("QLabel { color: %1; %2 background: transparent; border: none; }").arg(rgb(color), fontCss(px));
}

QString progressCss()
{
    return QStringLiteral(
               "QLabel { %1 color: %2; background: transparent; }"
               "QProgressBar { %1 color: #ffffff; background: %3; border: 2px solid %4; border-radius: 5px; text-align: center; "
               "min-height: 18px; }"
               "QProgressBar::chunk { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #b45cf0, stop:1 #6a1fa8); "
               "border-radius: 3px; margin: 1px; }"
               "QScrollArea { background: transparent; border: none; }"
               "QScrollArea > QWidget > QWidget { background: transparent; }"
               "QScrollBar:vertical { background: %3; width: 10px; margin: 0; border: none; border-radius: 5px; }"
               "QScrollBar::handle:vertical { background: %4; min-height: 24px; border-radius: 5px; }"
               "QScrollBar::handle:vertical:hover { background: %5; }"
               "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
               "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: none; }")
               .arg(fontCss(TEXT_PX), rgb(Obsidium::TEXT_COLOR), rgb(PANEL_BG), rgb(BRONZE), rgb(Obsidium::ACCENT_COLOR)) +
           buttonCss();
}

QString settingsCss()
{
    // %1 font, %2 text, %3 panel, %4 bronze, %5 accent, %6 window
    QString css = QStringLiteral(R"(
QWidget { %1 color: %2; }
QDialog, QMessageBox { background: %6; }
QLabel, QCheckBox, QRadioButton, QGroupBox, QStackedWidget, QScrollArea { background: transparent; }
QScrollArea { border: none; }
QScrollArea > QWidget#qt_scrollarea_viewport { background: transparent; }
QScrollArea > QWidget > QWidget { background: transparent; }
QLabel:disabled, QCheckBox:disabled, QRadioButton:disabled, QGroupBox:disabled { color: #6e6878; }
QLabel#pageHeader { font-size: 18px; font-weight: normal; color: %2; padding: 2px 0 6px 2px; }

QGroupBox { background: rgba(5, 8, 20, 150); border: 2px solid %4; border-radius: 6px; margin-top: 20px; padding: 8px 6px 6px 6px; }
QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 4px; padding: 0 4px 2px 2px; color: #dba7ff; }

QCheckBox, QRadioButton { spacing: 8px; }
QCheckBox::indicator, QGroupBox::indicator { width: 14px; height: 14px; border: 2px solid %4; border-radius: 3px; background: %3; }
QCheckBox::indicator:hover, QGroupBox::indicator:hover { border-color: %5; }
QCheckBox::indicator:checked, QGroupBox::indicator:checked { background: #7d2bc2; border-color: %5; image: url(:/obsidium/check.png); }
QCheckBox::indicator:indeterminate { background: #3a2160; border-color: %5; }
QCheckBox::indicator:disabled, QGroupBox::indicator:disabled { border-color: #4a3a30; background: #0d0b18; }
QCheckBox::indicator:checked:disabled { background: #3a2a4a; image: url(:/obsidium/check.png); }
QRadioButton::indicator { width: 12px; height: 12px; border: 2px solid %4; border-radius: 8px; background: %3; }
QRadioButton::indicator:hover { border-color: %5; }
QRadioButton::indicator:checked { border-color: %5; background: qradialgradient(cx:0.5, cy:0.5, radius:0.5, fx:0.5, fy:0.5, stop:0 #ffffff, stop:0.38 #ffffff, stop:0.48 %5, stop:1 %5); }
QRadioButton::indicator:disabled { border-color: #4a3a30; background: #0d0b18; }

QPushButton, QToolButton, QCommandLinkButton { color: %2; background: #1a1230; border: 2px solid %4; border-radius: 5px; padding: 5px 12px; }
QPushButton:hover, QToolButton:hover, QCommandLinkButton:hover { border-color: %5; background: #26183f; color: #ffffff; }
QPushButton:pressed, QToolButton:pressed, QCommandLinkButton:pressed, QToolButton:checked { background: #3a2160; }
QPushButton:disabled, QToolButton:disabled, QCommandLinkButton:disabled { color: #6e6878; border-color: #4a3a30; background: #120d20; }
QToolButton::menu-indicator { image: url(:/obsidium/arrow_down.png); subcontrol-position: right center; subcontrol-origin: padding; right: 4px; }
QToolButton[popupMode="1"], QToolButton[popupMode="2"] { padding-right: 20px; }
QToolButton::menu-button { border: none; border-left: 2px solid %4; width: 20px; border-top-right-radius: 4px; border-bottom-right-radius: 4px; }
QToolButton::menu-arrow { image: url(:/obsidium/arrow_down.png); }
QToolButton::menu-arrow:disabled { image: none; }
#obsidiumOk { color: #ffffff; border: 2px solid #e6a8ff; padding: 6px 22px; background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #b45cf0, stop:1 #6a1fa8); }
#obsidiumOk:hover { border-color: #ffffff; background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #c97bff, stop:1 #7d2bc2); }
#obsidiumOk:pressed { background: #5a1890; }
#obsidiumOk:disabled { color: #b9a6c8; border-color: #5a4470; background: #2a1d40; }
QToolButton#obsidiumOk { padding-right: 30px; }
QToolButton#obsidiumOk::menu-button { border-left: 2px solid #e6a8ff; }
QToolBar { background: transparent; border: none; spacing: 4px; padding: 2px 0; }
QToolBar::separator { background: %4; width: 2px; margin: 4px 3px; }
QSplitter::handle { background: transparent; }
QFrame[frameShape="4"] { border: none; background: %4; max-height: 2px; }
QFrame[frameShape="5"] { border: none; background: %4; max-width: 2px; }

QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QTextEdit, QPlainTextEdit, QTextBrowser {
    background: %3; border: 2px solid %4; border-radius: 5px; padding: 3px 6px;
    selection-background-color: #7d2bc2; selection-color: #ffffff; }
QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus, QTextEdit:focus, QPlainTextEdit:focus { border-color: %5; }
QLineEdit:hover, QSpinBox:hover, QDoubleSpinBox:hover, QComboBox:hover { border-color: #b07ad0; }
QLineEdit:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled, QComboBox:disabled, QTextEdit:disabled, QPlainTextEdit:disabled { color: #6e6878; border-color: #3b2a20; background: #0a0b16; }
QSpinBox, QDoubleSpinBox { padding-right: 22px; }
QSpinBox::up-button, QDoubleSpinBox::up-button, QSpinBox::down-button, QDoubleSpinBox::down-button {
    subcontrol-origin: border; width: 18px; border-left: 2px solid %4; background: #1a1230; }
QSpinBox::up-button, QDoubleSpinBox::up-button { subcontrol-position: top right; border-top-right-radius: 4px; }
QSpinBox::down-button, QDoubleSpinBox::down-button { subcontrol-position: bottom right; border-bottom-right-radius: 4px; }
QSpinBox::up-button:hover, QDoubleSpinBox::up-button:hover, QSpinBox::down-button:hover, QDoubleSpinBox::down-button:hover { background: #3a2160; }
QSpinBox::up-arrow, QDoubleSpinBox::up-arrow { image: url(:/obsidium/arrow_up.png); }
QSpinBox::down-arrow, QDoubleSpinBox::down-arrow { image: url(:/obsidium/arrow_down.png); }
QComboBox { padding-right: 24px; }
QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: center right; width: 22px; border: none; }
QComboBox::down-arrow { image: url(:/obsidium/arrow_down.png); }
QComboBox QAbstractItemView { background: %6; border: 2px solid %4; padding: 2px; outline: none; selection-background-color: rgba(214, 120, 255, 70); selection-color: #ffffff; }

QListView, QTreeView, QTableView, QListWidget, QTreeWidget, QTableWidget {
    background: %3; alternate-background-color: #0b0e20; border: 2px solid %4; border-radius: 6px; outline: none; }
QListView::item, QTreeView::item, QTableView::item { padding: 2px; }
QListView::item:hover:!selected, QTreeView::item:hover:!selected, QTableView::item:hover:!selected { background: rgba(214, 120, 255, 22); }
QListView::item:selected, QTreeView::item:selected, QTableView::item:selected { background: rgba(214, 120, 255, 60); color: #ffffff; }
QHeaderView { background: transparent; border: none; }
QHeaderView::section { background: #1a1230; color: %2; border: none; border-right: 1px solid #3b2a20; border-bottom: 2px solid %4; padding: 4px 6px; }
QTableCornerButton::section { background: #1a1230; border: none; }

QListView#pageList { background: %3; border: 2px solid %4; border-radius: 8px; padding: 6px 4px; }
QListView#pageList::item { padding: 4px 10px 4px 4px; border-radius: 5px; margin: 1px 0; border: 2px solid transparent; }
QListView#pageList::item:hover:!selected { background: rgba(214, 120, 255, 25); }
QListView#pageList::item:selected { background: rgba(214, 120, 255, 55); border-color: %5; color: #ffffff; }

QTabWidget::pane { border: 2px solid %4; border-radius: 6px; top: -2px; background: rgba(5, 8, 20, 120); }
QTabBar::tab { background: #1a1230; border: 2px solid %4; border-bottom: none; border-top-left-radius: 5px; border-top-right-radius: 5px; padding: 6px 14px; margin-right: 3px; }
QTabBar::tab:selected { background: #2a1846; border-color: %5; color: #ffffff; }
QTabBar::tab:hover:!selected { background: #26183f; }

QSlider::groove:horizontal { height: 6px; background: %3; border: 2px solid %4; border-radius: 5px; }
QSlider::sub-page:horizontal { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #b45cf0, stop:1 #6a1fa8); border: 2px solid %4; border-radius: 5px; }
QSlider::handle:horizontal { width: 10px; margin: -7px 0; background: %2; border: 2px solid %4; border-radius: 3px; }
QSlider::handle:horizontal:hover { background: #ffffff; border-color: %5; }

QProgressBar { color: #ffffff; background: %3; border: 2px solid %4; border-radius: 5px; text-align: center; min-height: 16px; }
QProgressBar::chunk { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #b45cf0, stop:1 #6a1fa8); border-radius: 3px; margin: 1px; }

QScrollBar:vertical { background: %3; width: 10px; margin: 0; border: none; border-radius: 5px; }
QScrollBar::handle:vertical { background: %4; min-height: 24px; border-radius: 5px; }
QScrollBar:horizontal { background: %3; height: 10px; margin: 0; border: none; border-radius: 5px; }
QScrollBar::handle:horizontal { background: %4; min-width: 24px; border-radius: 5px; }
QScrollBar::handle:hover { background: %5; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: none; }
)");
    return css.arg(fontCss(TEXT_PX), rgb(Obsidium::TEXT_COLOR), rgb(PANEL_BG), rgb(BRONZE), rgb(Obsidium::ACCENT_COLOR), rgb(WINDOW_BG));
}

void paintWindowFrame(QPainter& p, const QRect& rect)
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF r = QRectF(rect).adjusted(2, 2, -2, -2);
    QPainterPath path;
    path.addRoundedRect(r, 10, 10);
    p.fillPath(path, WINDOW_BG);
    // one bright violet border (the fields and buttons inside keep their bronze)
    p.setPen(QPen(QColor(226, 140, 255, 235), 2.5));
    p.drawPath(path);
    p.restore();
}

QString popupCss()
{
    // The tooltip of the game: almost black purple, a border fading from violet to dark violet.
    const QString tooltip = QStringLiteral(
                                "QToolTip { %1 color: #ffffff; background-color: #100010; padding: 3px 5px; border: 2px solid #3c00b0; "
                                "border-top-color: #5000ff; border-bottom-color: #28007f; "
                                "border-left-color: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #5000ff, stop:1 #28007f); "
                                "border-right-color: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #5000ff, stop:1 #28007f); }")
                                .arg(fontCss(TEXT_PX));
    const QString menu = QStringLiteral(
                             "QMenu { %1 color: %2; background-color: %3; border: 2px solid %4; padding: 4px; }"
                             "QMenu::item { padding: 5px 22px 5px 30px; border-radius: 4px; background: transparent; }"
                             "QMenu::item:selected { background-color: rgba(214, 120, 255, 60); color: #ffffff; }"
                             "QMenu::item:disabled { color: #6e6878; }"
                             "QMenu::icon { padding-left: 8px; }"
                             "QMenu::separator { height: 2px; background: #3b2a20; margin: 4px 6px; }"
                             "QMenu::indicator { width: 12px; height: 12px; padding-left: 8px; }")
                             .arg(fontCss(TEXT_PX), rgb(Obsidium::TEXT_COLOR), rgb(WINDOW_BG), rgb(BRONZE));
    return tooltip + menu;
}

}  // namespace ObsidiumStyle

using namespace ObsidiumStyle;

// ---- ObsidiumIconButton -------------------------------------------------------------------

ObsidiumIconButton::ObsidiumIconButton(Icon icon, QWidget* parent) : QAbstractButton(parent), m_icon(icon)
{
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::NoFocus);
    setFixedSize(sizeHint());
    if (icon == Icon::Check)
        setCheckable(true);
}

void ObsidiumIconButton::enterEvent(QEnterEvent* event)
{
    m_hover = true;
    update();
    QAbstractButton::enterEvent(event);
}

void ObsidiumIconButton::leaveEvent(QEvent* event)
{
    m_hover = false;
    update();
    QAbstractButton::leaveEvent(event);
}

void ObsidiumIconButton::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF r = QRectF(rect()).adjusted(1.5, 1.5, -1.5, -1.5);
    const bool on = isEnabled() && (m_hover || isDown());

    // the box
    if (m_icon != Icon::Close && m_icon != Icon::Minimize && m_icon != Icon::Maximize) {
        QPainterPath box;
        box.addRoundedRect(r, 4, 4);
        p.fillPath(box, on ? QColor(38, 24, 63) : QColor(26, 18, 48));
        p.setPen(QPen(on || (m_icon == Icon::Check && isChecked()) ? Obsidium::ACCENT_COLOR : BRONZE, 2));
        p.drawPath(box);
    }

    QColor ink = !isEnabled() ? QColor(90, 84, 96) : on ? QColor(255, 255, 255) : Obsidium::TEXT_COLOR;
    if (m_icon == Icon::Delete && on)
        ink = QColor(255, 120, 120);
    QPen pen(ink, 1.8, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin);
    p.setPen(pen);
    const QPointF c = r.center();
    const qreal s = r.width() * 0.26;

    switch (m_icon) {
        case Icon::Plus:
            p.drawLine(QPointF(c.x() - s, c.y()), QPointF(c.x() + s, c.y()));
            p.drawLine(QPointF(c.x(), c.y() - s), QPointF(c.x(), c.y() + s));
            break;
        case Icon::Close:
            p.drawLine(QPointF(c.x() - s, c.y() - s), QPointF(c.x() + s, c.y() + s));
            p.drawLine(QPointF(c.x() - s, c.y() + s), QPointF(c.x() + s, c.y() - s));
            break;
        case Icon::Check:
            if (isChecked()) {
                p.setPen(QPen(Obsidium::ACCENT_COLOR, 2.2, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
                p.drawPolyline(QPolygonF({ QPointF(c.x() - s, c.y()), QPointF(c.x() - s * 0.3, c.y() + s * 0.75),
                                           QPointF(c.x() + s, c.y() - s * 0.8) }));
            }
            break;
        case Icon::Refresh: {
            // two round arrows
            const QRectF ring(c.x() - s, c.y() - s, 2 * s, 2 * s);
            p.setBrush(Qt::NoBrush);
            p.drawArc(ring, 20 * 16, 140 * 16);
            p.drawArc(ring, 200 * 16, 140 * 16);
            p.setBrush(ink);
            p.setPen(Qt::NoPen);
            const qreal a = s * 0.55;
            // heads at the ends of the arcs (160 and 340 degrees)
            const QPointF h1(c.x() - s * 0.94, c.y() - s * 0.34);
            p.drawPolygon(QPolygonF({ h1 + QPointF(-a, -a * 0.2), h1 + QPointF(a * 0.6, -a * 0.2), h1 + QPointF(-a * 0.2, a * 0.9) }));
            const QPointF h2(c.x() + s * 0.94, c.y() + s * 0.34);
            p.drawPolygon(QPolygonF({ h2 + QPointF(a, a * 0.2), h2 + QPointF(-a * 0.6, a * 0.2), h2 + QPointF(a * 0.2, -a * 0.9) }));
            break;
        }
        case Icon::Minimize:
            p.drawLine(QPointF(c.x() - s, c.y() + s * 0.6), QPointF(c.x() + s, c.y() + s * 0.6));
            break;
        case Icon::Maximize:
            p.setBrush(Qt::NoBrush);
            p.drawRect(QRectF(c.x() - s, c.y() - s, 2 * s, 2 * s));
            p.drawLine(QPointF(c.x() - s, c.y() - s * 0.55), QPointF(c.x() + s, c.y() - s * 0.55));
            break;
        case Icon::Delete: {
            // a bin
            const qreal w = s * 1.5;
            p.drawLine(QPointF(c.x() - s * 1.05, c.y() - s * 0.75), QPointF(c.x() + s * 1.05, c.y() - s * 0.75));
            p.drawLine(QPointF(c.x() - s * 0.35, c.y() - s * 1.05), QPointF(c.x() + s * 0.35, c.y() - s * 1.05));
            p.drawRect(QRectF(c.x() - w / 2, c.y() - s * 0.45, w, s * 1.5));
            p.drawLine(QPointF(c.x(), c.y() - s * 0.2), QPointF(c.x(), c.y() + s * 0.8));
            break;
        }
    }
}

// ---- ObsidiumDialog ----------------------------------------------------------------------

ObsidiumDialog::ObsidiumDialog(QWidget* parent) : QDialog(parent)
{
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setModal(true);

    m_body = new QVBoxLayout(this);
    m_body->setContentsMargins(18, 12, 18, 18);
    m_body->setSpacing(10);

    m_titleRow = new QHBoxLayout();
    m_titleLead = new QSpacerItem(0, 0, QSizePolicy::Fixed, QSizePolicy::Minimum);
    m_titleRow->addSpacerItem(m_titleLead);
    m_title = new QLabel(this);
    m_title->setFont(Obsidium::pixelFont(18));
    m_title->setStyleSheet(QStringLiteral("color: %1;").arg(rgb(Obsidium::TEXT_COLOR)));
    m_titleRow->addWidget(m_title);
    m_titleRow->addStretch(1);
    auto* closeButton = new ObsidiumIconButton(ObsidiumIconButton::Icon::Close, this);
    closeButton->setToolTip(tr("Закрыть"));
    connect(closeButton, &QAbstractButton::clicked, this, &QDialog::reject);
    m_titleRow->addWidget(closeButton);
    m_body->addLayout(m_titleRow);
}

bool ObsidiumDialog::confirm(QWidget* parent, const QString& title, const QString& text, const QString& yes, const QString& no)
{
    ObsidiumDialog dialog(parent);
    dialog.setTitle(title);
    dialog.setFixedWidth(400);
    auto* label = new QLabel(text, &dialog);
    label->setWordWrap(true);
    label->setStyleSheet(labelCss(Obsidium::TEXT_COLOR, TEXT_PX));
    dialog.body()->addWidget(label);
    dialog.body()->addSpacing(4);
    auto* buttons = new QHBoxLayout();
    buttons->addStretch(1);
    auto* noButton = new QPushButton(no, &dialog);
    auto* yesButton = new QPushButton(yes, &dialog);
    for (auto* button : { noButton, yesButton }) {
        button->setStyleSheet(buttonCss());
        button->setCursor(Qt::PointingHandCursor);
        buttons->addWidget(button);
    }
    noButton->setDefault(true);  // Enter keeps things as they are
    if (no.isEmpty()) {
        // only a message: one button that closes it
        noButton->hide();
        yesButton->setDefault(true);
    }
    QObject::connect(noButton, &QPushButton::clicked, &dialog, &QDialog::reject);
    QObject::connect(yesButton, &QPushButton::clicked, &dialog, &QDialog::accept);
    dialog.body()->addLayout(buttons);
    dialog.adjustSize();
    return dialog.exec() == QDialog::Accepted;
}

void ObsidiumDialog::setTitleCentered(bool centered)
{
    // the same room on the left as the close button takes on the right keeps the title in the middle
    const int closeWidth = ObsidiumIconButton(ObsidiumIconButton::Icon::Close).sizeHint().width();
    m_titleLead->changeSize(centered ? closeWidth : 0, 0, QSizePolicy::Fixed, QSizePolicy::Minimum);
    m_titleRow->setStretchFactor(m_title, centered ? 1 : 0);
    m_titleRow->setStretch(2, centered ? 0 : 1);  // the stretch between the title and the close button
    m_title->setAlignment(centered ? Qt::AlignCenter : Qt::AlignLeft | Qt::AlignVCenter);
    m_titleRow->invalidate();
}

void ObsidiumDialog::setTitle(const QString& title)
{
    setWindowTitle(title);
    m_title->setText(title);
}

void ObsidiumDialog::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    paintWindowFrame(p, rect());
}

void ObsidiumDialog::mousePressEvent(QMouseEvent* event)
{
    // no title bar: the window is moved by any free spot
    if (event->button() == Qt::LeftButton && windowHandle()) {
        windowHandle()->startSystemMove();
        event->accept();
        return;
    }
    QDialog::mousePressEvent(event);
}

// ---- ObsidiumWindowChrome ----------------------------------------------------------------

namespace {
/// How far from a window's edge the mouse resizes it.
constexpr int RESIZE_MARGIN = 6;
}  // namespace

ObsidiumWindowChrome::ObsidiumWindowChrome(QWidget* window, bool maximizable) : QObject(window), m_window(window), m_maximizable(maximizable)
{
    window->setWindowFlags(window->windowFlags() | Qt::FramelessWindowHint);
    window->setAttribute(Qt::WA_TranslucentBackground);
    window->setMouseTracking(true);
    window->installEventFilter(this);
}

Qt::Edges ObsidiumWindowChrome::edgesAt(const QPoint& pos) const
{
    Qt::Edges edges;
    if (m_window->isMaximized() || m_window->isFullScreen())
        return edges;
    if (pos.x() < RESIZE_MARGIN)
        edges |= Qt::LeftEdge;
    if (pos.x() >= m_window->width() - RESIZE_MARGIN)
        edges |= Qt::RightEdge;
    if (pos.y() < RESIZE_MARGIN)
        edges |= Qt::TopEdge;
    if (pos.y() >= m_window->height() - RESIZE_MARGIN)
        edges |= Qt::BottomEdge;
    return edges;
}

bool ObsidiumWindowChrome::eventFilter(QObject* watched, QEvent* event)
{
    if (watched != m_window)
        return false;
    switch (event->type()) {
        case QEvent::Paint: {
            // the frame under everything the window holds (the window itself paints nothing over it)
            QPainter p(m_window);
            ObsidiumStyle::paintWindowFrame(p, m_window->rect());
            return false;
        }
        case QEvent::MouseButtonPress: {
            // only presses nothing inside took: on the frame, between the widgets
            auto* mouse = static_cast<QMouseEvent*>(event);
            if (mouse->button() != Qt::LeftButton || !m_window->windowHandle())
                return false;
            const Qt::Edges edges = edgesAt(mouse->position().toPoint());
            if (edges != Qt::Edges())
                m_window->windowHandle()->startSystemResize(edges);
            else
                m_window->windowHandle()->startSystemMove();
            return true;
        }
        case QEvent::MouseButtonDblClick: {
            auto* mouse = static_cast<QMouseEvent*>(event);
            if (m_maximizable && mouse->button() == Qt::LeftButton && mouse->position().y() < 60) {
                m_window->isMaximized() ? m_window->showNormal() : m_window->showMaximized();
                return true;
            }
            return false;
        }
        case QEvent::MouseMove: {
            // the resize cursor over the edges
            const Qt::Edges edges = edgesAt(static_cast<QMouseEvent*>(event)->position().toPoint());
            const bool horizontal = edges.testAnyFlags(Qt::LeftEdge | Qt::RightEdge);
            const bool vertical = edges.testAnyFlags(Qt::TopEdge | Qt::BottomEdge);
            if (horizontal && vertical) {
                const bool backslash = (edges.testFlag(Qt::LeftEdge) && edges.testFlag(Qt::TopEdge)) ||
                                       (edges.testFlag(Qt::RightEdge) && edges.testFlag(Qt::BottomEdge));
                m_window->setCursor(backslash ? Qt::SizeFDiagCursor : Qt::SizeBDiagCursor);
            } else if (horizontal) {
                m_window->setCursor(Qt::SizeHorCursor);
            } else if (vertical) {
                m_window->setCursor(Qt::SizeVerCursor);
            } else {
                m_window->unsetCursor();
            }
            return false;
        }
        default:
            return false;
    }
}
