// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <QImage>

class QWidget;

bool maskPage(const QString &id);
QImage maskedPanel(const QSize &size, QWidget *host = nullptr);
