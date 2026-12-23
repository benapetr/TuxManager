/*
 * Tux Manager - Linux system monitor
 * Copyright (C) 2026 Petr Bena <petr@bena.rocks>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef SYSTEMTHEME_H
#define SYSTEMTHEME_H

//! Desktop theme detection for systems where Qt can't do it on its own
namespace SystemTheme
{
    /// Follow the dark mode and icon theme of GTK based desktops (GNOME, Cinnamon, MATE...).
    /// Must be called after QApplication exists and before the color scheme is loaded.
    void Apply();
}

#endif // SYSTEMTHEME_H
