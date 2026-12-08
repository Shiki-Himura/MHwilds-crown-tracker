#ifndef DASHBOARDTHEME_H
#define DASHBOARDTHEME_H

#include <QColor>
#include <QString>

namespace DashboardTheme {
QString styleSheet(bool dark);
QColor accentColor(bool dark);
}

#endif
