/*
    SDL - Simple DirectMedia Layer
    Copyright (C) 1997, 1998, 1999, 2000, 2001, 2002  Sam Lantinga

    This library is free software; you can redistribute it and/or
    modify it under the terms of the GNU Library General Public
    License as published by the Free Software Foundation; either
    version 2 of the License, or (at your option) any later version.

    This library is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
    Library General Public License for more details.

    You should have received a copy of the GNU Library General Public
    License along with this library; if not, write to the Free
    Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA

    Sam Lantinga
    slouken@libsdl.org
*/

#ifdef SAVE_RCSID
static char rcsid =
 "@(#) $Id: SDL_syscdrom.c,v 1.3 2003/09/07 17:09:24 gabry Exp $";
#endif

/* AmigaOS CD audio over HD_SCSICMD. LGPL-2.1-or-later. */
#include "SDL_cdrom.h"
#include "SDL_syscdrom.h"
#include "SDL_error.h"
#include <proto/exec.h>
#include <proto/dos.h>
#include <devices/scsidisk.h>
#include <exec/memory.h>
#include <string.h>
#include <stdio.h>

#define TOC_BYTES (4 + 8 * (SDL_MAX_TRACKS + 1))

typedef struct
{
    struct SCSICmd scsi;
    Uint8 cdb[10];
    Uint8 sense[32];
    Uint8 bytes[TOC_BYTES];
} CDTransfer;

static char device[80];
static char label[96];
static ULONG unit;
static struct MsgPort *port;
static struct IOStdReq *request;
static CDTransfer *transfer;
static int references;

// Release the device before freeing its request and reply port.
static void disconnect_drive( void )
{
    if ( transfer )
    {
        FreeMem( transfer, sizeof( *transfer ) );
        transfer = NULL;
    }
    if ( request )
    {
        CloseDevice( (struct IORequest *)request );
        DeleteIORequest( (struct IORequest *)request );
        request = NULL;
    }
    if ( port )
    {
        DeleteMsgPort( port );
        port = NULL;
    }
    references = 0;
}

// Keep command, sense and data buffers accessible to legacy DMA controllers.
static int connect_drive( void )
{
    port = CreateMsgPort( );
    if ( port )
    {
        request = (struct IOStdReq *)CreateIORequest( port, sizeof( *request ) );
        if ( request && OpenDevice( device, unit, (struct IORequest *)request, 0 ) )
        {
            DeleteIORequest( (struct IORequest *)request );
            request = NULL;
        }
    }
    if ( request )
    {
        transfer = AllocMem( sizeof( *transfer ), MEMF_PUBLIC | MEMF_CHIP | MEMF_CLEAR );
    }
    if ( !transfer )
    {
        disconnect_drive( );
        return -1;
    }
    return 0;
}

// Submit one synchronous MMC command. Retry unit attention once after a media change.
static int command( const Uint8 *cdb, int size, int length, int quiet )
{
    if ( !request || port->mp_SigTask != FindTask( NULL ) )
    {
        SDL_SetError( "CD drive must be used by the opening task" );
        return -1;
    }
    for ( int attempt = 0; attempt < 2; ++attempt )
    {
        memset( transfer, 0, sizeof( *transfer ) );
        memcpy( transfer->cdb, cdb, size );
        struct SCSICmd *cmd = &transfer->scsi;
        cmd->scsi_Command = transfer->cdb;
        cmd->scsi_CmdLength = size;
        cmd->scsi_Data = (UWORD *)transfer->bytes;
        cmd->scsi_Length = length;
        cmd->scsi_Flags = SCSIF_AUTOSENSE | SCSIF_READ;
        cmd->scsi_SenseData = transfer->sense;
        cmd->scsi_SenseLength = sizeof( transfer->sense );
        request->io_Command = HD_SCSICMD;
        request->io_Data = cmd;
        request->io_Length = sizeof( *cmd );
        request->io_Offset = 0;
        int error = DoIO( (struct IORequest *)request );
        if ( !error && !cmd->scsi_Status )
        {
            return length ? (int)cmd->scsi_Actual : 0;
        }
        Uint8 *sense = transfer->sense;
        int descriptor = (sense[0] & 0x7f) >= 0x72;
        int key = sense[descriptor ? 1 : 2] & 15;
        int asc = sense[descriptor ? 2 : 12];
        if ( key == 6 && !attempt )
        {
            continue;
        }
        if ( key == 2 && asc == 0x3a && cdb[0] == 0x42 )
        {
            return -2;
        }
        if ( !quiet )
        {
            SDL_SetError( "CD command %02x failed (IO %d, status %d, sense %x/%02x)",
                          cdb[0], error, cmd->scsi_Status, key, asc );
        }
        break;
    }
    return -1;
}

