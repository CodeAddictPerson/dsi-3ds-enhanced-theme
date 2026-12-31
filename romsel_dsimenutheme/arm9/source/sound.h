#pragma once
#ifndef __TWILIGHTMENU_SOUND__
#define __TWILIGHTMENU_SOUND__
#include <nds.h>
#include <mm_types.h>
#include <maxmod9.h>
#include "common/singleton.h"
#include <cstdio>

// Sound effect banks from older themes only contain the first 7 samples.
// Banks that also carry the lid sounds have 9; earlier 3DS banks have 15;
// the extended 3DS Enhanced bank has 20.
#define MSL_NSAMPS_BASE	7
#define MSL_NSAMPS_LID	9
#define MSL_NSAMPS_FULL	15
#define MSL_NSAMPS_EXT	20

/*
 * Handles playing sound effects and the streaming background music control.
 * See streamingaudio.c for a technical overview of how streaming works.
 */
class SoundControl {
    public:
        SoundControl();
		void reloadSfxData();
		void unloadSfxData();
        mm_sfxhand playLaunch(u8 panning = 128);
        mm_sfxhand playSelect(u8 panning = 128);
        mm_sfxhand playBack(u8 panning = 128);
        mm_sfxhand playSwitch(u8 panning = 128);
        mm_sfxhand playStartup(u8 panning = 128);
        mm_sfxhand playStop(u8 panning = 128);
        mm_sfxhand playWrong(u8 panning = 128);
        mm_sfxhand playLidClose(u8 panning = 128);
        mm_sfxhand playLidOpen(u8 panning = 128);
        mm_sfxhand playFolderOpen(u8 panning = 128);
        mm_sfxhand playFolderClose(u8 panning = 128);
        mm_sfxhand playGrab(u8 panning = 128);
        mm_sfxhand playDrop(u8 panning = 128);
        mm_sfxhand playScroll(u8 panning = 128);
        mm_sfxhand playEdge(u8 panning = 128);
        mm_sfxhand playDialogOpen(u8 panning = 128);
        mm_sfxhand playDialogClose(u8 panning = 128);
        mm_sfxhand playUiBtn(u8 panning = 128);
        mm_sfxhand playPageSwitch(u8 panning = 128);
        mm_sfxhand playValueChange(u8 panning = 128);
        mm_sfxhand playZoom(bool zoomIn, u8 panning = 128);
        void setBgmDucked(bool ducked);
        void setSfxEnabled(bool enabled) { sfxEnabled = enabled; }
        bool isSfxEnabled() const { return sfxEnabled; }

        // False for sound effect banks predating the lid sounds.
        bool sfxHasLidSounds() const { return sfxSampleCount >= MSL_NSAMPS_LID; }
        // True for banks that also carry the extra 3DS UI sounds.
        bool sfxHasFullSounds() const { return sfxSampleCount >= MSL_NSAMPS_FULL; }
        // True for extended 20-sample 3DS Enhanced banks (dialog/UI/page/value).
        bool sfxHasExtSounds() const { return sfxSampleCount >= MSL_NSAMPS_EXT; }
        
        // Refill the stream buffers
        volatile void updateStream();

        void loadStream(const bool prepMsg);
        void beginStream();
        void stopStream();
        void unloadStream();
        void fadeOutStream();
        void cancelFadeOutStream();

        // Sets the number of samples of silence to
        // stream before continuing.
        void setStreamDelay(u32 stream_delay);
        
        u32 getStartupSoundLength() { return startup_sample_length; }
      
    private:
        void readSfxBank();
        void loadSfxEffects();

        mm_sound_effect snd_launch;
        mm_sound_effect snd_select;
        mm_sound_effect snd_stop;
        mm_sound_effect snd_wrong;
        mm_sound_effect snd_back;
        mm_sound_effect snd_switch;
        mm_sound_effect snd_lidClose;
        mm_sound_effect snd_lidOpen;
        mm_sound_effect snd_folderOpen;
        mm_sound_effect snd_folderClose;
        mm_sound_effect snd_grab;
        mm_sound_effect snd_drop;
        mm_sound_effect snd_scroll;
        mm_sound_effect snd_edge;
        mm_sound_effect snd_dialogOpen;
        mm_sound_effect snd_dialogClose;
        mm_sound_effect snd_uiBtn;
        mm_sound_effect snd_pageSwitch;
        mm_sound_effect snd_valueChange;
        mm_stream stream;
		mm_ds_system sndSys;
        bool sfxDataLoaded;
		bool sfxEnabled;
        u16 sfxSampleCount;
        bool stream_is_playing;
        bool loopingPoint;
        //mm_sound_effect snd_loading;
        mm_sound_effect mus_startup;
        FILE* stream_start_source;
        FILE* stream_source;
        u32 startup_sample_length;
        u32 seekPos;
};

typedef singleton<SoundControl> soundCtl_s;
inline SoundControl &snd() { return soundCtl_s::instance(); }

#endif