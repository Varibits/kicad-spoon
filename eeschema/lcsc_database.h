/*
 * This program source code file is part of KiCad, a free EDA CAD application.
 *
 * Copyright The KiCad Developers, see AUTHORS.txt for contributors.
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation, either version 3 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef LCSC_DATABASE_H
#define LCSC_DATABASE_H

#include <unordered_map>
#include <wx/datetime.h>
#include <wx/string.h>

/**
 * In-memory lookup table mapping a (footprint, value) pair to an LCSC part number.
 *
 * The table is loaded from a semicolon-separated file named @c lcsc.csv with one mapping per
 * line in the form:
 *
 *     <footprint>;<value>;<LCSC code>
 *
 * for example:
 *
 *     Resistor_SMD:R_0805_2012Metric;2k2;C17520
 *
 * The file is searched for first in the current project directory and then in the KiCad user
 * settings directory.  It is parsed at most once and kept in memory so that repeated lookups (the
 * common case while editing many symbols) are instant and never delay opening a dialog.  The file
 * is automatically re-parsed if it changes on disk.
 *
 * This is a process-wide singleton; access it through #Instance().
 */
class LCSC_DATABASE
{
public:
    static LCSC_DATABASE& Instance();

    /**
     * Make sure the in-memory table reflects the current @c lcsc.csv file.
     *
     * Resolves the file relative to @p aProjectPath (falling back to the user settings
     * directory) and (re)loads it only when its path or modification time has changed, so this is
     * cheap to call on every dialog open.
     */
    void EnsureLoaded( const wxString& aProjectPath );

    /**
     * @return the LCSC part number registered for an exact @p aFootprint / @p aValue match, or an
     *         empty string when no such entry exists.
     */
    wxString Lookup( const wxString& aFootprint, const wxString& aValue ) const;

private:
    LCSC_DATABASE() = default;

    static wxString makeKey( const wxString& aFootprint, const wxString& aValue );

    wxString resolveFilePath( const wxString& aProjectPath ) const;
    void     load( const wxString& aFilePath );

    std::unordered_map<wxString, wxString> m_map;
    wxString                               m_filePath;
    wxDateTime                             m_modTime;
    bool                                   m_loaded = false;
};

#endif // LCSC_DATABASE_H
