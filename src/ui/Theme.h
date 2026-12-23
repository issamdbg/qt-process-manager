#pragma once

#include <QIcon>
#include <QPalette>
#include <QPixmap>
#include <QString>

namespace procpilot::theme {

/** Dark application palette (Fusion style). */
QPalette darkPalette();

/** Application-wide stylesheet; generates small arrow images on first use. */
QString styleSheet();

/** Rounded gradient logo with a pulse line. */
QPixmap logoPixmap(int size = 40);

/** Multi-resolution window / taskbar icon. */
QIcon appIcon();

} // namespace procpilot::theme
