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

#include "lcsc_database.h"

#include <paths.h>

#include <wx/filename.h>
#include <wx/textfile.h>
#include <wx/tokenzr.h>


LCSC_DATABASE& LCSC_DATABASE::Instance()
{
    static LCSC_DATABASE instance;
    return instance;
}


wxString LCSC_DATABASE::makeKey( const wxString& aFootprint, const wxString& aValue )
{
    // Lower-case both parts so matching is case-insensitive (this is applied identically when the
    // table is built and when it is queried).  Use a unit-separator that cannot appear in a
    // footprint id or value so the two parts can't collide (e.g. "AB" + "C" vs "A" + "BC").
    return aFootprint.Lower() + wxT( '\x1f' ) + aValue.Lower();
}


wxString LCSC_DATABASE::resolveFilePath( const wxString& aProjectPath ) const
{
    static const wxString fileName = wxT( "lcsc.csv" );

    if( !aProjectPath.IsEmpty() )
    {
        wxFileName projectFile( aProjectPath, fileName );

        if( projectFile.FileExists() )
            return projectFile.GetFullPath();
    }

    wxFileName userFile( PATHS::GetUserSettingsPath(), fileName );

    if( userFile.FileExists() )
        return userFile.GetFullPath();

    return wxEmptyString;
}


void LCSC_DATABASE::EnsureLoaded( const wxString& aProjectPath )
{
    wxString path = resolveFilePath( aProjectPath );

    if( path.IsEmpty() )
    {
        // No file available: drop any previously cached data so the feature disables itself.
        m_map.clear();
        m_filePath.clear();
        m_modTime = wxDateTime();
        m_loaded = false;
        return;
    }

    wxDateTime modTime = wxFileName( path ).GetModificationTime();

    // Skip the (re)load when nothing has changed since last time.
    if( m_loaded && path == m_filePath && modTime.IsValid() && modTime == m_modTime )
        return;

    load( path );

    m_filePath = path;
    m_modTime = modTime;
    m_loaded = true;
}


void LCSC_DATABASE::load( const wxString& aFilePath )
{
    m_map.clear();

    wxTextFile file( aFilePath );

    if( !file.Open() )
        return;

    for( size_t i = 0; i < file.GetLineCount(); ++i )
    {
        wxString line = file.GetLine( i );
        line.Trim( true ).Trim( false );

        if( line.IsEmpty() || line.StartsWith( wxT( "#" ) ) )
            continue;

        wxStringTokenizer tokenizer( line, wxT( ";" ), wxTOKEN_RET_EMPTY_ALL );

        if( tokenizer.CountTokens() < 3 )
            continue;

        wxString footprint = tokenizer.GetNextToken().Trim( true ).Trim( false );
        wxString value     = tokenizer.GetNextToken().Trim( true ).Trim( false );
        wxString lcsc      = tokenizer.GetNextToken().Trim( true ).Trim( false );

        if( footprint.IsEmpty() || value.IsEmpty() || lcsc.IsEmpty() )
            continue;

        m_map[makeKey( footprint, value )] = lcsc;
    }

    file.Close();
}


wxString LCSC_DATABASE::Lookup( const wxString& aFootprint, const wxString& aValue ) const
{
    auto it = m_map.find( makeKey( aFootprint, aValue ) );

    return it != m_map.end() ? it->second : wxString();
}
