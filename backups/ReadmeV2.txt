QPlayerV009 is a fairly complex music performance and education program (play-along audiovisual and cross platform) written in C++ in Qt6.9, Creator 17, CMake 4 and MinGW_64.

App Objectives:
==================================================
This app runs for three key functions - each is a bit specific:

1) PERFORMING (a stripped down mode to minimise the possibility of mistakes 'live').
The user can play along to one of the following: full track, backing track, split stereo backing track, or a slower version of the full track for learning the piece.
(currently there is partial logic to support this - but it is *not complete*)
Ultimately, this mode must support:
   A) backing track, *OR* 
   B) split stereo backing track (separated stereo "mono backing track" and "clicks and cues", 
      *AND* 
   C) just one image, envisaged to be a static image, either a "chords and lyrics sheet", 
      or memory jogging lead-sheet, lyrics sheet etc.
      (no scrolling yet, but maybe this could be added in the future).
   D) keyboard keys control playback [as well as mouse, but mouse live is considered non-optimal]. 

1A) PERFORMING-STEMS
Note: Stems is a PERFORMANCE or BAND PERFORMANCE mode - it currently runs as follows: play back up to 6 audio stems with faders in that 'stem mode' *AND/OR* load a single performance style image (i.e. the default image, if present, is stems "foldername+.png/.jpg)".
It is recommended to keep stems names very short (e.g. vocals.wav, guitar.wav, bass.wav, drums.wav, etc.).
Levels for stem sets currently *only* load up at default position and are not stored, or reloaded...
 
############################################################################################################
The other audio and video functions have different objectives and logic.
AUDIO/VIDEO: 
     >> [base name+.mp4] (considered to be the "full" version, there's no need for the redundant "_full" extension)
     >> [base name+.mp3] (considered to be the "full" version, also omits "_full" extension)
     >> the selected audio, video, "filename" in the playlist, *OR* a stems folder name, is "fullBaseName".
     >> Only one video 'mode' (full) but in addition to the full mode, there are three other audio 'modes':
       2. fullBaseName + "_backing.mp3" (backing track) 
               --> usually without vocals, but can be guitar bass, drums excluded, as you need.
       3. fullBaseName + "_split.mp3" (separated stereo 
               --> two channels 1. "mono backing track" e.g. for front of house, and 
                                2. "clicks and cues", e.g. suit in-ear or earpieces, etc.
       4. fullBaseName + "_90pc.mp3" just a slower 'learning track'... 
               --> you could mix this from stems, and exclude some parts or lower them in the mix... 
 
IMAGES: just one image at a time, envisaged to be a static image, e.g. a memory jogging lead-sheet, lyrics sheet etc.
      --> main image, usually an A3 portrait "chords and lyrics sheet" (no page turning or scrolling),
          the selected audio *or* video filename, *or* a stems folder name, is "fullBaseName"+".png" or ".jpg", the default image.
      --> in addition to the full mode, there are three other audio 'modes':
        2. fullBaseName + "_leadsheet.png"      for all image modes: 
                                                 - I use A4 portrait sheets on one page, saved as .png,
                                                 - but could readily be landscape A3 with more pages...
        3. fullBaseName + "_chordsheet.png"
        4. fullBaseName + "_guidetones.png"
        5. fullBaseName + "_scalepatterns.png"
      --> (no scrolling yet, but maybe this could be added in the future).

2) PLAYING-ALONG (maybe getting songs ready/up to performance level)...
This is a much more customisable version of the PERFORMING mode, i.e., locking pieces into ear and memory.
The user can play along to one of the following for consolidating pieces (and/or techniques): 
AUDIO -> full track, backing track, split stereo backing track, or a slower version of the full track . 
VIDEO -> video performances or lessons, perhaps with sheet music or TAB on screen.

3) PRACTICE, i.e. teaching/learning pieces, which will be (eventually) played along with, or hopefully performed one day...
This is a teaching focussed, user friendly version of other modes. Consider it as aimed at getting performance pieces up to speed, i.e. locking pieces into ear and memory.
The user can play along to one of the following for consolidating pieces (and/or techniques): 
AUDIO -> full track, backing track, split stereo backing track, or a slower version of the full track . 
VIDEO -> video lessons perhaps in segments, full and reduced tempo, with sheet music or TAB on screen.

HELPER FUNCTIONS INCLUDE:
1. Playlists are supported except for stems which are currently loaded as single-stem-sets, one piece 
   at a time.
2. Filenaming is very specific and designed to minimise logic/programming tasks and the User
   must provide files as per the examples given.
3. Programmable loop (loads from .json file, but needs to be able to set up and capture dynamically),
   as the user tweaks and aligns these, they should be stored into the .json file.

4. User can select and set the theme from .qss files.

FEATURES CURRENTLY MISSING:
1) Full audio mode logic (as described above).  <--- Next most important feature...
2) No audio waveform or level meters, these would be great user interface additions.
3) The ability to slow down audio without affecting pitch would very useful...
4) Settings, help, and preferences are currently minimal, and this needs to be resolved...
5) Full cross platform Qt6 implementation, with whatever customisation is required (e.g. iOS, macOS, Linux etc.) 


