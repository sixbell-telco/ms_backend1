#ifndef __CALLBACKS__
#define __CALLBACKS__

#include <mediastreamer2/msticker.h>

#include <ortp/rtpsession.h>

void callback(void *user_data, MSFilter *f, unsigned int event,
              void *eventdata);
void recv_tev_cb(RtpSession *session, unsigned long type, void *userData,
                 unsigned long dummy);
void recv_tev_cb1(RtpSession *session, unsigned long type, void *userData,
                 unsigned long dummy);

#endif  //__CALLBACKS__