// Only accept connected optical units, including drives with an empty tray.
static int optical_drive( void )
{
    const Uint8 inquiry[6] = { 0x12, 0, 0, 0, 36, 0 };
    return command( inquiry, 6, 36, 1 ) >= 5 && transfer->bytes[0] == 5;
}

// Return the configured Exec device and unit.
static const char *drive_name( int index )
{
    return label;
}

// Share one open device across handles from the same SDL instance.
static int open_drive( int index )
{
    if ( !references && connect_drive( ) < 0 )
    {
        SDL_SetError( "Cannot open %s", label );
        return -1;
    }
    if ( !optical_drive( ) )
    {
        if ( !references )
        {
            disconnect_drive( );
        }
        SDL_SetError( "No CD drive at %s", label );
        return -1;
    }
    ++references;
    return index;
}

// Close the device once the last handle is released.
static void close_drive( SDL_CD *drive )
{
    if ( references && !--references )
    {
        disconnect_drive( );
    }
}

// Decode binary minute, second and frame values, including the two-second pregap.
static int frame_number( const Uint8 *msf )
{
    if ( msf[1] >= 60 || msf[2] >= 75 )
    {
        return -1;
    }
    return (msf[0] * 60 + msf[1]) * 75 + msf[2];
}

// Validate the complete TOC including its lead-out before publishing the count.
static int read_toc( SDL_CD *drive )
{
    const Uint8 toc[10] = { 0x43, 2, 0, 0, 0, 0, 0, TOC_BYTES >> 8, TOC_BYTES & 255, 0 };
    int actual = command( toc, 10, TOC_BYTES, 0 );
    if ( actual < 0 )
    {
        return -1;
    }
    const Uint8 *data = transfer->bytes;
    int count = data[3] - data[2] + 1;
    int needed = 4 + 8 * (count + 1);
    if ( !data[2] || data[3] > SDL_MAX_TRACKS || count < 1 ||
         actual < needed || 2 + data[0] * 256 + data[1] < needed )
    {
        SDL_SetError( "Invalid CD track table" );
        return -1;
    }
    for ( int i = 0; i <= count; ++i )
    {
        const Uint8 *entry = data + 4 + 8 * i;
        int offset = frame_number( entry + 5 );
        if ( entry[2] != (i == count ? 0xaa : data[2] + i) || offset < 0 ||
             (i && (Uint32)offset <= drive->track[i-1].offset) )
        {
            SDL_SetError( "Invalid CD track %d", i );
            return -1;
        }
        SDL_CDtrack *track = &drive->track[i];
        track->id = entry[2];
        track->type = entry[1] & SDL_DATA_TRACK;
        track->offset = offset;
        track->length = 0;
        if ( i )
        {
            drive->track[i-1].length = track->offset - drive->track[i-1].offset;
        }
    }
    drive->numtracks = count;
    return 0;
}

