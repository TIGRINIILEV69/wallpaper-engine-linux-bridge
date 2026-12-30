// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <QString>

namespace Web {
constexpr int maxSize = 32 * 1024 * 1024;
// Return the path to a restricted snapshot, or an empty string on failure.
QString snapshot(const QString &entry, const QString &directory);
} // namespace Web
