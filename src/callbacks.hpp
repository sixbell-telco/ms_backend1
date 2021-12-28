#ifndef __CALLBACKS__
#define __CALLBACKS__

#include <mediastreamer2/msticker.h>
#include <ortp/rtpsession.h>

void play_filter_cb(void *ud, MSFilter *f, unsigned int event, void *eventdata);
void multiplay_filter_cb(void *ud, MSFilter *f, unsigned int event,
                         void *eventdata);

#endif  //__CALLBACKS__