// Read absolute playback position and map MMC audio states to SDL.
static CDstatus drive_status( SDL_CD *drive, int *position )
{
    const Uint8 sub[10] = { 0x42, 2, 0x40, 1, 0, 0, 0, 0, 16, 0 };
    int actual = command( sub, 10, 16, 0 );
    if ( actual == -2 )
    {
        return CD_TRAYEMPTY;
    }
    if ( actual < 0 )
    {
        return CD_ERROR;
    }
    const Uint8 *data = transfer->bytes;
    if ( actual < 4 || data[1] == 0x14 )
    {
        SDL_SetError( "CD audio status error" );
        return CD_ERROR;
    }
    if ( data[1] != 0x11 && data[1] != 0x12 )
    {
        return CD_STOPPED;
    }
    int frame = frame_number( data + 9 );
    if ( actual < 16 || frame < 0 )
    {
        SDL_SetError( "Invalid CD audio position" );
        return CD_ERROR;
    }
    if ( position )
    {
        *position = frame;
    }
    return data[1] == 0x11 ? CD_PLAYING : CD_PAUSED;
}

// Start asynchronous drive playback using absolute SDL frame addresses.
static int play_audio( SDL_CD *drive, int start, int length )
{
    Uint8 play[10] = { 0x47 };
    int end = start + length;
    if ( end >= 256 * 60 * 75 )
    {
        SDL_SetError( "CD audio range exceeds MSF addressing" );
        return -1;
    }
    FRAMES_TO_MSF( start, &play[3], &play[4], &play[5] );
    FRAMES_TO_MSF( end, &play[6], &play[7], &play[8] );
    return command( play, 10, 0, 0 ) < 0 ? -1 : 0;
}

// Suspend the drive's current audio operation.
static int pause_audio( SDL_CD *drive )
{
    const Uint8 pause[10] = { 0x4b };
    return command( pause, 10, 0, 0 ) < 0 ? -1 : 0;
}

// Resume from the saved pickup position.
static int resume_audio( SDL_CD *drive )
{
    const Uint8 resume[10] = { 0x4b, 0, 0, 0, 0, 0, 0, 0, 1, 0 };
    return command( resume, 10, 0, 0 ) < 0 ? -1 : 0;
}

// End audio playback without unloading media.
static int stop_audio( SDL_CD *drive )
{
    const Uint8 stop[10] = { 0x4e };
    return command( stop, 10, 0, 0 ) < 0 ? -1 : 0;
}

// Request tray unloading only on explicit SDL_CDEject.
static int eject_disc( SDL_CD *drive )
{
    const Uint8 eject[6] = { 0x1b, 0, 0, 0, 2, 0 };
    return command( eject, 6, 0, 0 ) < 0 ? -1 : 0;
}

// Parse one explicit device:unit. Avoid probing unrelated SCSI targets.
int SDL_SYS_CDInit( void )
{
    char setting[96];
    int size = GetVar( "SDL_CDROM", setting, sizeof( setting ), 0 );
    if ( size >= (int)sizeof( setting ) - 1 )
    {
        return 0;
    }
    if ( size < 0 )
    {
        strcpy( setting, "uaescsi.device:0" );
    }
    char *suffix = strchr( setting, ':' );
    if ( !suffix || suffix == setting || suffix - setting >= sizeof( device ) || !suffix[1] )
    {
        return 0;
    }
    *suffix++ = 0;
    unit = 0;
    while ( *suffix )
    {
        if ( *suffix < '0' || *suffix > '9' || unit > 99999 )
        {
            return 0;
        }
        unit = unit * 10 + *suffix++ - '0';
    }
    if ( strlen( setting ) <= 7 || SDL_strcasecmp( setting + strlen( setting ) - 7, ".device" ) )
    {
        return 0;
    }
    strcpy( device, setting );
    snprintf( label, sizeof( label ), "%s:%lu", device, unit );
    if ( connect_drive( ) == 0 )
    {
        SDL_numcds = optical_drive( );
        disconnect_drive( );
    }
    SDL_CDcaps = (struct CDcaps){ drive_name, open_drive, read_toc, drive_status, play_audio,
                                  pause_audio, resume_audio, stop_audio, eject_disc, close_drive };
    return 0;
}

// Release resources even when a client forgot to close the last drive.
void SDL_SYS_CDQuit( void )
{
    disconnect_drive( );
}
