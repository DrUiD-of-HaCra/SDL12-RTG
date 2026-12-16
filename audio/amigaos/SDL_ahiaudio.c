/*
    SDL - Simple DirectMedia Layer
    Copyright (C) 1997, 1998  Sam Lantinga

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
    5635-34 Springhouse Dr.
    Pleasanton, CA 94588 (USA)
    slouken@libsdl.org
*/

#ifdef SAVE_RCSID
static char rcsid =
	"@(#) $Id: SDL_ahiaudio.c,v 1.2 2002/11/20 08:51:16 gabry Exp $";
#endif

/* Allow access to a raw mixing buffer (For IRIX 6.5 and higher) */

#include "SDL_endian.h"
#include "SDL_audio.h"
#include "SDL_error.h"
#include "../SDL_audiomem.h"
#include "../SDL_audio_c.h"
#include "SDL_ahiaudio.h"

// Set up playback for the requested format.
static int AHI_OpenAudio( _THIS, SDL_AudioSpec *spec );

// Wait for the next buffer.
static void AHI_WaitAudio( _THIS );

// Submit the current buffer.
static void AHI_PlayAudio( _THIS );

// Get the current buffer.
static Uint8 *AHI_GetAudioBuf( _THIS );

// Release AHI resources.
static void AHI_CloseAudio( _THIS );

#ifndef __SASC
#define mymalloc(x) AllocVec(x, MEMF_PUBLIC)
#define myfree FreeVec
#else
#define mymalloc malloc
#define myfree free
#endif

/* Audio driver bootstrap functions */

static int Audio_Available(void) {
	int ok = 0;
	struct MsgPort *p;
	struct AHIRequest *req;

	if ( p = CreateMsgPort()) {
		if ( req = (struct AHIRequest *)CreateIORequest(p, sizeof(struct AHIRequest))) {
			req->ahir_Version = 4;

			if ( !OpenDevice(AHINAME, 0, (struct IORequest *)req, NULL)) {
				D(bug("AHI available.\n"));
				ok = 1;
				CloseDevice((struct IORequest *)req);
			}
			DeleteIORequest((struct IORequest *)req);
		}
		DeleteMsgPort(p);
	}

	D(if ( !ok ) bug("AHI not available\n"));
	return ok;
}

static void Audio_DeleteDevice(SDL_AudioDevice *device) {
	free(device->hidden);
	free(device);
}

static SDL_AudioDevice *Audio_CreateDevice(int devindex) {
	SDL_AudioDevice *this;

#ifndef NO_AMIGADEBUG
	D(bug("AHI created...\n"));
#endif

	/* Initialize all variables that we clean on shutdown */
	this = (SDL_AudioDevice *)malloc(sizeof(SDL_AudioDevice));
	if ( this ) {
		memset(this, 0, sizeof(SDL_AudioDevice));
		this->hidden = (struct SDL_PrivateAudioData *)
				malloc(sizeof(struct SDL_PrivateAudioData));
	}
	if ((this == NULL) || (this->hidden == NULL)) {
		SDL_OutOfMemory();
		if ( this ) {
			free(this);
		}
		return (0);
	}
	memset(this->hidden, 0, sizeof(struct SDL_PrivateAudioData));

	/* Set the function pointers */
	this->OpenAudio = AHI_OpenAudio;
	this->WaitAudio = AHI_WaitAudio;
	this->PlayAudio = AHI_PlayAudio;
	this->GetAudioBuf = AHI_GetAudioBuf;
	this->CloseAudio = AHI_CloseAudio;

	this->free = Audio_DeleteDevice;

	return this;
}

AudioBootStrap AHI_bootstrap = {
		"AHI", Audio_Available, Audio_CreateDevice
};

// Wait only for a buffer that has actually been submitted. The same port
// signal also wakes us when SDL_CloseAudio requests shutdown.
static void AHI_WaitAudio( _THIS )
{
    int slot = current_buffer;
    struct IORequest *io = (struct IORequest *)audio_req[slot];
    if ( !this->hidden->pending[slot] )
    {
        return;
    }
    while ( this->enabled && !CheckIO( io ) )
    {
        Wait( 1UL << audio_port->mp_SigBit );
    }
    if ( this->enabled )
    {
        WaitIO( io );
        this->hidden->pending[slot] = 0;
    }
}

