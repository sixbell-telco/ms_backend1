#ifndef __CALLBACKS__
#define __CALLBACKS__

#include <mediastreamer2/msticker.h>

#include <ortp/rtpsession.h>

void callback_bargein(void *ud, MSFilter *f, unsigned int event,
                      void *eventdata);
void callback(void *ud, MSFilter *f, unsigned int event, void *eventdata);
void collect_cb(RtpSession *session, unsigned long type, void *userData,
                unsigned long dummy);
void bargein_cb(RtpSession *session, unsigned long type, void *userData,
                unsigned long dummy);

#endif  //__CALLBACKS__