#pragma once

#include <limits.h>
#include <stdbool.h>
#include <stdlib.h>
#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdlib.h>


#include "raylib.h"
#include "miniaudio.h"
#include "time.h"

#include "commons.h"
#include "config.h"
#include "linkedlist.h"
#include "log.h"
#include "cubesplash.h"
#include "websocketclient.h"
#include "ringbuffer.h"
#include "voweldetector.h"
#include "audiogain.h"
#include "subtitles.h"
#include "spectrum.h"
#include "lcusrelay.h"
#include "voiceprofile.h"
#include "clonemanager.h"
#include "clonesanta.h"
#include "clonedeus.h"
#include "inputtouch.h"


CRESULT STATETYCHO_START(int step);
CRESULT STATETYCHO_FINISH(int step);
BOOL STATETYCHO_RENDER(void *display, float dt);