// Stop the mixer even if it is waiting for a long buffer. Only the worker
// owns the reply port and may collect or abort AHI requests.
void SDL_AHI_Stop( _THIS )
{
    Forbid( );
    this->enabled = 0;
    if ( this->opened && audio_port )
    {
        Signal( audio_port->mp_SigTask, 1UL << audio_port->mp_SigBit );
    }
    Permit( );
}

// Link each new request to the previous buffer until it has been collected.
static void AHI_PlayAudio( _THIS )
{
    int slot = current_buffer;
    int previous = slot ^ 1;
    struct AHIRequest *req = audio_req[slot];

    req->ahir_Std.io_Message.mn_Node.ln_Pri = 60;
    req->ahir_Std.io_Data = mixbuf[slot];
    req->ahir_Std.io_Length = this->spec.size;
    req->ahir_Std.io_Offset = 0;
    req->ahir_Std.io_Command = CMD_WRITE;
    req->ahir_Frequency = this->spec.freq;
    req->ahir_Volume = 0x10000;
    req->ahir_Type = this->hidden->type;
    req->ahir_Position = 0x8000;
    req->ahir_Link = this->hidden->pending[previous] ? audio_req[previous] : NULL;
    SendIO( (struct IORequest *)req );
    this->hidden->pending[slot] = 1;
    current_buffer = previous;
}

// Return the buffer released by the last wait.
static Uint8 *AHI_GetAudioBuf( _THIS )
{
    return mixbuf[current_buffer];
}

// Cancel outstanding writes before releasing either member of a linked pair.
// This also unwinds partially constructed devices on every open failure.
static void AHI_CloseAudio( _THIS )
{
    for ( int i = 0; i < 2; ++i )
    {
        int slot = current_buffer ^ 1 ^ i;
        struct IORequest *io = (struct IORequest *)audio_req[slot];
        if ( this->hidden->pending[slot] && !CheckIO( io ) )
        {
            AbortIO( io );
        }
    }
    for ( int slot = 0; slot < 2; ++slot )
    {
        if ( this->hidden->pending[slot] )
        {
            WaitIO( (struct IORequest *)audio_req[slot] );
            this->hidden->pending[slot] = 0;
        }
    }
    if ( this->hidden->device_open )
    {
        CloseDevice( (struct IORequest *)audio_req[0] );
        this->hidden->device_open = 0;
    }
    if ( audio_req[1] )
    {
        myfree( audio_req[1] );
        audio_req[1] = NULL;
    }
    if ( audio_req[0] )
    {
        DeleteIORequest( (struct IORequest *)audio_req[0] );
        audio_req[0] = NULL;
    }
    for ( int slot = 0; slot < 2; ++slot )
    {
        if ( mixbuf[slot] )
        {
            myfree( mixbuf[slot] );
            mixbuf[slot] = NULL;
        }
    }
    if ( audio_port )
    {
        DeleteMsgPort( audio_port );
        audio_port = NULL;
    }
}

// Open and own the port, device, requests and buffers in the mixing task.
static int AHI_OpenAudio( _THIS, SDL_AudioSpec *spec )
{
    if ( spec->channels != 1 && spec->channels != 2 )
    {
        SDL_SetError( "AHI supports mono or stereo only" );
        return -1;
    }
    switch ( spec->format )
    {
        case AUDIO_U8:
        case AUDIO_S8:
            spec->format = AUDIO_S8;
            this->hidden->type = spec->channels == 1 ? AHIST_M8S : AHIST_S8S;
            break;

        case AUDIO_U16LSB:
        case AUDIO_U16MSB:
        case AUDIO_S16LSB:
        case AUDIO_S16MSB:
            spec->format = AUDIO_S16MSB;
            this->hidden->type = spec->channels == 1 ? AHIST_M16S : AHIST_S16S;
            break;

        default:
            SDL_SetError( "Unsupported AHI audio format" );
            return -1;
    }
    SDL_CalculateAudioSpec( spec );
    audio_port = CreateMsgPort( );
    if ( !audio_port )
    {
        SDL_SetError( "Unable to create AHI reply port" );
        return -1;
    }
    audio_req[0] = (struct AHIRequest *)CreateIORequest( audio_port, sizeof( struct AHIRequest ) );
    if ( !audio_req[0] )
    {
        SDL_SetError( "Unable to create AHI request" );
        goto failed;
    }
    audio_req[0]->ahir_Version = 4;
    if ( OpenDevice( AHINAME, 0, (struct IORequest *)audio_req[0], 0 ) )
    {
        SDL_SetError( "Unable to open ahi.device unit 0" );
        goto failed;
    }
    this->hidden->device_open = 1;
    audio_req[1] = mymalloc( sizeof( struct AHIRequest ) );
    mixbuf[0] = mymalloc( spec->size );
    mixbuf[1] = mymalloc( spec->size );
    if ( !audio_req[1] || !mixbuf[0] || !mixbuf[1] )
    {
        SDL_OutOfMemory( );
        goto failed;
    }
    *audio_req[1] = *audio_req[0];
    current_buffer = 0;
    return 0;

failed:
    AHI_CloseAudio( this );
    return -1;
}

