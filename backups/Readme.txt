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

Note: Stems is a PERFORMANCE or BAND PERFORMANCE mode - it currently runs as follows: play back up to 6 audio stems with faders in that 'stem mode' *AND/OR* load a single performance style image (if present). A correction to current code might be that prior to going into stem mode, video and any other audio should be disabled. 

The other audio and video functions have different objectives and logic.
2) PLAY-ALONG.
This is a much more customisable version of the PERFORMING mode. Consider it aimed at getting performance pieces up to speed, i.e. locking pieces into ear and memory.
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
1) Full audio mode logic (as decsribed above).  <--- Next most important feature...
2) No audio waveform or level meters, these would be great user interface additions.
3) The ability to slow down audio without affecting pitch would very useful...
4) Settings, help, and preferences are currently minimal, and this needs to be resolved...
5) Full cross platform Qt6 implementation, with whatever customisation is required (e.g. iOS, macOS, Linux etc.) 


