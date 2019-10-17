#ifndef __CALLBACKS__
#define __CALLBACKS__

#include <mediastreamer2/msticker.h>

#include <ortp/rtpsession.h>

void play_bargein_filter_cb(void *ud, MSFilter *f, unsigned int event,
                            void *eventdata);
void play_filter_cb(void *ud, MSFilter *f, unsigned int event, void *eventdata);
void collect_rtp_cb(RtpSession *session, unsigned long type, void *userData,
                    unsigned long dummy);
void bargein_rtp_cb(RtpSession *session, unsigned long type, void *userData,
                    unsigned long dummy);

#endif  //__CALLBACKS__