struct AudioStart
{
    SDL_AudioDevice *device;
    struct Task *caller;
    ULONG mask;
    int result;
    char error[128];
};

// Open the device in the task that owns its reply port. The caller keeps
// the mixer locked until the converter is ready or startup is cancelled.
int SDL_RunAudio( void *data )
{
    struct AudioStart *start = data;
    SDL_AudioDevice *audio = start->device;
    audio->threadid = SDL_ThreadID( );
    start->result = audio->OpenAudio( audio, &audio->spec );
    if ( start->result < 0 )
    {
        strncpy( start->error, SDL_GetError( ), sizeof( start->error ) - 1 );
        Signal( start->caller, start->mask );
        return -1;
    }
    Signal( start->caller, start->mask );

    // The caller can now discard the startup record.
    SDL_mutexP( audio->mixer_lock );
    SDL_mutexV( audio->mixer_lock );
    SetTaskPri( FindTask( NULL ), 11 );
    while ( audio->enabled )
    {
        audio->WaitAudio( audio );
        if ( !audio->enabled )
        {
            break;
        }
        Uint8 *output = audio->GetAudioBuf( audio );
        SDL_AudioCVT *cvt = &audio->convert;
        SDL_mutexP( audio->mixer_lock );
        if ( audio->enabled && !audio->paused )
        {
            Uint8 *stream = cvt->needed ? cvt->buf : output;
            int length = cvt->needed ? cvt->len : (int)audio->spec.size;
            memset( stream, cvt->needed && cvt->src_format == AUDIO_U8 ? 0x80 : 0, length );
            if ( cvt->needed && (cvt->src_format == AUDIO_U16LSB || cvt->src_format == AUDIO_U16MSB) )
            {
                for ( int i = cvt->src_format == AUDIO_U16LSB ? 1 : 0; i < length; i += 2 )
                {
                    stream[i] = 0x80;
                }
            }
            audio->spec.callback( audio->spec.userdata, stream, length );
            SDL_mutexV( audio->mixer_lock );
            if ( cvt->needed )
            {
                SDL_ConvertAudio( cvt );
                memcpy( output, stream, cvt->len_cvt );
            }
        }
        else
        {
            SDL_mutexV( audio->mixer_lock );
            memset( output, audio->spec.silence, audio->spec.size );
        }
        if ( audio->enabled )
        {
            audio->PlayAudio( audio );
        }
    }
    audio->CloseAudio( audio );
    return 0;
}

// Reserve a private signal before starting the worker so even a failed
// OpenDevice can be reported without polling or borrowing another signal.
int SDL_AHI_Start( SDL_AudioDevice *audio )
{
    struct AudioStart start = { 0 };
    LONG bit = AllocSignal( -1 );
    if ( bit < 0 )
    {
        SDL_SetError( "No free Exec signal for AHI startup" );
        return -1;
    }
    start.caller = FindTask( NULL );
    start.mask = 1UL << bit;
    start.device = audio;
    audio->thread = SDL_CreateThread( SDL_RunAudio, &start );
    if ( audio->thread )
    {
        Wait( start.mask );
    }
    FreeSignal( bit );
    if ( !audio->thread )
    {
        return -1;
    }
    if ( start.result < 0 )
    {
        SDL_SetError( "%s", start.error );
        return -1;
    }
    audio->opened = 1;
    return 0;
}
